/*
 * PictureAdjustment.cpp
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

#include "PictureAdjustment.h"

#include "Setting.h"

#include <QCoreApplication>
#include <algorithm>
#include <cmath>

namespace mmp {

const char* PictureAdjustment::GROUP      = "output_picture";
const char* PictureAdjustment::BRIGHTNESS = "brightness";
const char* PictureAdjustment::CONTRAST   = "contrast";
const char* PictureAdjustment::SATURATION = "saturation";
const char* PictureAdjustment::GAMMA      = "gamma";
const char* PictureAdjustment::WARMTH     = "warmth";
const char* PictureAdjustment::TINT       = "tint";

namespace {

/// Bounds of each setting.
const double MIN_BRIGHTNESS = -1.0;
const double MAX_BRIGHTNESS = 1.0;
/// The slider of the brightness covers less than its bounds: a fourth is already much.
const double BRIGHTNESS_SLIDER = 0.25;
const double MIN_CONTRAST = 0.0;
const double MAX_CONTRAST = 2.0;
const double MIN_SATURATION = 0.0;
const double MAX_SATURATION = 2.0;
const double MIN_GAMMA = 0.5;
const double MAX_GAMMA = 2.5;
const double MIN_COLOR_SHIFT = -1.0;
const double MAX_COLOR_SHIFT = 1.0;

/// A value from 0 to 1 is shown in percent.
const double PERCENT_DISPLAY_SCALE = 100.0;

/// How much of red and of blue the warmth moves at its ends: a warmth of 1 is about the step from
/// a projector at 9300 K, as many of the lower range are, to 6500 K.
const double WARMTH_RED_GAIN = 0.10;
const double WARMTH_BLUE_GAIN = 0.25;
/// How much of green the tint moves at its ends.
const double TINT_GREEN_GAIN = 0.15;

/// Two adjustments within this of each other, setting by setting, are the same.
const double CLOSE_ENOUGH = 0.01;

QString tr(const char* text)
{
  return QCoreApplication::translate("PictureAdjustment", text);
}

} // namespace

bool PictureAdjustment::isIdentity() const
{
  return isCloseTo(PictureAdjustment());
}

QVector3D PictureAdjustment::channelGains() const
{
  const double red = 1.0 + WARMTH_RED_GAIN * warmth;
  const double green = 1.0 - TINT_GREEN_GAIN * tint;
  const double blue = 1.0 - WARMTH_BLUE_GAIN * warmth;
  const double largest = std::max({ red, green, blue });
  return QVector3D(float(red / largest), float(green / largest), float(blue / largest));
}

bool PictureAdjustment::isCloseTo(const PictureAdjustment& other) const
{
  return std::abs(brightness - other.brightness) < CLOSE_ENOUGH
      && std::abs(contrast - other.contrast) < CLOSE_ENOUGH
      && std::abs(saturation - other.saturation) < CLOSE_ENOUGH
      && std::abs(gamma - other.gamma) < CLOSE_ENOUGH
      && std::abs(warmth - other.warmth) < CLOSE_ENOUGH
      && std::abs(tint - other.tint) < CLOSE_ENOUGH;
}

PictureAdjustment PictureAdjustment::fromSettings(const SettingGroup* group)
{
  PictureAdjustment adjustment;
  if (!group)
    return adjustment;
  auto read = [group](const char* id, double fallback) {
    const Setting* setting = group->find(QLatin1String(id));
    return setting ? setting->value().toDouble() : fallback;
  };
  adjustment.brightness = read(BRIGHTNESS, adjustment.brightness);
  adjustment.contrast = read(CONTRAST, adjustment.contrast);
  adjustment.saturation = read(SATURATION, adjustment.saturation);
  adjustment.gamma = read(GAMMA, adjustment.gamma);
  adjustment.warmth = read(WARMTH, adjustment.warmth);
  adjustment.tint = read(TINT, adjustment.tint);
  return adjustment;
}

void PictureAdjustment::writeTo(SettingGroup* group) const
{
  if (!group)
    return;
  auto write = [group](const char* id, double value) {
    if (Setting* setting = group->find(QLatin1String(id)))
      setting->setValue(value);
  };
  write(BRIGHTNESS, brightness);
  write(CONTRAST, contrast);
  write(SATURATION, saturation);
  write(GAMMA, gamma);
  write(WARMTH, warmth);
  write(TINT, tint);
}

void PictureAdjustment::declareSettings(SettingGroup* group)
{
  const PictureAdjustment identity;
  group->addSetting(SettingInfo::number(BRIGHTNESS, tr("Brightness"))
                    .bounds(MIN_BRIGHTNESS, MAX_BRIGHTNESS)
                    .sliderRange(-BRIGHTNESS_SLIDER, BRIGHTNESS_SLIDER)
                    .defaultValue(identity.brightness)
                    .unit(SettingInfo::Percent)
                    .displayScale(PERCENT_DISPLAY_SCALE)
                    .description(tr("Lightens or darkens the whole output, black included.")));
  group->addSetting(SettingInfo::number(CONTRAST, tr("Contrast"))
                    .bounds(MIN_CONTRAST, MAX_CONTRAST)
                    .defaultValue(identity.contrast)
                    .unit(SettingInfo::Percent)
                    .displayScale(PERCENT_DISPLAY_SCALE)
                    .description(tr("Spreads the dark and the light parts apart, or brings them together. "
                                    "Above 100 %, an image washed out by the light of the room regains depth.")));
  group->addSetting(SettingInfo::number(SATURATION, tr("Saturation"))
                    .bounds(MIN_SATURATION, MAX_SATURATION)
                    .defaultValue(identity.saturation)
                    .unit(SettingInfo::Percent)
                    .displayScale(PERCENT_DISPLAY_SCALE)
                    .description(tr("How strong the colors are: 0 % for greys.")));
  group->addSetting(SettingInfo::number(GAMMA, tr("Gamma"))
                    .bounds(MIN_GAMMA, MAX_GAMMA)
                    .defaultValue(identity.gamma)
                    .description(tr("Above 1, lightens the shadows and the half tones without greying the "
                                    "black nor clipping the white: the first thing to try on a dim projector.")));
  group->addSetting(SettingInfo::number(WARMTH, tr("Warmth"))
                    .bounds(MIN_COLOR_SHIFT, MAX_COLOR_SHIFT)
                    .defaultValue(identity.warmth)
                    .unit(SettingInfo::Percent)
                    .displayScale(PERCENT_DISPLAY_SCALE)
                    .description(tr("Warmer to the right, bluer to the left. Many inexpensive projectors are "
                                    "bluish: a warmth of 20 to 40 % makes white look white.")));
  group->addSetting(SettingInfo::number(TINT, tr("Tint"))
                    .bounds(MIN_COLOR_SHIFT, MAX_COLOR_SHIFT)
                    .defaultValue(identity.tint)
                    .unit(SettingInfo::Percent)
                    .displayScale(PERCENT_DISPLAY_SCALE)
                    .description(tr("More magenta to the right, greener to the left.")));
}

QList<PicturePreset> PicturePreset::builtIn()
{
  QList<PicturePreset> presets;
  presets << PicturePreset { tr("As It Is"), tr("No adjustment: the image as the layers make it."),
                             PictureAdjustment() };

  PictureAdjustment darkRoom;
  darkRoom.contrast = 1.05;
  darkRoom.saturation = 1.10;
  darkRoom.gamma = 1.10;
  darkRoom.warmth = 0.25;
  presets << PicturePreset { tr("Budget Projector, Dark Room"),
                             tr("For an inexpensive projector in the dark: lighter half tones, "
                                "a little more color, the blue tint taken away."),
                             darkRoom };

  PictureAdjustment dimRoom;
  dimRoom.brightness = 0.02;
  dimRoom.contrast = 1.15;
  dimRoom.saturation = 1.20;
  dimRoom.gamma = 1.25;
  dimRoom.warmth = 0.20;
  presets << PicturePreset { tr("Budget Projector, Some Room Light"),
                             tr("For an inexpensive projector with lamps on or curtains open: brighter "
                                "half tones and stronger colors to hold against the light."),
                             dimRoom };

  PictureAdjustment brightRoom;
  brightRoom.contrast = 1.30;
  brightRoom.saturation = 1.35;
  brightRoom.gamma = 1.40;
  brightRoom.warmth = 0.10;
  presets << PicturePreset { tr("Washed Out by Room Light"),
                             tr("When the image looks grey and faded, as in a lit office or outdoors "
                                "at dusk: as much depth and color as the projector can give."),
                             brightRoom };

  PictureAdjustment warm;
  warm.warmth = 0.35;
  presets << PicturePreset { tr("Remove Blue Tint"),
                             tr("Only warms up the colors of a bluish projector, so that white looks white."),
                             warm };

  PictureAdjustment vivid;
  vivid.contrast = 1.10;
  vivid.saturation = 1.40;
  vivid.warmth = 0.10;
  presets << PicturePreset { tr("Vivid"),
                             tr("Strong colors for cartoons, holiday decorations and parties."),
                             vivid };
  return presets;
}

}
