/*
 * OutputKeystoneDialog.h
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

#ifndef OUTPUTKEYSTONEDIALOG_H_
#define OUTPUTKEYSTONEDIALOG_H_

#include "OutputKeystone.h"

#include <QDialog>
#include <QSize>
#include <functional>

class QButtonGroup;
class QLabel;

namespace mmp {

class MappingManager;

/**
 * Squares the image of a projector that is not straight in front of its screen: choose a corner,
 * then move it with the arrows, of the dialog or of the keyboard, a pixel at a time, ten with
 * Shift, while watching the projection. While the dialog is shown, the output draws an outline
 * around the image and a ring around the corner chosen (see guidesChanged()).
 */
class OutputKeystoneDialog : public QDialog
{
  Q_OBJECT

public:
  /**
   * Creates the dialog for the keystone of the output of @a manager. @a outputPixels gives the
   * size of the output window in pixels, so that an arrow moves a corner by one of them.
   */
  OutputKeystoneDialog(MappingManager* manager, std::function<QSize()> outputPixels, QWidget* parent = nullptr);

  /// Returns the corner chosen.
  OutputKeystone::Corner corner() const { return _corner; }

  /**
   * Moves the corner chosen by @a dx and @a dy pixels of the output, to the right and down.
   * Refused, and returns false, when the image would no longer be a convex quadrilateral.
   */
  bool moveCorner(int dx, int dy);

  /**
   * Moves all the corners in by @a pixels of the output, out when negative: to bring back the
   * edges that a projector crops. Refused, and returns false, when the image would turn over.
   */
  bool shrink(int pixels);

signals:
  /// The guides should be shown or hidden on the output, around the corner chosen.
  void guidesChanged(bool shown, int corner);

protected:
  void keyPressEvent(QKeyEvent* event) override;
  void showEvent(QShowEvent* event) override;
  void hideEvent(QHideEvent* event) override;

private:
  void _chooseCorner(int corner);
  void _showPosition();

  MappingManager* _manager;
  std::function<QSize()> _outputPixels;
  OutputKeystone::Corner _corner;
  QButtonGroup* _cornerButtons;
  QLabel* _position;
};

}

#endif /* OUTPUTKEYSTONEDIALOG_H_ */
