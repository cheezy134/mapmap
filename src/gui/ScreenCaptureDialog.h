/*
 * ScreenCaptureDialog.h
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

#ifndef SCREEN_CAPTURE_DIALOG_H_
#define SCREEN_CAPTURE_DIALOG_H_

#include <QDialog>
#include <QPointer>

class QComboBox;
class QLabel;
class QScreen;

namespace mmp {

/**
 * Asks which monitor or window a new screen capture source shows, and tells how
 * to show a PowerPoint slide show in a window that MapMap can capture.
 */
class ScreenCaptureDialog : public QDialog
{
  Q_OBJECT

public:
  /**
   * Creates the dialog.
   *
   * @param outputScreen The monitor that shows the output of MapMap, if any: the
   *        dialog warns that capturing it would show the capture in itself.
   * @param parent The parent widget.
   */
  ScreenCaptureDialog(QScreen* outputScreen, QWidget* parent = nullptr);

  /// Returns the URI of what was chosen: "screen:<name>" or "window:<title>".
  QString uri() const;

private slots:
  // Lists again the monitors and windows open now, keeping the choice.
  void _refresh();

  // Shows or hides the warning for the monitor of the output.
  void _updateWarning();

private:
  QComboBox* _targets;
  QLabel* _warning;
  QPointer<QScreen> _outputScreen;
};

}

#endif /* SCREEN_CAPTURE_DIALOG_H_ */
