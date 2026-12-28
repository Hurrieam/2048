#pragma once
#include <windows.h>
#include <string>

inline void Panel(HDC dc, RECT r, COLORREF color, int radius = 12) {
	auto brush = SelectObject(dc, GetStockObject(DC_BRUSH));
	auto pen = SelectObject(dc, GetStockObject(NULL_PEN));
	SetDCBrushColor(dc, color);
	RoundRect(dc, r.left, r.top, r.right + 1, r.bottom + 1, radius * 2, radius * 2);
	SelectObject(dc, pen);
	SelectObject(dc, brush);
}

inline void Label(HDC dc, RECT r, const std::wstring& text, int size, COLORREF color,
	UINT align = DT_CENTER, int weight = FW_SEMIBOLD, LPCWSTR face = L"Microsoft YaHei UI") {
	HFONT font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
		0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
	auto old = SelectObject(dc, font);
	SetTextColor(dc, color);
	SetBkMode(dc, TRANSPARENT);
	DrawTextW(dc, text.c_str(), -1, &r, align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	SelectObject(dc, old);
	DeleteObject(font);
}

template<typename Draw>
void PaintWindow(HWND window, Draw draw) {
	RECT r;
	GetClientRect(window, &r);
	PAINTSTRUCT ps;
	HDC dc = BeginPaint(window, &ps);
	HDC buffer = CreateCompatibleDC(dc);
	HBITMAP bitmap = CreateCompatibleBitmap(dc, r.right, r.bottom);
	auto old = SelectObject(buffer, bitmap);
	if (old) {
		draw(buffer, r);
		BitBlt(dc, 0, 0, r.right, r.bottom, buffer, 0, 0, SRCCOPY);
		SelectObject(buffer, old);
	} else draw(dc, r);
	DeleteObject(bitmap);
	DeleteDC(buffer);
	EndPaint(window, &ps);
}
