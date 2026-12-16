/*
 * ScreenCaptureImpl.cpp
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "ScreenCaptureImpl.h"

#include <QCoreApplication>
#include <QDebug>
#include <QGuiApplication>
#include <QMediaCaptureSession>
#include <QScreen>
#include <QTimer>
#include <QVideoSink>

#ifdef MM_HAVE_SCREEN_CAPTURE
#include <QCapturableWindow>
#include <QScreenCapture>
#include <QWindowCapture>
#endif

namespace mmp {

const QString ScreenCaptureImpl::SCREEN_PREFIX = QStringLiteral("screen:");
const QString ScreenCaptureImpl::WINDOW_PREFIX = QStringLiteral("window:");
const QString ScreenCaptureImpl::POWERPOINT_SLIDE_SHOW = QStringLiteral("PowerPoint Slide Show");

namespace {

/// Translates a text of this file.
QString trCapture(const char* text)
{
  return QCoreApplication::translate("mmp::ScreenCaptureImpl", text);
}

/// Returns the text that names a monitor: its name, its model and its size.
QString screenLabel(const QScreen* screen)
{
  QString label = trCapture("Screen: %1").arg(screen->name());
  if (!screen->model().isEmpty() && screen->model() != screen->name())
    label += QStringLiteral(" (%1)").arg(screen->model());
  const QSize size = screen->size() * screen->devicePixelRatio();
  label += QStringLiteral(" – %1 × %2").arg(size.width()).arg(size.height());
  if (screen == QGuiApplication::primaryScreen())
    label += QStringLiteral(" – ") + trCapture("main screen");
  return label;
}

/// Returns the monitor of the given name, or nullptr.
QScreen* findScreen(const QString& name)
{
  for (QScreen* screen : QGuiApplication::screens())
    if (screen->name() == name)
      return screen;
  return nullptr;
}

}

ScreenCaptureImpl::ScreenCaptureImpl()
  : _videoSink(new QVideoSink),
    _retryTimer(new QTimer),
    _session(nullptr),
    _screenCapture(nullptr),
    _windowCapture(nullptr),
    _lost(false)
{
  // Direct connection, as for a camera (see CameraImpl): frames are copied on
  // the thread that delivers them, off the GUI thread.
  QObject::connect(_videoSink, &QVideoSink::videoFrameChanged, _videoSink,
                   [this](const QVideoFrame& frame) {
                     if (frame.isValid())
                       _setFrame(frame);
                   }, Qt::DirectConnection);

  _retryTimer->setInterval(RETRY_INTERVAL);
  QObject::connect(_retryTimer, &QTimer::timeout, _retryTimer, [this]() { _check(); });
}

ScreenCaptureImpl::~ScreenCaptureImpl()
{
  _retryTimer->stop();
  _stopCapture();
  delete _retryTimer;
  delete _videoSink;
}

bool ScreenCaptureImpl::isSupported()
{
#ifdef MM_HAVE_SCREEN_CAPTURE
  return true;
#else
  return false;
#endif
}

bool ScreenCaptureImpl::isCaptureUri(const QString& uri)
{
  return (uri.startsWith(SCREEN_PREFIX) && uri.size() > SCREEN_PREFIX.size())
      || (uri.startsWith(WINDOW_PREFIX) && uri.size() > WINDOW_PREFIX.size());
}

QString ScreenCaptureImpl::screenUri(const QString& screenName)
{
  return SCREEN_PREFIX + screenName;
}

QString ScreenCaptureImpl::windowUri(const QString& title)
{
  return WINDOW_PREFIX + title;
}

int ScreenCaptureImpl::matchWindowTitle(const QString& wanted, const QStringList& titles)
{
  if (wanted.isEmpty())
    return -1;
  const int exact = int(titles.indexOf(wanted));
  if (exact >= 0)
    return exact;
  for (int i = 0; i < titles.size(); i++)
    if (titles.at(i).contains(wanted, Qt::CaseInsensitive))
      return i;
  return -1;
}

QList<ScreenCaptureImpl::Target> ScreenCaptureImpl::availableTargets()
{
  QList<Target> targets;
#ifdef MM_HAVE_SCREEN_CAPTURE
  for (const QScreen* screen : QGuiApplication::screens())
    targets.append({ screenUri(screen->name()), screenLabel(screen) });

  for (const QCapturableWindow& window : QWindowCapture::capturableWindows())
  {
    const QString title = window.description();
    // Untitled windows cannot be found again by their title.
    if (title.trimmed().isEmpty())
      continue;
    targets.append({ windowUri(title), trCapture("Window: %1").arg(title) });
  }
#endif
  return targets;
}

QString ScreenCaptureImpl::describe(const QString& uri)
{
  if (uri.startsWith(SCREEN_PREFIX))
    return trCapture("Screen: %1").arg(uri.mid(SCREEN_PREFIX.size()));
  if (uri == windowUri(POWERPOINT_SLIDE_SHOW))
    return trCapture("PowerPoint slide show");
  if (uri.startsWith(WINDOW_PREFIX))
    return trCapture("Window: %1").arg(uri.mid(WINDOW_PREFIX.size()));
  return uri;
}

bool ScreenCaptureImpl::loadMovie(const QString& uri)
{
  VideoImpl::loadMovie(uri);
  _frameStats.setName(describe(uri));

  // Release what was captured before.
  freeResources();

  if (!isSupported())
  {
    qWarning() << "Screen and window capture needs Qt 6.6 or later:" << uri;
    return false;
  }
  if (!isCaptureUri(uri))
  {
    qWarning() << "Not a screen or a window to capture:" << uri;
    return false;
  }

  _wantedUri = uri;
  _videoIsConnected = true;
  _setMovieReady(true);

  // What it captures may not be there yet, such as a slide show not started:
  // keep looking for it.
  _check();
  _retryTimer->start();
  return true;
}

bool ScreenCaptureImpl::isCapturing() const
{
#ifdef MM_HAVE_SCREEN_CAPTURE
  if (_lost)
    return false;
  if (_screenCapture)
    return _screenCapture->isActive();
  if (_windowCapture)
    return _windowCapture->isActive() && _windowCapture->window().isValid();
#endif
  return false;
}

void ScreenCaptureImpl::freeResources()
{
  _retryTimer->stop();
  _wantedUri.clear();
  _stopCapture();
  VideoImpl::freeResources();
}

void ScreenCaptureImpl::_check()
{
  if (_wantedUri.isEmpty() || isCapturing())
    return;
  _stopCapture();
  _start();
}

bool ScreenCaptureImpl::_start()
{
#ifdef MM_HAVE_SCREEN_CAPTURE
  _session = new QMediaCaptureSession;
  _session->setVideoSink(_videoSink);

  if (_wantedUri.startsWith(SCREEN_PREFIX))
  {
    QScreen* screen = findScreen(_wantedUri.mid(SCREEN_PREFIX.size()));
    if (!screen)
    {
      _stopCapture();
      return false;
    }
    _screenCapture = new QScreenCapture;
    _screenCapture->setScreen(screen);
    QObject::connect(_screenCapture, &QScreenCapture::errorOccurred, _screenCapture,
                     [this](QScreenCapture::Error, const QString& message) {
                       qWarning() << "Screen capture stopped:" << message;
                       _lost = true;
                     });
    _session->setScreenCapture(_screenCapture);
    _screenCapture->start();
  }
  else
  {
    const QList<QCapturableWindow> windows = QWindowCapture::capturableWindows();
    QStringList titles;
    for (const QCapturableWindow& window : windows)
      titles << window.description();
    const int index = matchWindowTitle(_wantedUri.mid(WINDOW_PREFIX.size()), titles);
    if (index < 0)
    {
      _stopCapture();
      return false;
    }
    _windowCapture = new QWindowCapture;
    _windowCapture->setWindow(windows.at(index));
    QObject::connect(_windowCapture, &QWindowCapture::errorOccurred, _windowCapture,
                     [this](QWindowCapture::Error, const QString& message) {
                       qWarning() << "Window capture stopped:" << message;
                       _lost = true;
                     });
    _session->setWindowCapture(_windowCapture);
    _windowCapture->start();
    qDebug() << "Capturing window" << titles.at(index);
  }
  _lost = false;
  return true;
#else
  return false;
#endif
}

void ScreenCaptureImpl::_stopCapture()
{
  // Never called from a signal of the capture objects (their handlers only set
  // _lost), so they can be deleted right away.
#ifdef MM_HAVE_SCREEN_CAPTURE
  if (_screenCapture)
    _screenCapture->stop();
  if (_windowCapture)
    _windowCapture->stop();
  if (_session)
  {
    _session->setScreenCapture(nullptr);
    _session->setWindowCapture(nullptr);
  }
  delete _screenCapture;
  delete _windowCapture;
#endif
  if (_session)
    _session->setVideoSink(nullptr);
  delete _session;
  _session = nullptr;
  _screenCapture = nullptr;
  _windowCapture = nullptr;
  _lost = false;
}

}
