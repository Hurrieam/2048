// GameConstants.h - constants and color definitions for 2048
#pragma once

#include <windows.h>
#include <cstdint>

// Compile time
#define COMPILE_TIME __DATE__ " " __TIME__

// Game settings
const int BOARD_SIZE = 4;
const int TILE_SIZE = 80;
const int BOARD_MARGIN = 10;
const int WINDOW_WIDTH = 500;
const int WINDOW_HEIGHT = 500;
const uint32_t SAVE_FILE_VERSION = 1;
const char SAVE_FILE_HEADER[9] = "2048SAVE";

// Tile colors
static COLORREF TILE_COLORS[] = {
	RGB(205, 193, 180), // 0
	RGB(238, 228, 218), // 2
	RGB(237, 224, 200), // 4
	RGB(242, 177, 121), // 8
	RGB(245, 149, 99),  // 16
	RGB(246, 124, 95),  // 32
	RGB(246, 94, 59),   // 64
	RGB(237, 207, 114), // 128
	RGB(237, 204, 97),  // 256
	RGB(237, 200, 80),  // 512
	RGB(237, 197, 63),  // 1024
	RGB(237, 194, 46)   // 2048
};

static COLORREF TEXT_COLORS[] = {
	RGB(119, 110, 101),
	RGB(249, 246, 242)
};
