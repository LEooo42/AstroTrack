int leftReading, topReading, rightReading, bottomReading;

void openPage(Page next) {
  page = next;
  notice = nullptr;
  printTFT();
}

void showNotice(const char *message) {
  notice = message;
  noticeStarted = millis();
  printTFTStatus();
}

void calibrateSample(int x, int y) {
  if (calibrationStep == 0) {
    leftReading = x;
    topReading = y;
    calibrationStep = 1;
    retryCalibration = false;
    printTFT();
    return;
  }

  rightReading = x;
  bottomReading = y;
  // Two readings close together cannot establish the screen scale.
  if (abs(rightReading - leftReading) < 40 || abs(bottomReading - topReading) < 40) {
    calibrationStep = 0;
    retryCalibration = true;
    printTFT();
    return;
  }
  openPage(Page::Dashboard);
}

void handleScreenPress(int x, int y) {
  if (page == Page::Targets) {
    if (backButton.contains(x, y)) {
      openPage(Page::Dashboard);
      return;
    }
    for (uint8_t i = 0; i < targetCount; i++) {
      if (targetRow(i).contains(x, y)) {
        selectedTarget = i;
        openPage(Page::Dashboard);
        return;
      }
    }
    return;
  }

  if (targetButton.contains(x, y)) {
    openPage(Page::Targets);
  } else if (homeButton.contains(x, y)) {
    showNotice("HOME: MOUNT OFFLINE");
  } else if (gotoButton.contains(x, y)) {
    showNotice("GOTO: MOUNT OFFLINE");
  } else if (captureButton.contains(x, y)) {
    showNotice("CAMERA OFFLINE");
  }
}

void touchTFT() {
  static bool lastDown = false;
  static bool handled = false;
  static unsigned long changedAt = 0;

  bool down = lcd.touched();
  if (down != lastDown) {
    lastDown = down;
    changedAt = millis();
  }
  if (millis() - changedAt < 25) {
    return;
  }
  if (!down) {
    handled = false;
    return;
  }
  if (handled) {
    return;
  }

  handled = true;
  lcd.readTouch();
  if (lcd.xTouch < 0 || lcd.yTouch < 0) {
    return;
  }
  if (page == Page::Calibration) {
    calibrateSample(lcd.xTouch, lcd.yTouch);
    return;
  }

  long x = map(lcd.xTouch, leftReading, rightReading, calibrationDots[0].x, calibrationDots[1].x);
  long y = map(lcd.yTouch, topReading, bottomReading, calibrationDots[0].y, calibrationDots[1].y);
  handleScreenPress(constrain(x, 0, screenWidth - 1), constrain(y, 0, screenHeight - 1));
}
