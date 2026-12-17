/*
 * TestScreenCapture.cpp
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "TestScreenCapture.h"

#include <QJsonObject>
#include <QScopedPointer>

#include "ProjectLabels.h"
#include "ScreenCaptureImpl.h"
#include "Source.h"
#include "SourceTypes.h"

using namespace mmp;

void TestScreenCapture::captureUrisNameAScreenOrAWindow_data()
{
  QTest::addColumn<QString>("uri");
  QTest::addColumn<bool>("isCapture");

  QTest::newRow("screen") << ScreenCaptureImpl::screenUri("DISPLAY1") << true;
  QTest::newRow("window") << ScreenCaptureImpl::windowUri("Notepad") << true;
  QTest::newRow("empty screen") << "screen:" << false;
  QTest::newRow("empty window") << "window:" << false;
  QTest::newRow("video file") << "/videos/clip.mp4" << false;
  QTest::newRow("empty") << "" << false;
}

void TestScreenCapture::captureUrisNameAScreenOrAWindow()
{
  QFETCH(QString, uri);
  QFETCH(bool, isCapture);
  QCOMPARE(ScreenCaptureImpl::isCaptureUri(uri), isCapture);
}

void TestScreenCapture::windowIsFoundByItsTitle_data()
{
  QTest::addColumn<QString>("wanted");
  QTest::addColumn<QStringList>("titles");
  QTest::addColumn<int>("expected");

  const QStringList titles {
    "Deck.pptx - PowerPoint",
    "PowerPoint Presenter View - [Deck.pptx]",
    "PowerPoint Slide Show - [Deck.pptx]",
    "PowerPoint Slide Show - Deck.pptx - PowerPoint",
  };

  QTest::newRow("exact title first") << "PowerPoint Slide Show - Deck.pptx - PowerPoint" << titles << 3;
  QTest::newRow("any slide show") << ScreenCaptureImpl::POWERPOINT_SLIDE_SHOW << titles << 2;
  QTest::newRow("case ignored") << "powerpoint slide show" << titles << 2;
  QTest::newRow("not open") << "Keynote" << titles << -1;
  QTest::newRow("empty text") << "" << titles << -1;
  QTest::newRow("no window") << "PowerPoint" << QStringList() << -1;
}

void TestScreenCapture::windowIsFoundByItsTitle()
{
  QFETCH(QString, wanted);
  QFETCH(QStringList, titles);
  QFETCH(int, expected);
  QCOMPARE(ScreenCaptureImpl::matchWindowTitle(wanted, titles), expected);
}

void TestScreenCapture::captureIsSavedUnderItsOwnType()
{
  ScreenCapture capture;
  QJsonObject saved;
  capture.write(saved);
  QCOMPARE(saved[ProjectLabels::TYPE].toString(), ProjectTypes::SCREEN_CAPTURE);
}

void TestScreenCapture::savedTypeReloadsAsAScreenCapture()
{
  // Same steps as ProjectReader::parseSource().
  QVERIFY(SourceTypeRegistry::instance().find(ProjectTypes::SCREEN_CAPTURE) != nullptr);
  QScopedPointer<Source> instance(SourceTypeRegistry::instance().create(ProjectTypes::SCREEN_CAPTURE, NULL_UID));
  Video* source = qobject_cast<Video*>(instance.data());
  QVERIFY(source != nullptr);
  QVERIFY(qobject_cast<ScreenCapture*>(source) != nullptr);
  QVERIFY(source->isScreenCapture());
  QVERIFY(source->isLiveCapture());
  QVERIFY(!source->isCamera());
  QCOMPARE(source->getUri(), QString(""));
}

void TestScreenCapture::captureHasNoPlaybackSettings()
{
  ScreenCapture capture;
  QVERIFY(capture.settings()->find(ProjectLabels::URI) != nullptr);
  QVERIFY(capture.settings()->find("rate") == nullptr);
  QVERIFY(capture.settings()->find("volume") == nullptr);

  Video video;
  QVERIFY(video.settings()->find("rate") != nullptr);
  QVERIFY(!video.isLiveCapture());
}

void TestScreenCapture::captureHasNoCuesAndCannotBeSought()
{
  ScreenCapture capture;
  QVERIFY(!capture.seek(1.0));
  QVERIFY(!capture.goToCue(1));
  QCOMPARE(capture.duration(), 0.0);
}
