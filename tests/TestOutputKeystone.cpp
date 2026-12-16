/*
 * TestOutputKeystone.cpp
 *
 * Unit tests for the keystone correction of the whole output (src/core/OutputKeystone) and its
 * place in the project.
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "TestOutputKeystone.h"

#include "MappingManager.h"
#include "OutputKeystone.h"
#include "ProjectReader.h"
#include "ProjectWriter.h"

#include <QBuffer>
#include <QJsonDocument>
#include <QJsonObject>

using namespace mmp;

namespace {

/// Most a mapped point may be off, in fractions of the window.
const double TOLERANCE = 1e-6;

/// A keystone of a projector aimed up and a little to the right.
OutputKeystone tilted()
{
  OutputKeystone keystone;
  keystone.corners = {{ QPointF(0.1, 0.05), QPointF(0.95, 0.0), QPointF(0.9, 1.0), QPointF(0.05, 0.9) }};
  return keystone;
}

bool near(const QPointF& a, const QPointF& b)
{
  return std::abs(a.x() - b.x()) < TOLERANCE && std::abs(a.y() - b.y()) < TOLERANCE;
}

} // namespace

void TestOutputKeystone::defaultFillsTheWindow()
{
  const OutputKeystone keystone;
  QVERIFY(keystone.isIdentity());
  QVERIFY(keystone.isValid());
  QVERIFY(keystone.windowToImage().isIdentity());
  QVERIFY(!tilted().isIdentity());
  QVERIFY(tilted().isValid());
}

void TestOutputKeystone::refusesQuadrilateralsTheImageCannotFill()
{
  // Two corners swapped: the sides cross.
  OutputKeystone crossed;
  std::swap(crossed.corners[OutputKeystone::TopLeft], crossed.corners[OutputKeystone::TopRight]);
  QVERIFY(!crossed.isValid());
  QVERIFY(crossed.windowToImage().isIdentity());

  // A corner pushed inside: concave.
  OutputKeystone concave;
  concave.corners[OutputKeystone::BottomRight] = QPointF(0.3, 0.3);
  QVERIFY(!concave.isValid());

  // Three corners in a line: flat.
  OutputKeystone flat;
  flat.corners[OutputKeystone::TopRight] = QPointF(0.5, 0.5);
  flat.corners[OutputKeystone::BottomRight] = QPointF(1.0, 1.0);
  flat.corners[OutputKeystone::TopLeft] = QPointF(0.0, 0.0);
  QVERIFY(!flat.isValid());
}

void TestOutputKeystone::mapsCornersToTheCornersOfTheImage()
{
  const OutputKeystone keystone = tilted();
  const QTransform toImage = keystone.windowToImage();
  const QPointF imageCorners[] = { QPointF(0, 0), QPointF(1, 0), QPointF(1, 1), QPointF(0, 1) };
  for (int i = 0; i < OutputKeystone::CornerCount; i++)
    QVERIFY2(near(toImage.map(keystone.corners[i]), imageCorners[i]), qPrintable(QString::number(i)));

  // The corners of the window are outside the image.
  const QPointF outside = toImage.map(QPointF(0, 0));
  QVERIFY(outside.x() < 0 || outside.y() < 0);
}

void TestOutputKeystone::keepsStraightLinesStraight()
{
  // The middle of the top edge of the image is on the line between the two top corners: a
  // perspective, not two triangles bent along a diagonal.
  const OutputKeystone keystone = tilted();
  const QTransform toWindow = keystone.windowToImage().inverted();
  const QPointF a = toWindow.map(QPointF(0.0, 0.5));
  const QPointF b = toWindow.map(QPointF(0.5, 0.5));
  const QPointF c = toWindow.map(QPointF(1.0, 0.5));
  const double cross = (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
  QVERIFY(std::abs(cross) < TOLERANCE);
}

void TestOutputKeystone::insetMovesEveryCornerIn()
{
  const OutputKeystone shrunk = OutputKeystone().inset(0.02, 0.03);
  QVERIFY(near(shrunk.corners[OutputKeystone::TopLeft], QPointF(0.02, 0.03)));
  QVERIFY(near(shrunk.corners[OutputKeystone::TopRight], QPointF(0.98, 0.03)));
  QVERIFY(near(shrunk.corners[OutputKeystone::BottomRight], QPointF(0.98, 0.97)));
  QVERIFY(near(shrunk.corners[OutputKeystone::BottomLeft], QPointF(0.02, 0.97)));
  QVERIFY(shrunk.isValid());
  // The middle of the window still shows the middle of the image.
  QVERIFY(near(shrunk.windowToImage().map(QPointF(0.5, 0.5)), QPointF(0.5, 0.5)));
  // Out again, back to the window; further out, the corners stay in it.
  QVERIFY(shrunk.inset(-0.02, -0.03).isIdentity());
  QVERIFY(OutputKeystone().inset(-0.1, -0.1).isIdentity());
  // A keystone already set moves in too, and stays valid.
  const OutputKeystone tiltedIn = tilted().inset(0.01, 0.01);
  QVERIFY(near(tiltedIn.corners[OutputKeystone::TopLeft], QPointF(0.11, 0.06)));
  QVERIFY(tiltedIn.isValid());
  // So far in that the image would turn over: refused.
  QVERIFY(OutputKeystone().inset(0.6, 0.6).isIdentity());
  QVERIFY(tilted().inset(0.5, 0.0).corners == tilted().corners);
}

void TestOutputKeystone::projectReadsWhatItWrites()
{
  MappingManager manager;
  QSignalSpy changed(&manager, &MappingManager::outputKeystoneChanged);
  QVERIFY(manager.settings()->find(QStringLiteral("output_keystone/top_left_x")));
  manager.setOutputKeystone(tilted());
  QVERIFY(changed.count() > 0);

  QBuffer out;
  out.open(QIODevice::WriteOnly);
  ProjectWriter writer(manager);
  writer.writeFile(&out);
  const QJsonObject written = QJsonDocument::fromJson(out.data()).object()
                              .value(QLatin1String(OutputKeystone::GROUP)).toObject();
  // Only the coordinates that moved: the top right corner keeps its y.
  QVERIFY(!written.contains(QStringLiteral("top_right_y")));
  QCOMPARE(written.value(QStringLiteral("top_left_x")).toDouble(), 0.1);

  MappingManager other;
  QBuffer in;
  in.setData(out.data());
  in.open(QIODevice::ReadOnly);
  ProjectReader reader(other);
  QVERIFY(reader.readFile(&in));
  for (int i = 0; i < OutputKeystone::CornerCount; i++)
    QVERIFY(near(other.outputKeystone().corners[i], tilted().corners[i]));

  // A new project fills the window again.
  other.resetSettings();
  QVERIFY(other.outputKeystone().isIdentity());
}
