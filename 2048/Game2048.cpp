#include "Game2048.h"

#include <vector>
#include <sstream>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <random>
#include <algorithm>
#include <cmath>

#include <stdexcept>
#include <cstring>

Game2048 g_Game;

Game2048::Game2048() : state{}, hwnd(nullptr) {}

void Game2048::Initialize(HWND window) {
	hwnd = window;
	NewGame();
}

void Game2048::ResetState() {
	state = {};
}

void Game2048::NewGame() {
	ResetState();
	AddRandomTile();
	AddRandomTile();
	InvalidateRect(hwnd, nullptr, FALSE);
}

bool Game2048::IsValidTileValue(int value) const {
	return value == 0 || (value >= 2 && (value & (value - 1)) == 0);
}

bool Game2048::ValidateGameState() const {
	return ValidateGameState(state);
}

uint32_t Game2048::CalculateChecksum() const {
	return CalculateChecksum(state);
}

void Game2048::AddRandomTile() {
	std::vector<std::pair<int, int>> emptyCells;

	for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = 0; j < BOARD_SIZE; j++) {
			if (state.board[i][j] == 0) {
				emptyCells.push_back(std::make_pair(i, j));
			}
		}
	}

	if (emptyCells.empty()) {
		throw std::runtime_error("No empty cells available for new tile");
	}

	static std::mt19937 gen(std::random_device{}());
	std::uniform_int_distribution<> dis(0, static_cast<int>(emptyCells.size()) - 1);
	int index = dis(gen);
	int row = emptyCells[index].first;
	int col = emptyCells[index].second;

	std::uniform_real_distribution<> prob(0.0, 1.0);
	state.board[row][col] = (prob(gen) < 0.9) ? 2 : 4;

	if (!ValidateGameState()) {
		throw std::runtime_error("Game state invalid after adding random tile");
	}
}

bool Game2048::MoveLeft() {
	bool moved = false;

	for (int i = 0; i < BOARD_SIZE; i++) {
		int writePos = 0;
		for (int j = 0; j < BOARD_SIZE; j++) {
			if (state.board[i][j] != 0) {
				if (j != writePos) moved = true;
				state.board[i][writePos++] = state.board[i][j];
			}
		}
		while (writePos < BOARD_SIZE) {
			state.board[i][writePos++] = 0;
		}

		for (int j = 0; j < BOARD_SIZE - 1; j++) {
			if (state.board[i][j] > 0 && state.board[i][j] <= INT_MAX / 2 && state.board[i][j] == state.board[i][j + 1]) {
				state.board[i][j] *= 2;
				state.score += (std::min)(INT_MAX - state.score, state.board[i][j]);
				state.board[i][j + 1] = 0;

				if (state.board[i][j] == 2048 && !state.won) {
					state.won = true;
				}

				moved = true;

				for (int k = j + 1; k < BOARD_SIZE - 1; k++) {
					state.board[i][k] = state.board[i][k + 1];
				}
				state.board[i][BOARD_SIZE - 1] = 0;
			}
		}
	}

	return moved;
}

bool Game2048::MoveRight() {
	ReverseRows();
	bool moved = MoveLeft();
	ReverseRows();
	return moved;
}

bool Game2048::MoveUp() {
	Transpose();
	bool moved = MoveLeft();
	Transpose();
	return moved;
}

bool Game2048::MoveDown() {
	Transpose();
	ReverseRows();
	bool moved = MoveLeft();
	ReverseRows();
	Transpose();
	return moved;
}

void Game2048::ReverseRows() {
	for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = 0; j < BOARD_SIZE / 2; j++) {
			std::swap(state.board[i][j], state.board[i][BOARD_SIZE - 1 - j]);
		}
	}
}

void Game2048::Transpose() {
	for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = i + 1; j < BOARD_SIZE; j++) {
			std::swap(state.board[i][j], state.board[j][i]);
		}
	}
}

bool Game2048::CanMove() {
	for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = 0; j < BOARD_SIZE; j++) {
			if (state.board[i][j] == 0) {
				return true;
			}
		}
	}

	for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = 0; j < BOARD_SIZE; j++) {
			if (state.board[i][j] > INT_MAX / 2) continue;
			if ((j < BOARD_SIZE - 1 && state.board[i][j] == state.board[i][j + 1]) ||
				(i < BOARD_SIZE - 1 && state.board[i][j] == state.board[i + 1][j])) {
				return true;
			}
		}
	}

	return false;
}

void Game2048::CheckGameOver() {
	state.gameOver = !CanMove();
}

void Game2048::Draw(HDC dc) {
	Panel(dc, {0,0,WINDOW_WIDTH,WINDOW_HEIGHT}, PAPER, 0);
	Label(dc, {22,8,235,76}, L"2048", 52, INK, DT_LEFT, FW_BOLD, L"Segoe UI");
	Panel(dc, {264,18,432,70}, TEAL);
	Label(dc, {276,18,313,70}, L"得分", 14, RGB(196,241,224));
	Label(dc, {313,18,418,70}, std::to_wstring(state.score), state.score > 999999 ? 16 : 24,
		RGB(255,255,255), DT_RIGHT, FW_BOLD, L"Segoe UI");
	const wchar_t* status = state.gameOver ? (state.won ? L"挑战成功，本局结束" : L"没有可用的移动，本局结束")
		: state.won ? L"已合成 2048！可以继续挑战更高分" : L"用方向键或 WASD 移动，合并相同数字";
	Label(dc, {25,74,432,103}, status, 15, state.gameOver ? RGB(164,58,32) : TEAL, DT_LEFT);
	Panel(dc, {24,114,432,522}, RGB(179,201,190), 18);
	for (int row = 0; row < BOARD_SIZE; ++row) {
		for (int col = 0; col < BOARD_SIZE; ++col) {
			int x = 32 + col * 100, y = 122 + row * 100;
			RECT box{x,y,x+92,y+92};
			int value = state.board[row][col], index = 0;
			for (int n = value; n > 1 && index < 11; n >>= 1) ++index;
			Panel(dc, box, TILE_COLORS[index], 11);
			if (value) {
				auto digits = std::to_wstring(value);
				int size = (std::min)(40, 136 / static_cast<int>(digits.size()));
				Label(dc, box, digits, size, value <= 8 ? INK : RGB(255,255,255), DT_CENTER, FW_BOLD, L"Segoe UI");
			}
		}
	}
}

std::wstring Game2048::GetDefaultSaveFileName() {
	try {
		time_t now = time(nullptr);
		tm tm;
		if (localtime_s(&tm, &now) != 0) {
			return L"2048-backup.bin";
		}

		std::wstringstream ss;
		ss << L"2048-"
			<< std::setw(4) << (tm.tm_year + 1900)
			<< std::setw(2) << std::setfill(L'0') << (tm.tm_mon + 1)
			<< std::setw(2) << std::setfill(L'0') << tm.tm_mday
			<< std::setw(2) << std::setfill(L'0') << tm.tm_hour
			<< std::setw(2) << std::setfill(L'0') << tm.tm_min
			<< std::setw(2) << std::setfill(L'0') << tm.tm_sec
			<< L".bin";

		return ss.str();
	}
	catch (const std::exception&) {
		return L"2048-backup.bin";
	}
}

// Write beside the destination so a failed save never truncates the old file.
static bool ReplaceContents(const wchar_t* path, const void* data, DWORD bytes) {
	std::wstring dir(path);
	dir.resize(dir.find_last_of(L"\\/") + 1);
	wchar_t temp[MAX_PATH];
	if (!GetTempFileNameW(dir.c_str(), L"tmp", 0, temp)) return false;
	HANDLE file = CreateFileW(temp, GENERIC_WRITE, 0, nullptr, TRUNCATE_EXISTING,
		FILE_ATTRIBUTE_NORMAL, nullptr);
	bool ok = false;
	if (file != INVALID_HANDLE_VALUE) {
		DWORD written = 0;
		ok = WriteFile(file, data, bytes, &written, nullptr) && written == bytes && FlushFileBuffers(file);
		if (!CloseHandle(file)) ok = false;
	}
	if (ok && MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
	DeleteFileW(temp);
	return false;
}

#pragma pack(push, 1)
struct SaveV1 {
	char header[9];
	uint32_t version;
	GameState game;
};
#pragma pack(pop)
static_assert(sizeof(SaveV1) == 87 && offsetof(GameState, checksum) == 70);

static bool ChooseFile(HWND window, wchar_t (&path)[MAX_PATH], bool save) {
	OPENFILENAMEW dialog{};
	dialog.lStructSize = sizeof(dialog);
	dialog.hwndOwner = window;
	dialog.lpstrFile = path;
	dialog.nMaxFile = MAX_PATH;
	dialog.lpstrTitle = save ? L"保存游戏进度" : L"读取游戏进度";
	dialog.lpstrFilter = L"2048 存档 (*.bin)\0*.bin\0所有文件 (*.*)\0*.*\0";
	dialog.lpstrDefExt = L"bin";
	dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
	return save ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog);
}

bool Game2048::SaveGameWithDialog() {
	wchar_t filename[MAX_PATH]{};
	wcscpy_s(filename, GetDefaultSaveFileName().c_str());
	if (!ChooseFile(hwnd, filename, true)) return false;
	SaveV1 record{};
	memcpy(record.header, SAVE_FILE_HEADER, sizeof(record.header));
	record.version = SAVE_FILE_VERSION;
	record.game = state;
	record.game.checksum = CalculateChecksum();
	if (ValidateGameState() && ReplaceContents(filename, &record, sizeof(record))) return true;
	MessageBoxW(hwnd, L"保存失败，请检查文件权限和剩余空间。", L"保存进度", MB_ICONERROR);
	return false;
}

bool Game2048::LoadGameWithDialog() {
	wchar_t filename[MAX_PATH]{};
	if (!ChooseFile(hwnd, filename, false)) return false;
	std::ifstream file(filename, std::ios::binary);
	SaveV1 record{};
	if (!file.read(reinterpret_cast<char*>(&record), sizeof(record)) || file.peek() != EOF ||
		memcmp(record.header, SAVE_FILE_HEADER, sizeof(record.header)) ||
		record.version != SAVE_FILE_VERSION || record.game.checksum != CalculateChecksum(record.game) ||
		!ValidateGameState(record.game)) {
		MessageBoxW(hwnd, L"无法读取存档，文件可能已损坏或版本不兼容。当前进度已保留。", L"读取进度", MB_ICONERROR);
		return false;
	}
	state = record.game;
	CheckGameOver();
	InvalidateRect(hwnd, nullptr, FALSE);
	return true;
}

uint32_t Game2048::CalculateChecksum(const GameState& gameState) const {
	uint32_t checksum = 0;
	const uint8_t* data = reinterpret_cast<const uint8_t*>(&gameState);
	size_t dataSize = sizeof(gameState) - sizeof(gameState.checksum);

	for (size_t i = 0; i < dataSize; ++i) {
		checksum = (checksum << 5) + checksum + data[i];
	}

	return checksum;
}

bool Game2048::ValidateGameState(const GameState& gameState) const {
	if (gameState.score < 0 || gameState.won > 1 || gameState.gameOver > 1) {
		return false;
	}

	for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = 0; j < BOARD_SIZE; j++) {
			if (!IsValidTileValue(gameState.board[i][j])) {
				return false;
			}
		}
	}

	return true;
}

void Game2048::HandleKeyPress(WPARAM wParam, LPARAM lParam) {
	if (state.gameOver) return;

	if (lParam & 0x40000000) {
		return;
	}

	try {
		bool moved = false;

		switch (wParam) {
		case VK_LEFT:
		case 'A':
			moved = MoveLeft();
			break;
		case VK_RIGHT:
		case 'D':
			moved = MoveRight();
			break;
		case VK_UP:
		case 'W':
			moved = MoveUp();
			break;
		case VK_DOWN:
		case 'S':
			moved = MoveDown();
			break;
		default:
			return;
		}

		if (moved) {
			AddRandomTile();
			CheckGameOver();
			InvalidateRect(hwnd, NULL, TRUE);
		}
	}
	catch (const std::exception&) {
		MessageBox(hwnd, L"移动失败，请重新开始。", L"错误", MB_OK | MB_ICONERROR);
	}
}
