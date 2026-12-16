/*
 * TestSetupTestCard.cpp
 *
 * Unit tests for SetupTestCard, the test card to set up a projector.
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "TestSetupTestCard.h"

#include "SetupTestCard.h"

#include <QImage>
#include <QPainter>

using namespace mmp;

namespace {

/// Returns the card drawn over an image of @a size.
QImage cardOf(const QSize& size)
{
  QImage image(size, QImage::Format_RGB32);
  image.fill(Qt::red);
  QPainter painter(&image);
  SetupTestCard::draw(&painter, size);
  painter.end();
  return image;
}

}

void TestSetupTestCard::edgesAreLit_data()
{
  QTest::addColumn<QSize>("size");
  QTest::newRow("1080p") << QSize(1920, 1080);
  QTest::newRow("720p") << QSize(1280, 720);
  QTest::newRow("480p") << QSize(854, 480);
  QTest::newRow("800x480") << QSize(800, 480);
}

void TestSetupTestCard::edgesAreLit()
{
  // The outermost pixels show whether the projector crops the image.
  QFETCH(QSize, size);
  const QImage image = cardOf(size);
  const int right = size.width() - 1;
  const int bottom = size.height() - 1;
  for (int x = 0; x <= right; x++)
  {
    QCOMPARE(QColor(image.pixel(x, 0)), QColor(Qt::white));
    QCOMPARE(QColor(image.pixel(x, bottom)), QColor(Qt::white));
  }
  for (int y = 0; y <= bottom; y++)
  {
    QCOMPARE(QColor(image.pixel(0, y)), QColor(Qt::white));
    QCOMPARE(QColor(image.pixel(right, y)), QColor(Qt::white));
  }
  // The card covers all of the image.
  QVERIFY(image.pixel(1, size.height() / 4) != QColor(Qt::red).rgb());
}

void TestSetupTestCard::greysStepFromBlackToWhite()
{
  const QSize size(1920, 1080);
  const QImage image = cardOf(size);
  // The band of greys: under the middle, three quarters of the width (see SetupTestCard.cpp).
  const int band = int(size.height() / 12.0);
  const int margin = int(size.height() / 10.0);
  const int y = size.height() - margin - 2 * band + band / 2;
  const int left = size.width() / 8;
  const int width = size.width() * 3 / 4;
  int previous = -1;
  for (int i = 0; i < SetupTestCard::GREY_STEPS; i++)
  {
    const int x = left + width * (2 * i + 1) / (2 * SetupTestCard::GREY_STEPS);
    const QColor color(image.pixel(x, y));
    QCOMPARE(color.red(), color.green());
    QCOMPARE(color.green(), color.blue());
    QVERIFY2(color.red() > previous, qPrintable(QString("step %1").arg(i)));
    previous = color.red();
  }
  QCOMPARE(QColor(image.pixel(left + width / (2 * SetupTestCard::GREY_STEPS), y)), QColor(Qt::black));
  QCOMPARE(previous, 255);
}

void TestSetupTestCard::emptySizeDrawsNothing()
{
  QImage image(QSize(4, 4), QImage::Format_RGB32);
  image.fill(Qt::red);
  QPainter painter(&image);
  SetupTestCard::draw(&painter, QSize(0, 0));
  painter.end();
  QCOMPARE(QColor(image.pixel(1, 1)), QColor(Qt::red));
}
