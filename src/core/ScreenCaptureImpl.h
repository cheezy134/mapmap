/*
 * ScreenCaptureImpl.h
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

#ifndef SCREENCAPTUREIMPL_H_
#define SCREENCAPTUREIMPL_H_

#include "VideoImpl.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QtGlobal>

// QScreenCapture came with Qt 6.5 and QWindowCapture with Qt 6.6: older Qt builds
// (such as the Qt 6.4 of Ubuntu 24.04) compile without the capture itself.
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#define MM_HAVE_SCREEN_CAPTURE 1
#endif

class QTimer;
class QVideoSink;
class QMediaCaptureSession;
class QScreenCapture;
class QWindowCapture;

namespace mmp {

/**
 * Video implementation that captures, live, a monitor or the window of another
 * application, such as a PowerPoint slide show.
 *
 * Its URI names what it captures:
 *  - "screen:<name>" a monitor, by QScreen::name();
 *  - "window:<title>" a window, by its title: the window whose title is exactly that
 *    one, otherwise the first whose title contains it, case ignored. So
 *    "window:PowerPoint Slide Show" captures whichever slide show is running.
 *
 * What it captures need not exist yet: the capture starts as soon as it appears,
 * and starts again when the window is closed and opened anew, or the monitor
 * plugged back. Meanwhile the source keeps its last image.
 *
 * Frames go through VideoImpl::_setFrame(), like those of a camera.
 */
class ScreenCaptureImpl : public VideoImpl
{
public:
  /// Prefix of the URI of a monitor.
  static const QString SCREEN_PREFIX;
  /// Prefix of the URI of a window.
  static const QString WINDOW_PREFIX;
  /// Part of the title of the window of every PowerPoint slide show.
  static const QString POWERPOINT_SLIDE_SHOW;
  /// How often it looks for what it captures while it does not capture it (in ms).
  static const int RETRY_INTERVAL = 1000;

  /// Something that can be captured, as offered to the user.
  struct Target
  {
    /// URI of the source that captures it.
    QString uri;
    /// Translated text that names it.
    QString label;
  };

  ScreenCaptureImpl();
  ~ScreenCaptureImpl();

  /// Returns true if this build of MapMap can capture screens and windows.
  static bool isSupported();

  /// Returns true if a URI names a monitor or a window.
  static bool isCaptureUri(const QString& uri);

  /// Returns the URI of the monitor of the given QScreen::name().
  static QString screenUri(const QString& screenName);

  /// Returns the URI of the window of the given title.
  static QString windowUri(const QString& title);

  /**
   * Returns the index, in titles, of the window that the given text names: the
   * title equal to it, else the first title that contains it, case ignored; -1
   * when none does, or when the text is empty.
   */
  static int matchWindowTitle(const QString& wanted, const QStringList& titles);

  /// Returns the monitors, then the windows, that can be captured now.
  static QList<Target> availableTargets();

  /// Returns a translated text that names what a URI captures.
  static QString describe(const QString& uri);

  bool loadMovie(const QString& uri) override;
  bool isLive() override { return true; }

  /// Returns true while it captures what its URI names.
  bool isCapturing() const;

protected:
  // A capture cannot be sought.
  bool _doSeek(qint64) override { return false; }

  // Stops the capture and stops looking for what to capture.
  void freeResources() override;

private:
  // Starts the capture when it does not run, and starts it again when what it
  // captured is gone. Called at load and every RETRY_INTERVAL.
  void _check();

  // Finds what the URI names and starts capturing it; false when not found.
  bool _start();

  // Stops and releases the capture, keeping the last frame.
  void _stopCapture();

  // What it captures, as asked (see loadMovie()).
  QString _wantedUri;

  // Kept for the life of the object: frames are delivered to _setFrame().
  QVideoSink *_videoSink;
  QTimer *_retryTimer;

  QMediaCaptureSession *_session;
  QScreenCapture *_screenCapture;
  QWindowCapture *_windowCapture;
  // True once the capture reported an error or stopped: _check() starts it again.
  bool _lost;
};

}

#endif // SCREENCAPTUREIMPL_H_
