#include <TFT9341Touch.h>

// TFT CS, TFT D/C, touch CS and touch IRQ from the TFT-BAGO exercises.
tft9341touch lcd(5, 4, 15, 35);

enum class Page { Calibration, Dashboard, Targets };

struct Rect {
  int x, y, width, height;

  bool contains(int px, int py) const {
    return px >= x && px < x + width && py >= y && py < y + height;
  }
};

struct Point {
  int x, y;
};

const int screenWidth = 320;
const int screenHeight = 240;
const Point calibrationDots[] = {{12, 12}, {screenWidth - 13, screenHeight - 13}};

const Rect targetButton = {194, 36, 118, 40};
const Rect homeButton = {8, 174, 98, 33};
const Rect gotoButton = {111, 174, 98, 33};
const Rect captureButton = {214, 174, 98, 33};
const Rect backButton = {8, 6, 31, 29};

const char *const targetNames[] = {"Moon", "Mars", "Jupiter", "Vega"};
const uint8_t targetCount = sizeof(targetNames) / sizeof(targetNames[0]);

Page page = Page::Calibration;
uint8_t selectedTarget = 0;
uint8_t calibrationStep = 0;
bool retryCalibration = false;
const char *notice = nullptr;
unsigned long noticeStarted = 0;

Rect targetRow(uint8_t index) {
  return {8, 42 + 41 * index, screenWidth - 16, 36};
}

void printTFT();
void printTFTStatus();
void touchTFT();

void setup() {
  lcd.begin();
  lcd.setRotation(0);  // 2.8-inch TFT-BAGO panel in 320 x 240 landscape.
  lcd.setTouch(0, 4095, 0, 4095);
  printTFT();
}

void loop() {
  touchTFT();
  if (notice && millis() - noticeStarted >= 2500) {
    notice = nullptr;
    printTFTStatus();
  }
  delay(5);
}
