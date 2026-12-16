/*
 * OutputKeystone.cpp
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

#include "OutputKeystone.h"

#include "Setting.h"

#include <QCoreApplication>
#include <QPolygonF>
#include <cmath>

namespace mmp {

const char* OutputKeystone::GROUP = "output_keystone";

namespace {

/// Bounds of each coordinate: a corner stays in the window.
const double MIN_COORDINATE = 0.0;
const double MAX_COORDINATE = 1.0;

/// Two coordinates within this of each other are the same: well under a pixel of a 8K output.
const double CLOSE_ENOUGH = 1e-5;

/// The names of the corners in the ids of their settings.
const char* const CORNER_IDS[OutputKeystone::CornerCount] = { "top_left", "top_right", "bottom_right", "bottom_left" };

QString tr(const char* text)
{
  return QCoreApplication::translate("OutputKeystone", text);
}

/// Returns the z of the cross product of (b - a) and (c - b).
double turn(const QPointF& a, const QPointF& b, const QPointF& c)
{
  const QPointF u = b - a;
  const QPointF v = c - b;
  return u.x() * v.y() - u.y() * v.x();
}

} // namespace

bool OutputKeystone::isIdentity() const
{
  const OutputKeystone identity;
  for (int i = 0; i < CornerCount; i++)
    if (std::abs(corners[i].x() - identity.corners[i].x()) > CLOSE_ENOUGH
        || std::abs(corners[i].y() - identity.corners[i].y()) > CLOSE_ENOUGH)
      return false;
  return true;
}

bool OutputKeystone::isValid() const
{
  // Convex and in order: every turn goes the same way, clockwise on the screen (y down).
  for (int i = 0; i < CornerCount; i++)
  {
    const double z = turn(corners[i], corners[(i + 1) % CornerCount], corners[(i + 2) % CornerCount]);
    if (z <= 0.0)
      return false;
  }
  return true;
}

QTransform OutputKeystone::windowToImage() const
{
  if (isIdentity() || !isValid())
    return QTransform();
  QPolygonF quad;
  for (const QPointF& corner : corners)
    quad << corner;
  QTransform imageToWindow;
  if (!QTransform::squareToQuad(quad, imageToWindow))
    return QTransform();
  bool invertible = false;
  const QTransform inverse = imageToWindow.inverted(&invertible);
  return invertible ? inverse : QTransform();
}

QString OutputKeystone::settingId(Corner corner, bool y)
{
  return QLatin1String(CORNER_IDS[corner]) + (y ? QLatin1String("_y") : QLatin1String("_x"));
}

OutputKeystone OutputKeystone::fromSettings(const SettingGroup* group)
{
  OutputKeystone keystone;
  if (!group)
    return keystone;
  for (int i = 0; i < CornerCount; i++)
  {
    const Setting* x = group->find(settingId(Corner(i), false));
    const Setting* y = group->find(settingId(Corner(i), true));
    if (x && y)
      keystone.corners[i] = QPointF(x->value().toDouble(), y->value().toDouble());
  }
  return keystone;
}

void OutputKeystone::writeTo(SettingGroup* group) const
{
  if (!group)
    return;
  for (int i = 0; i < CornerCount; i++)
  {
    if (Setting* x = group->find(settingId(Corner(i), false)))
      x->setValue(corners[i].x());
    if (Setting* y = group->find(settingId(Corner(i), true)))
      y->setValue(corners[i].y());
  }
}

void OutputKeystone::declareSettings(SettingGroup* group)
{
  const OutputKeystone identity;
  const QString labels[CornerCount] = { tr("Top Left"), tr("Top Right"), tr("Bottom Right"), tr("Bottom Left") };
  for (int i = 0; i < CornerCount; i++)
  {
    group->addSetting(SettingInfo::number(settingId(Corner(i), false), tr("%1, Across").arg(labels[i]))
                      .bounds(MIN_COORDINATE, MAX_COORDINATE)
                      .defaultValue(identity.corners[i].x())
                      .description(tr("Where this corner of the image goes across the output, from 0, the "
                                      "left edge, to 1, the right edge.")));
    group->addSetting(SettingInfo::number(settingId(Corner(i), true), tr("%1, Down").arg(labels[i]))
                      .bounds(MIN_COORDINATE, MAX_COORDINATE)
                      .defaultValue(identity.corners[i].y())
                      .description(tr("Where this corner of the image goes down the output, from 0, the "
                                      "top edge, to 1, the bottom edge.")));
  }
}

}
