#pragma once

#include <stdint.h>

/* Screen size in landscape, in pixels */
constexpr int16_t SCREEN_WIDTH = 320;
constexpr int16_t SCREEN_HEIGHT = 240;
constexpr int16_t STATUS_BAR_HEIGHT = 18;

/* RGB565 colors */
constexpr uint16_t COLOR_BG = 0x0000;  // black
constexpr uint16_t COLOR_PANEL = 0x18C3;
constexpr uint16_t COLOR_PANEL_SELECTED = 0x4800;
constexpr uint16_t COLOR_BORDER = 0x4208;
constexpr uint16_t COLOR_MUTED = 0xAD55;
constexpr uint16_t COLOR_ACCENT = 0xFA49;
constexpr uint16_t COLOR_SUCCESS = 0x3666;  // green
constexpr uint16_t COLOR_TEXT = 0xFFFF;  // white
