/*
 * TestPictureAdjustment.h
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

#ifndef TEST_PICTURE_ADJUSTMENT_H_
#define TEST_PICTURE_ADJUSTMENT_H_

#include <QtTest/QtTest>

class TestPictureAdjustment : public QObject
{
  Q_OBJECT

private slots:
  void defaultIsIdentity();
  void gainsNeverClipWhite();
  void presetsStartWithIdentityAndStayInBounds();
  void projectHasPictureSettings();
  void projectWritesOnlyWhatDiffers();
  void projectReadsWhatItWrites();
  void projectSkipsUnreadablePicture();
  void resetGivesTheImageBack();
};

#endif /* TEST_PICTURE_ADJUSTMENT_H_ */
