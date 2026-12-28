#include "Game2048.h"

static void CreateControls(HWND window) {
	const wchar_t* names[] = {L"新游戏", L"保存", L"读取", L"关于", L"退出"};
	for (int i = 0; i < 5; ++i) {
		CreateWindowW(L"BUTTON", names[i], WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
			i ? 136 + (i-1)*76 : 24, 538, i ? 68 : 104, 36, window,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(i+1)), GetModuleHandleW(nullptr), nullptr);
	}
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM key, LPARAM param) {
	switch (msg) {
	case WM_CREATE:
		g_Game.Initialize(hwnd);
		CreateControls(hwnd);
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
		PaintWindow(hwnd, [](HDC dc, RECT) { g_Game.Draw(dc); });
		return 0;
	case WM_DRAWITEM: {
		auto& item = *reinterpret_cast<DRAWITEMSTRUCT*>(param);
		bool primary = item.CtlID == 1;
		Panel(item.hDC, item.rcItem, PAPER, 0);
		Panel(item.hDC, item.rcItem, (item.itemState & ODS_SELECTED) ? RGB(86,147,134)
			: primary ? TEAL : RGB(223,233,225), 9);
		wchar_t title[32]{};
		GetWindowTextW(item.hwndItem, title, 32);
		Label(item.hDC, item.rcItem, title, 15, primary ? RGB(255,255,255) : INK);
		if (item.itemState & ODS_FOCUS) DrawFocusRect(item.hDC, &item.rcItem);
		return TRUE;
	}
	case WM_COMMAND:
		switch (LOWORD(key)) {
		case 1: g_Game.NewGame(); break;
		case 2:
			if (g_Game.SaveGameWithDialog())
				MessageBoxW(hwnd, L"游戏进度已保存。", L"2048", MB_ICONINFORMATION);
			break;
		case 3: g_Game.LoadGameWithDialog(); break;
		case 4:
			MessageBoxW(hwnd, L"作者：快速的飓风\n用方向键或 WASD 合并数字，目标是 2048。\n合成后还可以继续游戏。", L"关于 2048", MB_ICONINFORMATION);
			break;
		case 5: DestroyWindow(hwnd); return 0;
		}
		SetFocus(hwnd);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(hwnd, msg, key, param);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
	WNDCLASSW wc{};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = instance;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.lpszClassName = L"Game2048Window";
	if (!RegisterClassW(&wc)) return 1;
	const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
	RECT r{0,0,WINDOW_WIDTH,WINDOW_HEIGHT};
	AdjustWindowRect(&r, style, FALSE);
	HWND window = CreateWindowW(wc.lpszClassName, L"2048 · 数字合并", style, CW_USEDEFAULT, CW_USEDEFAULT,
		r.right-r.left, r.bottom-r.top, nullptr, nullptr, instance, nullptr);
	if (!window) return 1;
	ShowWindow(window, show);
	MSG msg{};
	while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
		if (msg.message == WM_KEYDOWN && (msg.wParam == VK_TAB || msg.wParam == VK_RETURN)
			&& IsDialogMessageW(window, &msg)) continue;
		if (msg.message == WM_KEYDOWN && (msg.wParam >= VK_LEFT && msg.wParam <= VK_DOWN ||
			msg.wParam == 'A' || msg.wParam == 'D' || msg.wParam == 'S' || msg.wParam == 'W')) {
			g_Game.HandleKeyPress(msg.wParam, msg.lParam);
			continue;
		}
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	return static_cast<int>(msg.wParam);
}
