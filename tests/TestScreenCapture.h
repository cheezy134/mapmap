/*
 * TestScreenCapture.h
 *
 * Unit tests for the ScreenCapture source: how its URI names a screen or a
 * window, how a window is found by its title, and how it is saved and reopened.
 *
 * (c) 2026 MapMap contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#ifndef TEST_SCREEN_CAPTURE_H_
#define TEST_SCREEN_CAPTURE_H_

#include <QtTest/QtTest>

class TestScreenCapture : public QObject
{
  Q_OBJECT

private slots:
  void captureUrisNameAScreenOrAWindow_data();
  void captureUrisNameAScreenOrAWindow();
  void windowIsFoundByItsTitle_data();
  void windowIsFoundByItsTitle();
  void captureIsSavedUnderItsOwnType();
  void savedTypeReloadsAsAScreenCapture();
  void captureHasNoPlaybackSettings();
  void captureHasNoCuesAndCannotBeSought();
};

#endif /* TEST_SCREEN_CAPTURE_H_ */
