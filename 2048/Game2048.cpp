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

Game2048::Game2048() : hwnd(nullptr), keyboardEnabled(true), keyProcessed(false) {
	ResetState();
}

void Game2048::Initialize(HWND window) {
	hwnd = window;
	try {
		hMainFont = std::make_unique<GDIFont>(24);
		NewGame();
	}
	catch (const std::exception&) {
		throw;
	}
}

void Game2048::ResetState() {
	memset(&state, 0, sizeof(state));
	state.gameOver = false;
	state.won = false;
	state.score = 0;
	state.checksum = 0;
	keyProcessed = false;
}

void Game2048::NewGame() {
	ResetState();
	keyboardEnabled = true;

	try {
		AddRandomTile();
		AddRandomTile();
	}
	catch (const std::exception&) {
		throw;
	}

	InvalidateRect(hwnd, NULL, TRUE);
}

void Game2048::EnableKeyboard() {
	keyboardEnabled = true;
	SetFocus(hwnd);
}

bool Game2048::IsValidTileValue(int value) const {
	if (value == 0) return true;
	if (value < 0) return false;
	return (value & (value - 1)) == 0;
}

bool Game2048::ValidateGameState() const {
	if (state.score < 0) {
		return false;
	}

	for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = 0; j < BOARD_SIZE; j++) {
			if (!IsValidTileValue(state.board[i][j])) {
				return false;
			}
		}
	}

	return true;
}

uint32_t Game2048::CalculateChecksum() const {
	uint32_t checksum = 0;
	const uint8_t* data = reinterpret_cast<const uint8_t*>(&state);
	size_t dataSize = sizeof(state) - sizeof(state.checksum);

	for (size_t i = 0; i < dataSize; ++i) {
		checksum = (checksum << 5) + checksum + data[i];
	}

	return checksum;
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

	std::random_device rd;
	std::mt19937 gen(rd());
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
			if (state.board[i][j] != 0 && state.board[i][j] == state.board[i][j + 1]) {
				state.board[i][j] *= 2;
				state.score += state.board[i][j];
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
			if ((j < BOARD_SIZE - 1 && state.board[i][j] == state.board[i][j + 1]) ||
				(i < BOARD_SIZE - 1 && state.board[i][j] == state.board[i + 1][j])) {
				return true;
			}
		}
	}

	return false;
}

void Game2048::CheckGameOver() {
	if (!CanMove()) {
		state.gameOver = true;
	}
}

void Game2048::Draw(HDC hdc) {
	try {
		RECT clientRect;
		if (!GetClientRect(hwnd, &clientRect)) {
			return;
		}

		GDIBrush bgBrush(RGB(187, 173, 160));
		FillRect(hdc, &clientRect, bgBrush);

		HFONT hOldFont = (HFONT)SelectObject(hdc, *hMainFont);
		SetTextColor(hdc, RGB(255, 255, 255));
		SetBkMode(hdc, TRANSPARENT);

	std::wstring scoreText = L"Score: " + std::to_wstring(state.score);
		RECT scoreRect = { 10, 10, 200, 50 };
		DrawText(hdc, scoreText.c_str(), -1, &scoreRect, DT_LEFT | DT_VCENTER);

		int boardX = (clientRect.right - (BOARD_SIZE * TILE_SIZE + (BOARD_SIZE + 1) * BOARD_MARGIN)) / 2;
		int boardY = 60;

		for (int i = 0; i < BOARD_SIZE; i++) {
			for (int j = 0; j < BOARD_SIZE; j++) {
				int x = boardX + j * (TILE_SIZE + BOARD_MARGIN);
				int y = boardY + i * (TILE_SIZE + BOARD_MARGIN);
				DrawTile(hdc, x, y, state.board[i][j]);
			}
		}

		if (state.gameOver) {
			DrawGameOver(hdc, clientRect);
		}
		else if (state.won) {
			DrawWinMessage(hdc, clientRect);
		}

		SelectObject(hdc, hOldFont);
	}
	catch (const std::exception&) {
			TextOut(hdc, 10, 10, L"Draw error", 10);
	}
}

void Game2048::DrawTile(HDC hdc, int x, int y, int value) {
	try {
		int colorIndex = 0;
		if (value > 0) {
			colorIndex = static_cast<int>(log(value) / log(2));
			if (colorIndex < 0) colorIndex = 0;
			if (colorIndex >= sizeof(TILE_COLORS) / sizeof(COLORREF)) {
				colorIndex = sizeof(TILE_COLORS) / sizeof(COLORREF) - 1;
			}
		}

		GDIBrush tileBrush(TILE_COLORS[colorIndex]);
		RECT tileRect = { x, y, x + TILE_SIZE, y + TILE_SIZE };
		FillRect(hdc, &tileRect, tileBrush);

		GDIPen borderPen(PS_SOLID, 2, RGB(187, 173, 160));
		HPEN hOldPen = (HPEN)SelectObject(hdc, borderPen);
		HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
		Rectangle(hdc, x, y, x + TILE_SIZE, y + TILE_SIZE);
		SelectObject(hdc, hOldBrush);
		SelectObject(hdc, hOldPen);

		if (value > 0) {
			COLORREF textColor = (value <= 4) ? TEXT_COLORS[0] : TEXT_COLORS[1];
			SetTextColor(hdc, textColor);

			std::wstring text = std::to_wstring(value);
			RECT textRect = { x, y, x + TILE_SIZE, y + TILE_SIZE };

			int fontSize = 32;
			if (value >= 1000) fontSize = 24;
			else if (value >= 100) fontSize = 28;

			GDIFont tileFont(fontSize);
			HFONT hOldFont = (HFONT)SelectObject(hdc, tileFont);
			DrawText(hdc, text.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			SelectObject(hdc, hOldFont);
		}
	}
	catch (const std::exception&) {
	}
}

void Game2048::DrawGameOver(HDC hdc, RECT& clientRect) {
	try {
		GDIFont bigFont(36);
		HFONT hOldFont = (HFONT)SelectObject(hdc, bigFont);

		SetTextColor(hdc, RGB(255, 255, 255));
		SetBkMode(hdc, TRANSPARENT);

		std::wstring message = L"Game Over!";
		RECT messageRect = clientRect;
		messageRect.top = clientRect.bottom - 100;
		DrawText(hdc, message.c_str(), -1, &messageRect, DT_CENTER | DT_VCENTER);

		SelectObject(hdc, hOldFont);
	}
	catch (const std::exception&) {
	}
}

void Game2048::DrawWinMessage(HDC hdc, RECT& clientRect) {
	try {
		GDIFont bigFont(36);
		HFONT hOldFont = (HFONT)SelectObject(hdc, bigFont);

		SetTextColor(hdc, RGB(255, 215, 0));
		SetBkMode(hdc, TRANSPARENT);

		std::wstring message = L"You Win!";
		RECT messageRect = clientRect;
		messageRect.top = clientRect.bottom - 100;
		DrawText(hdc, message.c_str(), -1, &messageRect, DT_CENTER | DT_VCENTER);

		SelectObject(hdc, hOldFont);
	}
	catch (const std::exception&) {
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

bool Game2048::SaveGameWithDialog() {
	try {
		if (!ValidateGameState()) {
			MessageBox(hwnd, L"Invalid game state, cannot save", L"Error", MB_OK | MB_ICONERROR);
			return false;
		}

		wchar_t filename[MAX_PATH];
		wcscpy_s(filename, GetDefaultSaveFileName().c_str());

		OPENFILENAME ofn = {};
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = hwnd;
		ofn.lpstrFile = filename;
		ofn.nMaxFile = MAX_PATH;
		ofn.lpstrFilter = L"2048 save files (*.bin)\0*.bin\0All files (*.*)\0*.*\0";
		ofn.lpstrDefExt = L"bin";
		ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

		if (GetSaveFileName(&ofn)) {
			std::ofstream file(filename, std::ios::binary);
				if (!file.is_open()) {
					MessageBox(hwnd, L"Unable to open file", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			file.write(SAVE_FILE_HEADER, sizeof(SAVE_FILE_HEADER));
			file.write(reinterpret_cast<const char*>(&SAVE_FILE_VERSION), sizeof(SAVE_FILE_VERSION));

			state.checksum = CalculateChecksum();
			file.write(reinterpret_cast<const char*>(&state), sizeof(state));

			if (file.fail()) {
				file.close();
				_wremove(filename);
					MessageBox(hwnd, L"Failed to write file", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			file.close();
			return true;
		}
		return false;
	}
	catch (const std::exception&) {
			MessageBox(hwnd, L"An error occurred while saving the game", L"Error", MB_OK | MB_ICONERROR);
		return false;
	}
}

bool Game2048::LoadGameWithDialog() {
	try {
		wchar_t filename[MAX_PATH] = L"";

		OPENFILENAME ofn = {};
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = hwnd;
		ofn.lpstrFile = filename;
		ofn.nMaxFile = MAX_PATH;
		ofn.lpstrFilter = L"2048 save files (*.bin)\0*.bin\0All files (*.*)\0*.*\0";
		ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

		if (GetOpenFileName(&ofn)) {
			std::ifstream file(filename, std::ios::binary | std::ios::ate);
				if (!file.is_open()) {
					MessageBox(hwnd, L"Unable to open file", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			std::streamsize fileSize = file.tellg();
			size_t expectedSize = sizeof(SAVE_FILE_HEADER) + sizeof(SAVE_FILE_VERSION) + sizeof(GameState);

				if (fileSize != static_cast<std::streamsize>(expectedSize)) {
					MessageBox(hwnd, L"File size does not match", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			file.seekg(0, std::ios::beg);

			char header[sizeof(SAVE_FILE_HEADER)];
			file.read(header, sizeof(header));
				if (memcmp(header, SAVE_FILE_HEADER, sizeof(SAVE_FILE_HEADER)) != 0) {
					MessageBox(hwnd, L"Invalid file format", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			uint32_t fileVersion;
			file.read(reinterpret_cast<char*>(&fileVersion), sizeof(fileVersion));
				if (fileVersion != SAVE_FILE_VERSION) {
					MessageBox(hwnd, L"Unsupported save file version", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			GameState loadedState;
			file.read(reinterpret_cast<char*>(&loadedState), sizeof(loadedState));

				if (file.fail()) {
					MessageBox(hwnd, L"Failed to read file", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			file.close();

			uint32_t calculatedChecksum = loadedState.checksum;
			loadedState.checksum = 0;
			uint32_t expectedChecksum = CalculateChecksum(loadedState);

				if (calculatedChecksum != expectedChecksum) {
					MessageBox(hwnd, L"File checksum mismatch", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

				if (!ValidateGameState(loadedState)) {
					MessageBox(hwnd, L"Loaded game state is invalid", L"Error", MB_OK | MB_ICONERROR);
				return false;
			}

			state = loadedState;
			keyboardEnabled = true;
			keyProcessed = false;
			SetFocus(hwnd);

			InvalidateRect(hwnd, NULL, TRUE);
			return true;
		}
		return false;
	}
	catch (const std::exception&) {
			MessageBox(hwnd, L"An error occurred while loading the game", L"Error", MB_OK | MB_ICONERROR);
		return false;
	}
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
	if (gameState.score < 0) {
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
	if (state.gameOver || !keyboardEnabled) return;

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
		MessageBox(hwnd, L"The move failed. Please start a new game.", L"Error", MB_OK | MB_ICONERROR);
	}
}

void Game2048::Cleanup() {
	hMainFont.reset();
}
