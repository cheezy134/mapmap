/*
 * SetupTestCard.cpp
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

#include "SetupTestCard.h"

#include <QCoreApplication>
#include <QFont>
#include <QPainter>
#include <QPolygon>
#include <algorithm>

namespace mmp {

namespace {

/// Cells of the grid across the width; down the height, as many as make them square.
const int GRID_COLUMNS = 16;
/// Grey of the grid, out of 255: visible without hiding the rest.
const int GRID_GREY = 90;
/// Grey of the background, out of 255.
const int BACKGROUND_GREY = 0;
/// Size of the arrows towards the edges, as a part of the height.
const double ARROW_SIZE = 1.0 / 30;
/// Height of a band of colours or of greys, as a part of the height.
const double BAND_HEIGHT = 1.0 / 12;
/// Margin of the bands from the edges, as a part of the height.
const double BAND_MARGIN = 1.0 / 10;
/// Size of the focus target in the middle, as a part of the height.
const double TARGET_SIZE = 1.0 / 3;
/// Text sizes of the focus target, in pixels, from large to tiny.
const int TEXT_SIZES[] = { 32, 20, 14, 10, 8, 6 };
/// Percent steps of the darkest greys from black, and of the lightest from white.
const int NEAR_PERCENTS[SetupTestCard::NEAR_STEPS] = { 2, 4, 6, 8, 10 };
const int PERCENT = 100;
const int FULL = 255;

QString tr(const char* text)
{
  return QCoreApplication::translate("SetupTestCard", text);
}

/// Returns the grey of @a percent from black.
QColor greyOf(double percent)
{
  const int level = qRound(FULL * percent / PERCENT);
  return QColor(level, level, level);
}

/// Draws a row of patches of @a colors over @a rect.
void drawBand(QPainter* painter, const QRect& rect, const QList<QColor>& colors)
{
  const int count = int(colors.size());
  for (int i = 0; i < count; i++)
  {
    const int left = rect.left() + rect.width() * i / count;
    const int right = rect.left() + rect.width() * (i + 1) / count;
    painter->fillRect(QRect(left, rect.top(), right - left, rect.height()), colors.at(i));
  }
}

/// Draws a square of lines of one pixel, every other pixel, across or down.
void drawLines(QPainter* painter, const QRect& rect, bool across)
{
  painter->setPen(QPen(Qt::white, 1));
  if (across)
    for (int y = rect.top(); y <= rect.bottom(); y += 2)
      painter->drawLine(rect.left(), y, rect.right(), y);
  else
    for (int x = rect.left(); x <= rect.right(); x += 2)
      painter->drawLine(x, rect.top(), x, rect.bottom());
}

} // namespace

void SetupTestCard::draw(QPainter* painter, const QSize& size)
{
  const int width = size.width();
  const int height = size.height();
  if (width <= 0 || height <= 0)
    return;
  painter->save();
  // Pixel for pixel: no smoothing that would blur the lines of one pixel.
  painter->setRenderHint(QPainter::Antialiasing, false);
  painter->setRenderHint(QPainter::TextAntialiasing, true);
  painter->fillRect(QRect(0, 0, width, height), greyOf(BACKGROUND_GREY));

  // The grid, of square cells from the middle.
  painter->setPen(QPen(QColor(GRID_GREY, GRID_GREY, GRID_GREY), 1));
  const int cell = std::max(1, width / GRID_COLUMNS);
  for (int x = width / 2 % cell; x < width; x += cell)
    painter->drawLine(x, 0, x, height - 1);
  for (int y = height / 2 % cell; y < height; y += cell)
    painter->drawLine(0, y, width - 1, y);

  // The circle, round when the aspect ratio is right.
  const int radius = height * 2 / 5;
  painter->setRenderHint(QPainter::Antialiasing, true);
  painter->setPen(QPen(Qt::white, 2));
  painter->setBrush(Qt::NoBrush);
  painter->drawEllipse(QPoint(width / 2, height / 2), radius, radius);
  painter->setRenderHint(QPainter::Antialiasing, false);

  // The edges, and the arrows towards them.
  painter->setPen(QPen(Qt::white, 1));
  painter->drawRect(0, 0, width - 1, height - 1);
  const int arrow = std::max(4, int(height * ARROW_SIZE));
  painter->setPen(Qt::NoPen);
  painter->setBrush(Qt::white);
  const QPoint middle(width / 2, height / 2);
  painter->drawPolygon(QPolygon({ QPoint(middle.x(), 2), QPoint(middle.x() - arrow, 2 + arrow), QPoint(middle.x() + arrow, 2 + arrow) }));
  painter->drawPolygon(QPolygon({ QPoint(middle.x(), height - 3), QPoint(middle.x() - arrow, height - 3 - arrow), QPoint(middle.x() + arrow, height - 3 - arrow) }));
  painter->drawPolygon(QPolygon({ QPoint(2, middle.y()), QPoint(2 + arrow, middle.y() - arrow), QPoint(2 + arrow, middle.y() + arrow) }));
  painter->drawPolygon(QPolygon({ QPoint(width - 3, middle.y()), QPoint(width - 3 - arrow, middle.y() - arrow), QPoint(width - 3 - arrow, middle.y() + arrow) }));

  // The colours, above the middle.
  const int band = std::max(4, int(height * BAND_HEIGHT));
  const int margin = int(height * BAND_MARGIN);
  const QRect colorBand(width / 8, margin, width * 3 / 4, band);
  drawBand(painter, colorBand, { Qt::white, Qt::yellow, Qt::cyan, Qt::green, Qt::magenta, Qt::red, Qt::blue });

  // The greys, under the middle: all of them, then the darkest and the lightest apart.
  const QRect greyBand(width / 8, height - margin - 2 * band, width * 3 / 4, band);
  QList<QColor> greys;
  for (int i = 0; i < GREY_STEPS; i++)
    greys << greyOf(double(PERCENT) * i / (GREY_STEPS - 1));
  drawBand(painter, greyBand, greys);
  QList<QColor> darkest;
  QList<QColor> lightest;
  darkest << greyOf(0);
  for (int percent : NEAR_PERCENTS)
  {
    darkest << greyOf(percent);
    lightest.prepend(greyOf(PERCENT - percent));
  }
  lightest << greyOf(PERCENT);
  drawBand(painter, QRect(greyBand.left(), greyBand.bottom() + 1, greyBand.width() / 2, band), darkest);
  drawBand(painter, QRect(greyBand.center().x(), greyBand.bottom() + 1, greyBand.width() - greyBand.width() / 2, band), lightest);
  // A frame around the greys, so that the black steps stand apart from the background.
  painter->setPen(QPen(QColor(GRID_GREY, GRID_GREY, GRID_GREY), 1));
  painter->setBrush(Qt::NoBrush);
  painter->drawRect(greyBand.adjusted(-1, -1, 0, band));

  // The focus target in the middle: lines across, lines down, and text from large to tiny.
  const int target = int(height * TARGET_SIZE);
  const QRect area(middle.x() - target / 2, middle.y() - target / 2, target, target);
  painter->fillRect(area, Qt::black);
  const int half = target / 2;
  drawLines(painter, QRect(area.left(), area.top(), half, half), true);
  drawLines(painter, QRect(area.left() + half, area.top() + half, target - half, target - half), false);
  painter->setPen(Qt::white);
  int y = area.top();
  const QRect textArea(area.left() + half + 4, area.top(), target - half - 4, half);
  for (int pixels : TEXT_SIZES)
  {
    QFont font = painter->font();
    font.setPixelSize(pixels);
    painter->setFont(font);
    if (y + pixels > textArea.bottom())
      break;
    painter->drawText(QRect(textArea.left(), y, textArea.width(), pixels + 2), Qt::AlignLeft | Qt::AlignTop,
                      tr("Focus"));
    y += pixels + 2;
  }
  QFont font = painter->font();
  font.setPixelSize(std::max(TEXT_SIZES[0] / 2, band / 3));
  painter->setFont(font);
  painter->drawText(QRect(area.left(), area.top() + half, half, target - half), Qt::AlignCenter | Qt::TextWordWrap,
                    QStringLiteral("%1 × %2").arg(width).arg(height));
  painter->restore();
}

}
