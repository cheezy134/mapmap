/*
 * PictureAdjustment.h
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

#ifndef PICTUREADJUSTMENT_H_
#define PICTUREADJUSTMENT_H_

#include <QList>
#include <QString>
#include <QVector3D>

namespace mmp {

class SettingGroup;

/**
 * The picture adjustments of the whole output, as the menu of a projector has them: applied to
 * every pixel of the output, after all the layers, in this order: contrast and brightness,
 * saturation, colour temperature and tint, gamma.
 *
 * They make up for the projector: a dim or bluish projector, a room that is not dark. They are
 * kept in the project, under the settings of the group OUTPUT_PICTURE (see
 * MappingManager::settings()), and drawn by OutputPass.
 */
struct PictureAdjustment
{
  /// Added to each channel, from -1 to 1: 0 leaves the image as it is.
  double brightness = 0.0;
  /// Spreads each channel away from the middle grey, or towards it: 1 leaves the image as it is.
  double contrast = 1.0;
  /// 0 for greys, 1 for the image as it is, 2 for colours twice as strong.
  double saturation = 1.0;
  /// Above 1, lightens the shadows and the half tones without touching black nor white; below,
  /// darkens them. 1 leaves the image as it is.
  double gamma = 1.0;
  /// From -1, bluer, to 1, warmer (redder): 0 leaves the image as it is.
  double warmth = 0.0;
  /// From -1, greener, to 1, more magenta: 0 leaves the image as it is.
  double tint = 0.0;

  /// Returns true if the adjustment leaves every pixel as it is.
  bool isIdentity() const;

  /**
   * Returns what red, green and blue are multiplied by for the warmth and the tint, the
   * largest being 1, so that white stays as bright as it can and never clips.
   */
  QVector3D channelGains() const;

  /// Returns true if both adjust alike, within a hundredth.
  bool isCloseTo(const PictureAdjustment& other) const;

  /// Reads the adjustment from the settings of the group OUTPUT_PICTURE.
  static PictureAdjustment fromSettings(const SettingGroup* group);

  /// Writes the adjustment into the settings of the group OUTPUT_PICTURE.
  void writeTo(SettingGroup* group) const;

  /**
   * Declares the settings of the adjustment in @a group, with their bounds and their default
   * values, those of the image as it is.
   */
  static void declareSettings(SettingGroup* group);

  /// The id of the group of settings, in project files, OSC (/mapmap/project/output_picture/...) and MCP.
  static const char* GROUP;
  // The ids of the settings in the group.
  static const char* BRIGHTNESS;
  static const char* CONTRAST;
  static const char* SATURATION;
  static const char* GAMMA;
  static const char* WARMTH;
  static const char* TINT;
};

/// A named set of picture adjustments, offered in the dialog of the picture of the output.
struct PicturePreset
{
  /// Translated name.
  QString name;
  /// Translated explanation of when it helps.
  QString description;
  PictureAdjustment adjustment;

  /**
   * Returns the presets shipped with MapMap: the image as it is first, then starting points
   * for projectors of the lower range, which are dim and often bluish, in a dark room or not.
   */
  static QList<PicturePreset> builtIn();
};

}

#endif /* PICTUREADJUSTMENT_H_ */
