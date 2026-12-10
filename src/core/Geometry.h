/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_GEOMETRY_H
#define POWERSNIP_GEOMETRY_H

// Integer screen geometry for selections, window snapping and the loupe.
// Portable: no BeAPI headers. Rectangles are inclusive on all four sides,
// like BRect on whole pixels, so a 1x1 rectangle has left == right.

#include <cstdint>
#include <vector>


namespace psnip {


struct IntPoint {
	int32_t x = 0;
	int32_t y = 0;
};


struct IntRect {
	int32_t left = 0;
	int32_t top = 0;
	int32_t right = -1;
	int32_t bottom = -1;

	IntRect() = default;
	IntRect(int32_t l, int32_t t, int32_t r, int32_t b)
		: left(l), top(t), right(r), bottom(b) {}

	bool IsValid() const { return left <= right && top <= bottom; }
	int32_t Width() const { return IsValid() ? right - left + 1 : 0; }
	int32_t Height() const { return IsValid() ? bottom - top + 1 : 0; }
	bool Contains(int32_t x, int32_t y) const
		{ return x >= left && x <= right && y >= top && y <= bottom; }
	bool Intersects(const IntRect& other) const;
	IntRect Intersect(const IntRect& other) const;
	IntRect Inset(int32_t dx, int32_t dy) const
		{ return IntRect(left + dx, top + dy, right - dx, bottom - dy); }
	bool operator==(const IntRect& o) const
		{ return left == o.left && top == o.top && right == o.right
			&& bottom == o.bottom; }
	bool operator!=(const IntRect& o) const { return !(*this == o); }
};


// The rectangle spanned by two corner pixels, in any order; both pixels
// belong to it (Greenshot: "the pixel under the mouse belongs to it").
IntRect RectFromCorners(IntPoint a, IntPoint b);

// Keeps a point inside bounds.
IntPoint ClampPoint(IntPoint p, const IntRect& bounds);

// A point moved by (dx, dy), kept inside bounds (arrow-key nudging).
IntPoint NudgePoint(IntPoint p, int32_t dx, int32_t dy, const IntRect& bounds);

// The window frame grown by its decorator: border_size on every side and
// the tab above it (Haiku's client_window_info gives the content frame).
IntRect DecoratedFrame(const IntRect& content, int32_t borderSize,
	int32_t tabHeight);


struct WindowBox {
	int32_t token = -1;	// the app_server's window token
	IntRect frame;		// what a click on it captures
};

// Index of the front-most window containing (x, y), or -1. The list is in
// stacking order, front first (BPrivate::get_window_order's order).
int32_t WindowAt(const std::vector<WindowBox>& frontToBack, int32_t x,
	int32_t y);

// Where to put a size x size loupe for the pointer at p: next to the
// pointer, inside bounds, and off the selection if possible. Returns its
// top-left corner.
IntPoint PlaceLoupe(IntPoint p, int32_t size, int32_t gap,
	const IntRect& bounds, const IntRect& selection);


}	// namespace psnip

#endif	// POWERSNIP_GEOMETRY_H
