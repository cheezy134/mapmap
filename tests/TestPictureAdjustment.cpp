/*
 * TestPictureAdjustment.cpp
 *
 * Unit tests for the picture adjustments of the whole output (src/core/PictureAdjustment) and
 * their place in the project.
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "TestPictureAdjustment.h"

#include "MappingManager.h"
#include "PictureAdjustment.h"
#include "ProjectReader.h"
#include "ProjectWriter.h"

#include <QBuffer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

using namespace mmp;

namespace {

/// A gamma that lightens the half tones, as for a dim projector.
const double LIGHTER_GAMMA = 1.3;
/// A warmth that takes the blue tint of a projector away.
const double WARMER = 0.4;

bool readProject(MappingManager& manager, const QByteArray& data)
{
  QBuffer buffer;
  buffer.setData(data);
  buffer.open(QIODevice::ReadOnly);
  ProjectReader reader(manager);
  return reader.readFile(&buffer);
}

QJsonObject writeProject(MappingManager& manager)
{
  QBuffer buffer;
  buffer.open(QIODevice::WriteOnly);
  ProjectWriter writer(manager);
  writer.writeFile(&buffer);
  return QJsonDocument::fromJson(buffer.data()).object();
}

} // namespace

void TestPictureAdjustment::defaultIsIdentity()
{
  QVERIFY(PictureAdjustment().isIdentity());
  QCOMPARE(PictureAdjustment().channelGains(), QVector3D(1, 1, 1));
  PictureAdjustment adjusted;
  adjusted.gamma = LIGHTER_GAMMA;
  QVERIFY(!adjusted.isIdentity());
}

void TestPictureAdjustment::gainsNeverClipWhite()
{
  const double ENDS[] = { -1.0, -0.5, 0.0, 0.5, 1.0 };
  for (double warmth : ENDS)
    for (double tint : ENDS)
    {
      PictureAdjustment adjustment;
      adjustment.warmth = warmth;
      adjustment.tint = tint;
      const QVector3D gains = adjustment.channelGains();
      const float largest = std::max({ gains.x(), gains.y(), gains.z() });
      QCOMPARE(largest, 1.0f);
      QVERIFY(gains.x() > 0 && gains.y() > 0 && gains.z() > 0);
    }

  // Warmer takes blue away more than red.
  PictureAdjustment warm;
  warm.warmth = WARMER;
  const QVector3D gains = warm.channelGains();
  QCOMPARE(gains.x(), 1.0f);
  QVERIFY(gains.z() < gains.y());
}

void TestPictureAdjustment::presetsStartWithIdentityAndStayInBounds()
{
  const QList<PicturePreset> presets = PicturePreset::builtIn();
  QVERIFY(presets.size() > 1);
  QVERIFY(presets.first().adjustment.isIdentity());
  QSet<QString> names;
  MappingManager manager;
  for (const PicturePreset& preset : presets)
  {
    QVERIFY(!preset.name.isEmpty());
    QVERIFY(!preset.description.isEmpty());
    QVERIFY2(!names.contains(preset.name), qPrintable(preset.name));
    names.insert(preset.name);
    // Every value is within the bounds of its setting: it is set as it is.
    manager.setOutputPicture(preset.adjustment);
    QVERIFY2(manager.outputPicture().isCloseTo(preset.adjustment), qPrintable(preset.name));
  }
}

void TestPictureAdjustment::projectHasPictureSettings()
{
  MappingManager manager;
  QVERIFY(manager.outputPictureSettings());
  // OSC and MCP reach them by path under the project.
  Setting* gamma = manager.settings()->find(QStringLiteral("output_picture/gamma"));
  QVERIFY(gamma);
  QSignalSpy changed(&manager, &MappingManager::outputPictureChanged);
  QVERIFY(gamma->setValue(LIGHTER_GAMMA));
  QCOMPARE(changed.count(), 1);
  QCOMPARE(manager.outputPicture().gamma, LIGHTER_GAMMA);
}

void TestPictureAdjustment::projectWritesOnlyWhatDiffers()
{
  MappingManager manager;
  // A project that adjusts nothing keeps its bytes: no key.
  QVERIFY(!writeProject(manager).contains(QLatin1String(PictureAdjustment::GROUP)));

  PictureAdjustment adjustment;
  adjustment.gamma = LIGHTER_GAMMA;
  manager.setOutputPicture(adjustment);
  const QJsonObject picture = writeProject(manager).value(QLatin1String(PictureAdjustment::GROUP)).toObject();
  QCOMPARE(picture.size(), 1);
  QCOMPARE(picture.value(QLatin1String(PictureAdjustment::GAMMA)).toDouble(), LIGHTER_GAMMA);
}

void TestPictureAdjustment::projectReadsWhatItWrites()
{
  MappingManager manager;
  PictureAdjustment adjustment;
  adjustment.gamma = LIGHTER_GAMMA;
  adjustment.warmth = WARMER;
  manager.setOutputPicture(adjustment);
  const QByteArray data = QJsonDocument(writeProject(manager)).toJson();

  MappingManager other;
  QVERIFY(readProject(other, data));
  QVERIFY(other.outputPicture().isCloseTo(adjustment));
}

void TestPictureAdjustment::projectSkipsUnreadablePicture()
{
  MappingManager manager;
  QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Ignoring unreadable project setting.*output_picture/gamma"));
  QVERIFY(readProject(manager, R"({ "version": "1.0.0-beta.2",
                                    "output_picture": { "gamma": "bright", "warmth": 0.4 },
                                    "sources": [], "layers": [] })"));
  QCOMPARE(manager.outputPicture().gamma, 1.0);
  QCOMPARE(manager.outputPicture().warmth, WARMER);

  MappingManager other;
  QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Ignoring unreadable project settings.*output_picture"));
  QVERIFY(readProject(other, R"({ "version": "1.0.0-beta.2", "output_picture": 3,
                                  "sources": [], "layers": [] })"));
  QVERIFY(other.outputPicture().isIdentity());
}

void TestPictureAdjustment::resetGivesTheImageBack()
{
  MappingManager manager;
  PictureAdjustment adjustment;
  adjustment.contrast = LIGHTER_GAMMA;
  manager.setOutputPicture(adjustment);
  manager.resetSettings();
  QVERIFY(manager.outputPicture().isIdentity());
}
