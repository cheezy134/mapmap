/*
 * TestOutputKeystone.h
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

#ifndef TEST_OUTPUT_KEYSTONE_H_
#define TEST_OUTPUT_KEYSTONE_H_

#include <QtTest/QtTest>

class TestOutputKeystone : public QObject
{
  Q_OBJECT

private slots:
  void defaultFillsTheWindow();
  void refusesQuadrilateralsTheImageCannotFill();
  void mapsCornersToTheCornersOfTheImage();
  void keepsStraightLinesStraight();
  void insetMovesEveryCornerIn();
  void projectReadsWhatItWrites();
};

#endif /* TEST_OUTPUT_KEYSTONE_H_ */
