/*
 * TestSetupTestCard.h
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

#ifndef TEST_SETUP_TEST_CARD_H_
#define TEST_SETUP_TEST_CARD_H_

#include <QtTest/QtTest>

class TestSetupTestCard: public QObject
{
  Q_OBJECT

private slots:
  void edgesAreLit_data();
  void edgesAreLit();
  void greysStepFromBlackToWhite();
  void emptySizeDrawsNothing();
};

#endif /* TEST_SETUP_TEST_CARD_H_ */
