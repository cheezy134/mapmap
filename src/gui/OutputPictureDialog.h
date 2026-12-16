/*
 * OutputPictureDialog.h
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

#ifndef OUTPUTPICTUREDIALOG_H_
#define OUTPUTPICTUREDIALOG_H_

#include <QDialog>

class QComboBox;
class QLabel;

namespace mmp {

class InspectorPage;
class MappingManager;

/**
 * The picture of the whole output, as the menu of a projector: a preset, then the brightness,
 * the contrast, the saturation, the gamma, the colour temperature and the tint, applied as they
 * move. Stays open beside the main window, without blocking it, so that the output can be
 * watched while adjusting it.
 */
class OutputPictureDialog : public QDialog
{
  Q_OBJECT

public:
  /// Creates the dialog for the picture of the output of @a manager.
  OutputPictureDialog(MappingManager* manager, QWidget* parent = nullptr);

private:
  /// Shows the preset that the settings match, or "Custom".
  void _showMatchingPreset();

  /// Applies the preset at @a index of the menu.
  void _applyPreset(int index);

  MappingManager* _manager;
  QComboBox* _presets;
  QLabel* _presetDescription;
  InspectorPage* _page;
  /// Index of the item "Custom" in the menu of presets.
  int _customIndex;
};

}

#endif /* OUTPUTPICTUREDIALOG_H_ */
