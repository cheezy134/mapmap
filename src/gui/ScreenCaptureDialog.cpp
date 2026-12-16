/*
 * ScreenCaptureDialog.cpp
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

#include "ScreenCaptureDialog.h"
#include "ScreenCaptureImpl.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

namespace mmp {

namespace {
/// Width of the text of the dialog, in characters of the font.
const int TEXT_WIDTH_CHARACTERS = 60;
}

ScreenCaptureDialog::ScreenCaptureDialog(QScreen* outputScreen, QWidget* parent)
  : QDialog(parent),
    _targets(new QComboBox(this)),
    _warning(new QLabel(this)),
    _outputScreen(outputScreen)
{
  setWindowTitle(tr("Capture Screen or Window"));

  QVBoxLayout* layout = new QVBoxLayout(this);

  QLabel* intro = new QLabel(tr("Show live, as a source, a screen or the window of another application. "
                                "It is mapped like a video, and follows what that window shows."), this);
  intro->setWordWrap(true);
  layout->addWidget(intro);

  QHBoxLayout* row = new QHBoxLayout;
  _targets->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  _targets->setMinimumContentsLength(TEXT_WIDTH_CHARACTERS / 2);
  row->addWidget(_targets, 1);
  QPushButton* refresh = new QPushButton(tr("Refresh"), this);
  refresh->setToolTip(tr("List again the screens and the windows open now."));
  row->addWidget(refresh);
  layout->addLayout(row);

  _warning->setWordWrap(true);
  _warning->setText(tr("The output of MapMap is on this screen: capturing it would show the capture inside itself."));
  _warning->setStyleSheet(QStringLiteral("color: #d08000;"));
  layout->addWidget(_warning);

  QLabel* tip = new QLabel(this);
  tip->setWordWrap(true);
  tip->setTextFormat(Qt::RichText);
  tip->setText(tr("<b>To project a PowerPoint</b><ol>"
                  "<li>In PowerPoint, choose Slide Show &gt; Set Up Slide Show &gt; "
                  "<i>Browsed by an individual (window)</i>.</li>"
                  "<li>Start the slide show, and choose <i>PowerPoint slide show</i> here. "
                  "It is found as soon as it starts, even after the project is opened again.</li>"
                  "<li>Change slides by clicking in the slide show window, or with your remote. "
                  "The window may stay behind others, but must not be minimized.</li></ol>"
                  "To keep a full-screen slide show instead, show it on your main screen "
                  "(Slide Show &gt; Monitor) with Presenter View off, so the projector stays free for "
                  "the output of MapMap. The input shape can crop the title bar of a window."));
  tip->setMinimumWidth(fontMetrics().averageCharWidth() * TEXT_WIDTH_CHARACTERS);
  layout->addWidget(tip);

  QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(buttons);

  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(refresh, &QPushButton::clicked, this, &ScreenCaptureDialog::_refresh);
  connect(_targets, &QComboBox::currentIndexChanged, this, &ScreenCaptureDialog::_updateWarning);

  _refresh();
}

QString ScreenCaptureDialog::uri() const
{
  return _targets->currentData().toString();
}

void ScreenCaptureDialog::_refresh()
{
  const QString current = uri();
  _targets->clear();

  // Any slide show, first: it is found again when the deck or its title changes.
  const QString slideShow = ScreenCaptureImpl::windowUri(ScreenCaptureImpl::POWERPOINT_SLIDE_SHOW);
  _targets->addItem(ScreenCaptureImpl::describe(slideShow), slideShow);
  _targets->setItemData(0, tr("Whichever PowerPoint slide show is running, as soon as it starts."),
                        Qt::ToolTipRole);

  for (const ScreenCaptureImpl::Target& target : ScreenCaptureImpl::availableTargets())
    _targets->addItem(target.label, target.uri);

  const int index = _targets->findData(current);
  _targets->setCurrentIndex(index >= 0 ? index : 0);
  _updateWarning();
}

void ScreenCaptureDialog::_updateWarning()
{
  const bool onOutput = _outputScreen
      && uri() == ScreenCaptureImpl::screenUri(_outputScreen->name());
  _warning->setVisible(onOutput);
}

}
