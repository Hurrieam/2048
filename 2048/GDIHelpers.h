// GDIHelpers.h - RAII wrappers for GDI objects
#pragma once

#include <windows.h>
#include <stdexcept>

class GDIBrush {
private:
	HBRUSH hBrush;
public:
	explicit GDIBrush(COLORREF color) : hBrush(CreateSolidBrush(color)) {
		if (!hBrush) {
			throw std::runtime_error("Failed to create GDI brush");
		}
	}

	~GDIBrush() {
		if (hBrush) {
			DeleteObject(hBrush);
		}
	}

	GDIBrush(GDIBrush&& other) noexcept : hBrush(other.hBrush) {
		other.hBrush = nullptr;
	}

	GDIBrush& operator=(GDIBrush&& other) noexcept {
		if (this != &other) {
			if (hBrush) DeleteObject(hBrush);
			hBrush = other.hBrush;
			other.hBrush = nullptr;
		}
		return *this;
	}

	GDIBrush(const GDIBrush&) = delete;
	GDIBrush& operator=(const GDIBrush&) = delete;

	operator HBRUSH() const { return hBrush; }
	HBRUSH Get() const { return hBrush; }
};

class GDIPen {
private:
	HPEN hPen;
public:
	explicit GDIPen(int style, int width, COLORREF color) : hPen(CreatePen(style, width, color)) {
		if (!hPen) {
			throw std::runtime_error("Failed to create GDI pen");
		}
	}

	~GDIPen() {
		if (hPen) {
			DeleteObject(hPen);
		}
	}

	GDIPen(GDIPen&& other) noexcept : hPen(other.hPen) {
		other.hPen = nullptr;
	}

	GDIPen& operator=(GDIPen&& other) noexcept {
		if (this != &other) {
			if (hPen) DeleteObject(hPen);
			hPen = other.hPen;
			other.hPen = nullptr;
		}
		return *this;
	}

	GDIPen(const GDIPen&) = delete;
	GDIPen& operator=(const GDIPen&) = delete;

	operator HPEN() const { return hPen; }
	HPEN Get() const { return hPen; }
};

class GDIFont {
private:
	HFONT hFont;
public:
	explicit GDIFont(int height, int width = 0, DWORD charset = DEFAULT_CHARSET,
		DWORD pitchAndFamily = DEFAULT_PITCH, LPCWSTR face = L"Arial")
		: hFont(CreateFont(height, width, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
			charset, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
			DEFAULT_QUALITY, pitchAndFamily, face)) {
		if (!hFont) {
			throw std::runtime_error("Failed to create GDI font");
		}
	}

	~GDIFont() {
		if (hFont) {
			DeleteObject(hFont);
		}
	}

	GDIFont(GDIFont&& other) noexcept : hFont(other.hFont) {
		other.hFont = nullptr;
	}

	GDIFont& operator=(GDIFont&& other) noexcept {
		if (this != &other) {
			if (hFont) DeleteObject(hFont);
			hFont = other.hFont;
			other.hFont = nullptr;
		}
		return *this;
	}

	GDIFont(const GDIFont&) = delete;
	GDIFont& operator=(const GDIFont&) = delete;

	operator HFONT() const { return hFont; }
	HFONT Get() const { return hFont; }
};
