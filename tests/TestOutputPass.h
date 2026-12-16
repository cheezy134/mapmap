/*
 * TestOutputPass.h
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

#ifndef TEST_OUTPUT_PASS_H_
#define TEST_OUTPUT_PASS_H_

#include <QtTest/QtTest>

class TestOutputPass : public QObject
{
  Q_OBJECT

private slots:
  void countsStepsOfChannels();
  void refusesEmptyImage();
  void copiesColorsWithinOneStep();
  void copiesColorsWithinOneStep_data();
  void keepsLevelsBetweenStepsOnAverage();
  void keepsLevelsBetweenStepsOnAverage_data();
  void adjustsThePicture();
  void adjustsThePicture_data();
  void drawsTheKeystone();
};

#endif /* TEST_OUTPUT_PASS_H_ */
