#pragma once
#include <windows.h>
#include <cstdint>

constexpr int BOARD_SIZE = 4;
constexpr int WINDOW_WIDTH = 456;
constexpr int WINDOW_HEIGHT = 590;
constexpr uint32_t SAVE_FILE_VERSION = 1;
constexpr char SAVE_FILE_HEADER[] = "2048SAVE";

constexpr COLORREF PAPER = RGB(248,247,241);
constexpr COLORREF INK = RGB(27,55,54);
constexpr COLORREF TEAL = RGB(16,104,94);
constexpr COLORREF TILE_COLORS[] = {
	RGB(205,220,211), RGB(255,253,245), RGB(255,226,161), RGB(255,176,108),
	RGB(195,75,47), RGB(168,50,66), RGB(128,47,79), RGB(55,122,118),
	RGB(21,100,96), RGB(18,78,80), RGB(24,62,71), RGB(37,41,61)
};
