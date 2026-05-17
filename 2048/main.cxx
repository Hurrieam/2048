#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <string>
#include <sstream>
#include <stdexcept>

#include "GameConstants.h"
#include "GDIHelpers.h"
#include "Game2048.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

HINSTANCE g_hInstance;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void RegisterWindowClass(HINSTANCE hInstance);
HWND CreateMainWindow(HINSTANCE hInstance);
void CreateControls(HWND hwnd);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
	g_hInstance = hInstance;

	INITCOMMONCONTROLSEX icex;
	icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
	icex.dwICC = ICC_STANDARD_CLASSES;
	InitCommonControlsEx(&icex);

	RegisterWindowClass(hInstance);

	HWND hwnd = CreateMainWindow(hInstance);
	if (!hwnd) {
		return 1;
	}

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	g_Game.Cleanup();
	return (int)msg.wParam;
}

void RegisterWindowClass(HINSTANCE hInstance) {
	WNDCLASSEX wc = {};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.lpszClassName = L"Game2048Window";
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);

	if (!RegisterClassEx(&wc)) {
		throw std::runtime_error("Window class registration failed");
	}
}

HWND CreateMainWindow(HINSTANCE hInstance) {
	std::wstring windowTitle = L"2048 ��Ϸ - ����: ���ٵ�쫷� - ����ʱ��: " +
		std::wstring(COMPILE_TIME, COMPILE_TIME + strlen(COMPILE_TIME));

	return CreateWindowEx(
		0,
		L"Game2048Window",
		windowTitle.c_str(),
		WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
		CW_USEDEFAULT, CW_USEDEFAULT,
		WINDOW_WIDTH, WINDOW_HEIGHT,
		NULL, NULL, hInstance, NULL
	);
}

void CreateControls(HWND hwnd) {
	int buttonWidth = 80;
	int buttonHeight = 30;
	int buttonSpacing = 10;
	int startX = 10;
	int startY = WINDOW_HEIGHT - 80;

	CreateWindow(
		L"BUTTON", L"New Game",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
		startX, startY, buttonWidth, buttonHeight,
		hwnd, (HMENU)1, g_hInstance, NULL
	);

	CreateWindow(
		L"BUTTON", L"Save",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
		startX + buttonWidth + buttonSpacing, startY, buttonWidth, buttonHeight,
		hwnd, (HMENU)2, g_hInstance, NULL
	);

	CreateWindow(
		L"BUTTON", L"Load",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
		startX + 2 * (buttonWidth + buttonSpacing), startY, buttonWidth, buttonHeight,
		hwnd, (HMENU)3, g_hInstance, NULL
	);

	CreateWindow(
		L"BUTTON", L"About",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
		startX + 3 * (buttonWidth + buttonSpacing), startY, buttonWidth, buttonHeight,
		hwnd, (HMENU)4, g_hInstance, NULL
	);

	CreateWindow(
		L"BUTTON", L"Exit",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
		startX + 4 * (buttonWidth + buttonSpacing), startY, buttonWidth, buttonHeight,
		hwnd, (HMENU)5, g_hInstance, NULL
	);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	try {
		switch (msg) {
		case WM_CREATE:
			g_Game.Initialize(hwnd);
			CreateControls(hwnd);
			break;

		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);
			g_Game.Draw(hdc);
			EndPaint(hwnd, &ps);
		}
		break;

		case WM_KEYDOWN:
			g_Game.HandleKeyPress(wParam, lParam);
			break;

		case WM_COMMAND:
			switch (LOWORD(wParam)) {
			case 1:
				g_Game.NewGame();
				SetFocus(hwnd);
				break;

			case 2:
				if (g_Game.SaveGameWithDialog()) {
					MessageBox(hwnd, L"Game saved!", L"Success", MB_OK | MB_ICONINFORMATION);
				}
				SetFocus(hwnd);
				break;

			case 3:
				if (g_Game.LoadGameWithDialog()) {
					MessageBox(hwnd, L"Game loaded!", L"Success", MB_OK | MB_ICONINFORMATION);
				}
				SetFocus(hwnd);
				break;

			case 4:
			{
				std::wstring aboutText =
					L"2048 Game\n"
					L"Author: Unknown\n"
					L"Year: 2025\n"
					L"Build time: " +
					std::wstring(COMPILE_TIME, COMPILE_TIME + strlen(COMPILE_TIME)) +
					L"\n\n"
					L"Use WASD or arrow keys to move tiles.\n"
					L"Combine tiles to reach 2048!";

				MessageBox(hwnd, aboutText.c_str(), L"About", MB_OK | MB_ICONINFORMATION);
				SetFocus(hwnd);
			}
			break;

			case 5:
				PostQuitMessage(0);
				break;
			}
			break;

		case WM_SETFOCUS:
			break;

		case WM_DESTROY:
			PostQuitMessage(0);
			break;

		default:
			return DefWindowProc(hwnd, msg, wParam, lParam);
		}
		return 0;
	}
	catch (const std::exception&) {
		MessageBox(hwnd, L"Fatal error occurred, exiting.", L"Error", MB_OK | MB_ICONERROR);
		PostQuitMessage(1);
		return 0;
	}
}
