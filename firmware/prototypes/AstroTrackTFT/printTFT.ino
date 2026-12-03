constexpr uint16_t rgb565(uint32_t color) {
  return ((color >> 8) & 0xf800) | ((color >> 5) & 0x07e0) | ((color >> 3) & 0x001f);
}

const uint16_t canvas = rgb565(0x10151d);
const uint16_t panel = rgb565(0x19222d);
const uint16_t buttonFill = rgb565(0x2c3845);
const uint16_t edge = rgb565(0x384757);
const uint16_t preview = rgb565(0x070a0f);
const uint16_t ink = rgb565(0xf1f5f8);
const uint16_t muted = rgb565(0xa2afbd);
const uint16_t guide = rgb565(0x5f7485);
const uint16_t accent = rgb565(0x44d493);
const uint16_t amber = rgb565(0xf5bc76);

void label(int x, int y, const char *text, int size, uint16_t foreground, uint16_t background) {
  lcd.print(x, y, String(text), size, foreground, background);
}

void box(const Rect &r, uint16_t fill, uint16_t border) {
  lcd.fillRoundRect(r.x, r.y, r.width, r.height, 5, fill);
  lcd.drawRoundRect(r.x, r.y, r.width, r.height, 5, border);
}

void actionButton(const Rect &r, const char *name, uint16_t color) {
  box(r, buttonFill, color);
  int x = r.x + (r.width - strlen(name) * 12) / 2;
  label(x, r.y + (r.height - 16) / 2, name, 2, ink, buttonFill);
}

void printTFTStatus() {
  if (page != Page::Dashboard) {
    return;
  }
  lcd.fillRect(0, 212, screenWidth, screenHeight - 212, canvas);
  lcd.drawFastHLine(8, 212, screenWidth - 16, edge);
  lcd.fillCircle(12, 222, 2, notice ? amber : guide);
  label(19, 218, notice ? notice : "MOUNT OFFLINE", 1, notice ? amber : muted, canvas);
  label(252, 218, "SD OFFLINE", 1, muted, canvas);
  label(8, 231, "DATE / TIME", 1, muted, canvas);
  label(192, 231, "--/--/---- --:-- UTC", 1, muted, canvas);
}

void drawPreview() {
  box({8, 36, 180, 131}, preview, edge);
  const int x = 98;
  const int y = 94;
  lcd.drawCircle(x, y, 11, guide);
  lcd.drawLine(x - 25, y, x - 12, y, guide);
  lcd.drawLine(x + 12, y, x + 25, y, guide);
  lcd.drawLine(x, y - 23, x, y - 12, guide);
  lcd.drawLine(x, y + 12, x, y + 23, guide);
  label(56, 143, "CAMERA OFFLINE", 1, muted, preview);
}

void drawAngle(int y, const char *name) {
  box({194, y, 118, 39}, panel, edge);
  label(202, y + 5, name, 1, muted, panel);
  label(202, y + 17, "--", 2, ink, panel);
  label(267, y + 22, "CMD --", 1, muted, panel);
}

void drawDashboard() {
  label(8, 11, "ASTROTRACK", 2, ink, canvas);
  lcd.drawCircle(231, 18, 3, muted);
  label(239, 14, "GPS", 1, muted, canvas);
  lcd.drawCircle(274, 18, 3, muted);
  label(282, 14, "WIFI", 1, muted, canvas);
  drawPreview();

  box(targetButton, panel, edge);
  label(202, 42, "SELECTED TARGET", 1, muted, panel);
  label(202, 54, targetNames[selectedTarget], 2, ink, panel);
  lcd.drawLine(293, 57, 298, 62, muted);
  lcd.drawLine(298, 62, 303, 57, muted);

  drawAngle(83, "AZIMUTH");
  drawAngle(128, "ALTITUDE");
  actionButton(homeButton, "HOME", edge);
  actionButton(gotoButton, "GOTO", edge);
  actionButton(captureButton, "CAPTURE", accent);
  printTFTStatus();
}

void drawTargets() {
  box(backButton, panel, edge);
  lcd.drawLine(17, 20, 29, 20, ink);
  lcd.drawLine(17, 20, 22, 15, ink);
  lcd.drawLine(17, 20, 22, 25, ink);
  label(48, 12, "SELECT TARGET", 2, ink, canvas);

  for (uint8_t i = 0; i < targetCount; i++) {
    Rect row = targetRow(i);
    bool selected = i == selectedTarget;
    box(row, panel, selected ? accent : edge);
    label(row.x + 9, row.y + 4, targetNames[i], 2, ink, panel);
    label(row.x + 9, row.y + 23, "Visibility unknown", 1, muted, panel);
    int cy = row.y + row.height / 2;
    if (selected) {
      lcd.drawLine(289, cy, 294, cy + 5, accent);
      lcd.drawLine(294, cy + 5, 302, cy - 5, accent);
    } else {
      lcd.drawLine(292, cy - 5, 297, cy, muted);
      lcd.drawLine(297, cy, 292, cy + 5, muted);
    }
  }

  lcd.drawFastHLine(8, 208, screenWidth - 16, edge);
  label(8, 218, "VISIBILITY NEEDS GPS + UTC", 1, muted, canvas);
  label(192, 231, "--/--/---- --:-- UTC", 1, muted, canvas);
}

void drawCalibration() {
  label(94, 91, "TOUCH SETUP", 2, ink, canvas);
  label(94, 120, retryCalibration ? "Try the two dots again" : "Tap the green dot", 1, muted, canvas);
  label(94, 136, "Lift before the next tap", 1, muted, canvas);
  Point dot = calibrationDots[calibrationStep];
  lcd.drawCircle(dot.x, dot.y, 8, accent);
  lcd.fillCircle(dot.x, dot.y, 3, accent);
}

void printTFT() {
  lcd.fillScreen(canvas);
  if (page == Page::Calibration) {
    drawCalibration();
  } else if (page == Page::Targets) {
    drawTargets();
  } else {
    drawDashboard();
  }
}
