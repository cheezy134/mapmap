/*
 * OutputKeystone.h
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

#ifndef OUTPUTKEYSTONE_H_
#define OUTPUTKEYSTONE_H_

#include <QPointF>
#include <QTransform>
#include <array>

namespace mmp {

class SettingGroup;

/**
 * The keystone correction of the whole output: where each corner of the image goes in the
 * output window, from 0 to 1 across its width and down its height. The image is drawn in the
 * quadrilateral of the four corners, in perspective, and black around it.
 *
 * It squares the image of a projector that is not straight in front of its screen, in place of
 * the keystone of the projector, which scales the image a second time and blurs it on
 * inexpensive ones. Kept in the project, under the settings of the group GROUP (see
 * MappingManager::settings()), and drawn by OutputPass.
 */
struct OutputKeystone
{
  /// The corners, in this order.
  enum Corner { TopLeft, TopRight, BottomRight, BottomLeft, CornerCount };

  /// Where each corner of the image goes, from 0 to 1, y down. By default, the corners of the window.
  std::array<QPointF, CornerCount> corners = {{ QPointF(0, 0), QPointF(1, 0), QPointF(1, 1), QPointF(0, 1) }};

  /// Returns true if the image fills the window as it is.
  bool isIdentity() const;

  /// Returns true if the four corners make a convex quadrilateral, in order, which the image can fill.
  bool isValid() const;

  /**
   * Returns the transform from a point of the window, from 0 to 1, y down, to the point of the
   * image drawn there, from 0 to 1, y down: outside the image when out of [0, 1]. The identity
   * when the corners are not valid.
   */
  QTransform windowToImage() const;

  /**
   * Returns the corners moved in by @a dx of the width and @a dy of the height: the left corners to
   * the right, the right ones to the left, the top ones down and the bottom ones up. Negative
   * values move them out. To bring back in the edges that a projector crops (overscan). Each
   * coordinate stays within [0, 1]. Returns the corners as they are when the left ones would pass
   * the right ones, or the top ones the bottom ones, which would turn the image over.
   */
  OutputKeystone inset(double dx, double dy) const;

  /// Reads the corners from the settings of the group GROUP.
  static OutputKeystone fromSettings(const SettingGroup* group);

  /// Writes the corners into the settings of the group GROUP.
  void writeTo(SettingGroup* group) const;

  /// Declares the settings of the corners in @a group, by default at the corners of the window.
  static void declareSettings(SettingGroup* group);

  /// Returns the id of the setting of one coordinate of a corner, such as "top_left_x".
  static QString settingId(Corner corner, bool y);

  /// The id of the group of settings, in project files, OSC (/mapmap/project/output_keystone/...) and MCP.
  static const char* GROUP;
};

}

#endif /* OUTPUTKEYSTONE_H_ */
