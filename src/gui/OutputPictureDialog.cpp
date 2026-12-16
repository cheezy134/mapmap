/*
 * OutputPictureDialog.cpp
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

#include "OutputPictureDialog.h"

#include "Inspector.h"
#include "MappingManager.h"
#include "PictureAdjustment.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace mmp {

namespace {

/// Size of the dialog, in pixels: wide enough for the sliders of the inspector, and high
/// enough for all its rows without scrolling.
const int DIALOG_WIDTH = 460;
const int DIALOG_HEIGHT = 620;
/// Height kept for the rows of the inspector, in pixels.
const int INSPECTOR_MIN_HEIGHT = 340;

}

OutputPictureDialog::OutputPictureDialog(MappingManager* manager, QWidget* parent)
  : QDialog(parent),
    _manager(manager),
    _presets(new QComboBox),
    _presetDescription(new QLabel),
    _page(nullptr),
    _customIndex(-1)
{
  setWindowTitle(tr("Output Picture"));
  setModal(false);

  for (const PicturePreset& preset : PicturePreset::builtIn())
    _presets->addItem(preset.name);
  _customIndex = _presets->count();
  _presets->addItem(tr("Custom"));
  _presetDescription->setWordWrap(true);

  QFormLayout* presetForm = new QFormLayout;
  presetForm->addRow(tr("Preset"), _presets);

  Inspector* inspector = new Inspector;
  // The paths of the controls are those of the project, as in OSC and links: the whole tree,
  // showing only the group of the picture.
  _page = inspector->addPage(tr("Picture"), manager->settings(), QStringLiteral("outputPicture"));
  _page->setFocusGroup(QLatin1String(PictureAdjustment::GROUP));
  inspector->setMinimumHeight(INSPECTOR_MIN_HEIGHT);

  QLabel* help = new QLabel(tr("Applied to the whole output, after all the layers, as the picture menu of "
                               "a projector. Turn the projector's own keystone and \"dynamic\" modes off, "
                               "then start from a preset. The editor keeps showing the image as it is."));
  help->setWordWrap(true);

  QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close | QDialogButtonBox::Reset);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
  connect(buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, this, [this]() {
    _manager->setOutputPicture(PictureAdjustment());
  });

  QVBoxLayout* layout = new QVBoxLayout(this);
  layout->addLayout(presetForm);
  layout->addWidget(_presetDescription);
  layout->addWidget(inspector, 1);
  layout->addWidget(help);
  layout->addWidget(buttons);

  connect(_presets, &QComboBox::activated, this, &OutputPictureDialog::_applyPreset);

  // The settings change from here, from OSC, MIDI or a project opened: the rows and the preset follow.
  const QString prefix = QLatin1String(PictureAdjustment::GROUP) + QLatin1Char('/');
  connect(manager, &MappingManager::settingChanged, this, [this, prefix](const QString& path, const QVariant&) {
    if (path.startsWith(prefix))
      _page->refresh(path);
  });
  connect(manager, &MappingManager::outputPictureChanged, this, &OutputPictureDialog::_showMatchingPreset);
  _showMatchingPreset();
  resize(DIALOG_WIDTH, DIALOG_HEIGHT);
}

void OutputPictureDialog::_showMatchingPreset()
{
  const PictureAdjustment current = _manager->outputPicture();
  const QList<PicturePreset> presets = PicturePreset::builtIn();
  int index = _customIndex;
  for (int i = 0; i < presets.size(); i++)
    if (presets.at(i).adjustment.isCloseTo(current))
    {
      index = i;
      break;
    }
  QSignalBlocker blocker(_presets);
  _presets->setCurrentIndex(index);
  _presetDescription->setText(index == _customIndex ? tr("Your own adjustments.")
                                                    : presets.at(index).description);
}

void OutputPictureDialog::_applyPreset(int index)
{
  const QList<PicturePreset> presets = PicturePreset::builtIn();
  if (index >= 0 && index < presets.size())
    _manager->setOutputPicture(presets.at(index).adjustment);
  else
    _showMatchingPreset();
}

}
