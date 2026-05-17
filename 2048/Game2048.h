// Game2048.h - declaration of Game2048 class
#pragma once

#include "GameConstants.h"
#include "GDIHelpers.h"

#include <windows.h>
#include <memory>
#include <cstdint>
#include <string>

#pragma pack(push, 1)
struct GameState {
	int board[BOARD_SIZE][BOARD_SIZE];
	int score;
	bool gameOver;
	bool won;
	uint32_t checksum;
};
#pragma pack(pop)

class Game2048 {
private:
	GameState state;
	HWND hwnd;
	std::unique_ptr<GDIFont> hMainFont;
	bool keyboardEnabled;
	bool keyProcessed;

	void AddRandomTile();
	bool MoveLeft();
	bool MoveRight();
	bool MoveUp();
	bool MoveDown();
	void ReverseRows();
	void Transpose();
	bool CanMove();
	void CheckGameOver();

	uint32_t CalculateChecksum(const GameState& gameState) const;
	bool ValidateGameState(const GameState& gameState) const;

	void DrawTile(HDC hdc, int x, int y, int value);
	void DrawGameOver(HDC hdc, RECT& clientRect);
	void DrawWinMessage(HDC hdc, RECT& clientRect);

public:
	Game2048();
	void Initialize(HWND window);
	void ResetState();
	void NewGame();
	void EnableKeyboard();
	bool IsValidTileValue(int value) const;
	bool ValidateGameState() const;
	uint32_t CalculateChecksum() const;
	void Draw(HDC hdc);
	std::wstring GetDefaultSaveFileName();
	bool SaveGameWithDialog();
	bool LoadGameWithDialog();
	void HandleKeyPress(WPARAM wParam, LPARAM lParam);
	void Cleanup();
};

extern Game2048 g_Game;
