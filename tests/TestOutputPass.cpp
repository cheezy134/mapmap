/*
 * TestOutputPass.cpp
 *
 * Unit tests for the last step of the image of an output (src/gui/OutputPass).
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "TestOutputPass.h"

#include "OutputPass.h"
#include "OutputKeystone.h"

#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <cmath>

using namespace mmp;

namespace {

/// Side of the images drawn, in pixels.
const int SIZE = 64;

/// Bits of a channel of the image copied into, as in most windows.
const int WINDOW_BITS = 8;

/// Samples per pixel of an output that smooths the edges of its shapes.
const int SMOOTHING_SAMPLES = 4;

/// Steps of a channel of 8 bits.
const double STEPS_8_BITS = 255;

/// Most a pixel moves from its colour: one step of the window, as dithered, and the rounding.
const double MOST_PIXEL_ERROR = 1.5;

/// Most the mean of an image of one colour moves from it, in steps of the window.
const double MOST_MEAN_ERROR = 0.1;

/// An OpenGL context made current on an offscreen surface for the life of the object.
struct OffscreenContext
{
  QOffscreenSurface surface;
  QOpenGLContext context;
  bool ok = false;

  OffscreenContext()
  {
    surface.create();
    ok = context.create() && context.makeCurrent(&surface) && OutputPass::isSupported(&context);
  }
  ~OffscreenContext() { context.doneCurrent(); }
};

/**
 * Clears an output pass of SIZE × SIZE to @a level, from 0 to 1, in its red, green and blue,
 * copies it into an image of 8 bits per channel, and returns the levels of its red channel,
 * in steps of 8 bits.
 */
QVector<double> drawLevel(float level, int samples, const PictureAdjustment& picture = PictureAdjustment(),
                          bool highPrecision = true)
{
  QOpenGLFunctions* gl = QOpenGLContext::currentContext()->functions();
  QOpenGLFramebufferObject window(SIZE, SIZE);
  OutputPass pass;
  pass.setPictureAdjustment(picture);
  pass.setHighPrecision(highPrecision);
  if (!pass.begin(QSize(SIZE, SIZE), samples))
    return QVector<double>();
  gl->glClearColor(level, level, level, 1);
  gl->glClear(GL_COLOR_BUFFER_BIT);
  pass.end(window.handle(), WINDOW_BITS);
  const QImage image = window.toImage(false);
  pass.release();

  QVector<double> levels;
  for (int y = 0; y < image.height(); y++)
    for (int x = 0; x < image.width(); x++)
      levels.append(qRed(image.pixel(x, y)));
  return levels;
}

} // namespace

void TestOutputPass::countsStepsOfChannels()
{
  QCOMPARE(OutputPass::channelSteps(8), 255.0f);
  QCOMPARE(OutputPass::channelSteps(10), 1023.0f);
  // A window that does not say has 8 bits.
  QCOMPARE(OutputPass::channelSteps(0), 255.0f);
  QCOMPARE(OutputPass::channelSteps(-1), 255.0f);
}

void TestOutputPass::refusesEmptyImage()
{
  OffscreenContext context;
  if (!context.ok)
    QSKIP("No OpenGL context that draws into images of floats");
  OutputPass pass;
  QVERIFY(!pass.begin(QSize(), 0));
}

void TestOutputPass::copiesColorsWithinOneStep_data()
{
  QTest::addColumn<int>("samples");
  QTest::newRow("without samples") << 0;
  QTest::newRow("with samples") << SMOOTHING_SAMPLES;
}

void TestOutputPass::copiesColorsWithinOneStep()
{
  QFETCH(int, samples);
  OffscreenContext context;
  if (!context.ok)
    QSKIP("No OpenGL context that draws into images of floats");
  const float level = 0.5f;
  const QVector<double> levels = drawLevel(level, samples);
  QCOMPARE(levels.size(), SIZE * SIZE);
  for (double value : levels)
    QVERIFY2(std::abs(value - level * STEPS_8_BITS) <= MOST_PIXEL_ERROR, qPrintable(QString::number(value)));
}

void TestOutputPass::keepsLevelsBetweenStepsOnAverage_data()
{
  QTest::addColumn<double>("steps");
  // Levels a window of 8 bits cannot show: the dithering mixes the two steps around them.
  QTest::newRow("a quarter of a step") << 10.25;
  QTest::newRow("half a step") << 10.5;
  QTest::newRow("three quarters of a step") << 10.75;
}

void TestOutputPass::keepsLevelsBetweenStepsOnAverage()
{
  QFETCH(double, steps);
  OffscreenContext context;
  if (!context.ok)
    QSKIP("No OpenGL context that draws into images of floats");
  const QVector<double> levels = drawLevel(float(steps / STEPS_8_BITS), 0);
  QCOMPARE(levels.size(), SIZE * SIZE);
  double sum = 0;
  for (double value : levels)
    sum += value;
  const double mean = sum / levels.size();
  QVERIFY2(std::abs(mean - steps) <= MOST_MEAN_ERROR, qPrintable(QString::number(mean)));
}

void TestOutputPass::adjustsThePicture_data()
{
  QTest::addColumn<bool>("highPrecision");
  QTest::newRow("in half floats") << true;
  QTest::newRow("in 8 bits") << false;
}

void TestOutputPass::adjustsThePicture()
{
  QFETCH(bool, highPrecision);
  OffscreenContext context;
  if (!context.ok)
    QSKIP("No OpenGL context that draws into images of floats");
  const float level = 0.5f;
  const double BRIGHTER = 0.1;
  const double LIGHTER_GAMMA = 2.0;

  PictureAdjustment brighter;
  brighter.brightness = BRIGHTER;
  for (double value : drawLevel(level, 0, brighter, highPrecision))
    QVERIFY2(std::abs(value - (level + BRIGHTER) * STEPS_8_BITS) <= MOST_PIXEL_ERROR, qPrintable(QString::number(value)));

  // A gamma of 2 takes the square root: middle grey becomes about 71 %.
  PictureAdjustment lighter;
  lighter.gamma = LIGHTER_GAMMA;
  // An image of 8 bits keeps the level rounded to its steps first.
  const double kept = highPrecision ? double(level) : std::round(level * STEPS_8_BITS) / STEPS_8_BITS;
  const double expected = std::pow(kept, 1.0 / LIGHTER_GAMMA) * STEPS_8_BITS;
  for (double value : drawLevel(level, 0, lighter, highPrecision))
    QVERIFY2(std::abs(value - expected) <= MOST_PIXEL_ERROR, qPrintable(QString::number(value)));

  // No saturation leaves a grey as it is.
  PictureAdjustment grey;
  grey.saturation = 0.0;
  for (double value : drawLevel(level, 0, grey, highPrecision))
    QVERIFY2(std::abs(value - level * STEPS_8_BITS) <= MOST_PIXEL_ERROR, qPrintable(QString::number(value)));
}

void TestOutputPass::drawsTheKeystone()
{
  OffscreenContext context;
  if (!context.ok)
    QSKIP("No OpenGL context that draws into images of floats");
  QOpenGLFunctions* gl = QOpenGLContext::currentContext()->functions();
  QOpenGLFramebufferObject window(SIZE, SIZE);
  OutputPass pass;
  // The image in the right half of the window only.
  OutputKeystone keystone;
  keystone.corners = {{ QPointF(0.5, 0.0), QPointF(1.0, 0.0), QPointF(1.0, 1.0), QPointF(0.5, 1.0) }};
  pass.setKeystone(keystone);
  QVERIFY(pass.begin(QSize(SIZE, SIZE), 0));
  gl->glClearColor(1, 1, 1, 1);
  gl->glClear(GL_COLOR_BUFFER_BIT);
  pass.end(window.handle(), WINDOW_BITS);
  const QImage image = window.toImage(false);
  pass.release();

  const int WHITE_ENOUGH = 250;
  const int BLACK_ENOUGH = 5;
  const int quarter = SIZE / 4;
  // Black left of the image, white in it, away from the edge.
  QVERIFY2(qRed(image.pixel(quarter, SIZE / 2)) <= BLACK_ENOUGH, "left of the image");
  QVERIFY2(qRed(image.pixel(3 * quarter, SIZE / 2)) >= WHITE_ENOUGH, "in the image");
}
