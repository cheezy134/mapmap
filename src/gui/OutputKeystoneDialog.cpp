/*
 * OutputKeystoneDialog.cpp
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

#include "OutputKeystoneDialog.h"

#include "MappingManager.h"

#include <QButtonGroup>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>

namespace mmp {

namespace {

/// Pixels of the output a corner moves by with Shift.
const int LARGE_STEP = 10;

/// Size of the buttons of the corners and of the arrows, in pixels.
const int BUTTON_SIZE = 36;

}

OutputKeystoneDialog::OutputKeystoneDialog(MappingManager* manager, std::function<QSize()> outputPixels,
                                           QWidget* parent)
  : QDialog(parent),
    _manager(manager),
    _outputPixels(std::move(outputPixels)),
    _corner(OutputKeystone::TopLeft),
    _cornerButtons(new QButtonGroup(this)),
    _position(new QLabel)
{
  setWindowTitle(tr("Output Keystone"));
  setModal(false);

  QLabel* help = new QLabel(tr("Turn the keystone of the projector off, so that it does not scale the image a "
                               "second time. Then choose a corner and move it with the arrows, or the arrow "
                               "keys, until the image is square on the screen: Shift moves 10 pixels. "
                               "1 to 4 choose the corners. If the projector crops the edges, Shrink "
                               "brings all of them in, + and - by the keyboard."));
  help->setWordWrap(true);

  // The corners where they are on the screen.
  QGridLayout* corners = new QGridLayout;
  const QString names[OutputKeystone::CornerCount] = { tr("Top left"), tr("Top right"),
                                                       tr("Bottom right"), tr("Bottom left") };
  const QPoint cells[OutputKeystone::CornerCount] = { QPoint(0, 0), QPoint(2, 0), QPoint(2, 2), QPoint(0, 2) };
  for (int i = 0; i < OutputKeystone::CornerCount; i++)
  {
    QPushButton* button = new QPushButton(QString::number(i + 1));
    button->setCheckable(true);
    button->setToolTip(names[i]);
    button->setFixedSize(BUTTON_SIZE, BUTTON_SIZE);
    // The arrow keys move the corner, rather than the focus between the buttons.
    button->setFocusPolicy(Qt::NoFocus);
    _cornerButtons->addButton(button, i);
    corners->addWidget(button, cells[i].y(), cells[i].x());
  }
  _cornerButtons->button(_corner)->setChecked(true);
  connect(_cornerButtons, &QButtonGroup::idClicked, this, &OutputKeystoneDialog::_chooseCorner);

  // The arrows around the middle of the corners.
  struct Arrow { Qt::ArrowType type; int dx; int dy; int row; int column; };
  const Arrow arrows[] = { { Qt::UpArrow, 0, -1, 0, 1 }, { Qt::LeftArrow, -1, 0, 1, 0 },
                           { Qt::RightArrow, 1, 0, 1, 2 }, { Qt::DownArrow, 0, 1, 2, 1 } };
  QGridLayout* pad = new QGridLayout;
  for (const Arrow& arrow : arrows)
  {
    QToolButton* button = new QToolButton;
    button->setArrowType(arrow.type);
    button->setAutoRepeat(true);
    button->setFixedSize(BUTTON_SIZE, BUTTON_SIZE);
    button->setFocusPolicy(Qt::NoFocus);
    connect(button, &QToolButton::clicked, this, [this, arrow]() {
      const int step = (QGuiApplication::keyboardModifiers() & Qt::ShiftModifier) ? LARGE_STEP : 1;
      moveCorner(arrow.dx * step, arrow.dy * step);
    });
    pad->addWidget(button, arrow.row, arrow.column);
  }

  QHBoxLayout* controls = new QHBoxLayout;
  controls->addLayout(corners);
  controls->addSpacing(BUTTON_SIZE);
  controls->addLayout(pad);
  controls->addSpacing(BUTTON_SIZE);

  // All the corners in or out, for projectors that crop the edges.
  QVBoxLayout* fit = new QVBoxLayout;
  struct Fit { QString text; QString tip; int pixels; };
  const Fit fits[] = { { tr("Shrink"), tr("Move all the corners in (+), 10 pixels with Shift"), 1 },
                       { tr("Grow"), tr("Move all the corners out (-), 10 pixels with Shift"), -1 } };
  for (const Fit& entry : fits)
  {
    QToolButton* button = new QToolButton;
    button->setText(entry.text);
    button->setToolTip(entry.tip);
    button->setAutoRepeat(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button->setMinimumWidth(2 * BUTTON_SIZE);
    const int pixels = entry.pixels;
    connect(button, &QToolButton::clicked, this, [this, pixels]() {
      const int step = (QGuiApplication::keyboardModifiers() & Qt::ShiftModifier) ? LARGE_STEP : 1;
      shrink(pixels * step);
    });
    fit->addWidget(button);
  }
  fit->addStretch(1);
  controls->addLayout(fit);
  controls->addStretch(1);

  QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close | QDialogButtonBox::Reset);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
  connect(buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, this, [this]() {
    _manager->setOutputKeystone(OutputKeystone());
  });
  for (QAbstractButton* button : buttons->buttons())
    button->setFocusPolicy(Qt::NoFocus);

  QVBoxLayout* layout = new QVBoxLayout(this);
  layout->addWidget(help);
  layout->addLayout(controls);
  layout->addWidget(_position);
  layout->addWidget(buttons);

  connect(manager, &MappingManager::outputKeystoneChanged, this, &OutputKeystoneDialog::_showPosition);
  _showPosition();
}

bool OutputKeystoneDialog::moveCorner(int dx, int dy)
{
  const QSize pixels = _outputPixels ? _outputPixels() : QSize();
  if (pixels.isEmpty())
    return false;
  OutputKeystone keystone = _manager->outputKeystone();
  QPointF& point = keystone.corners[_corner];
  point.setX(std::clamp(point.x() + double(dx) / pixels.width(), 0.0, 1.0));
  point.setY(std::clamp(point.y() + double(dy) / pixels.height(), 0.0, 1.0));
  if (!keystone.isValid())
    return false;
  _manager->setOutputKeystone(keystone);
  return true;
}

bool OutputKeystoneDialog::shrink(int pixels)
{
  const QSize size = _outputPixels ? _outputPixels() : QSize();
  if (size.isEmpty())
    return false;
  const OutputKeystone current = _manager->outputKeystone();
  const OutputKeystone keystone = current.inset(double(pixels) / size.width(), double(pixels) / size.height());
  if (keystone.corners == current.corners || !keystone.isValid())
    return false;
  _manager->setOutputKeystone(keystone);
  return true;
}

void OutputKeystoneDialog::keyPressEvent(QKeyEvent* event)
{
  const int step = (event->modifiers() & Qt::ShiftModifier) ? LARGE_STEP : 1;
  switch (event->key())
  {
  case Qt::Key_Left:  moveCorner(-step, 0); return;
  case Qt::Key_Right: moveCorner(step, 0);  return;
  case Qt::Key_Up:    moveCorner(0, -step); return;
  case Qt::Key_Down:  moveCorner(0, step);  return;
  // A pixel at a time: on many keyboards, + already takes Shift.
  case Qt::Key_Plus: case Qt::Key_Equal: shrink(1); return;
  case Qt::Key_Minus: case Qt::Key_Underscore: shrink(-1); return;
  case Qt::Key_1: case Qt::Key_2: case Qt::Key_3: case Qt::Key_4:
    _chooseCorner(event->key() - Qt::Key_1);
    return;
  default:
    QDialog::keyPressEvent(event);
  }
}

void OutputKeystoneDialog::showEvent(QShowEvent* event)
{
  QDialog::showEvent(event);
  emit guidesChanged(true, _corner);
}

void OutputKeystoneDialog::hideEvent(QHideEvent* event)
{
  QDialog::hideEvent(event);
  emit guidesChanged(false, _corner);
}

void OutputKeystoneDialog::_chooseCorner(int corner)
{
  if (corner < 0 || corner >= OutputKeystone::CornerCount)
    return;
  _corner = OutputKeystone::Corner(corner);
  _cornerButtons->button(corner)->setChecked(true);
  _showPosition();
  if (isVisible())
    emit guidesChanged(true, _corner);
}

void OutputKeystoneDialog::_showPosition()
{
  const QSize pixels = _outputPixels ? _outputPixels() : QSize();
  const QPointF point = _manager->outputKeystone().corners[_corner];
  _position->setText(pixels.isEmpty()
                     ? tr("Show the output to set the keystone.")
                     : tr("Corner %1 is at %2, %3 pixels of the output.")
                       .arg(int(_corner) + 1)
                       .arg(qRound(point.x() * pixels.width()))
                       .arg(qRound(point.y() * pixels.height())));
}

}
