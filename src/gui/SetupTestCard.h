/*
 * SetupTestCard.h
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

#ifndef SETUPTESTCARD_H_
#define SETUPTESTCARD_H_

#include <QSize>

class QPainter;

namespace mmp {

/**
 * The test card to set up a projector, drawn pixel for pixel at the resolution of the output:
 *
 * - a line of one pixel on the four edges, with arrows towards them: where it is missing, the
 *   projector crops the image (overscan), and the keystone should bring the corners in;
 * - a grid and a circle, straight and round when the keystone and the aspect ratio are right;
 * - in the middle, lines of one pixel, across and down, and text from large to tiny, to set
 *   the focus until the finest is sharp;
 * - steps of grey from black to white, and the darkest and lightest steps apart, to set the
 *   brightness, the contrast and the gamma until each step can be told from its neighbours;
 * - bars of primary and secondary colours, to see the warmth and the tint.
 */
class SetupTestCard
{
public:
  /// Draws the card over the rectangle (0, 0, @a size) of @a painter, in its pixels.
  static void draw(QPainter* painter, const QSize& size);

  /// Steps of grey from black to white, both included.
  static const int GREY_STEPS = 11;

  /// Steps of the darkest and of the lightest greys, in percent from black or from white.
  static const int NEAR_STEPS = 5;
};

}

#endif /* SETUPTESTCARD_H_ */
