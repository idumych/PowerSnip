/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "Geometry.h"
#include "Test.h"

using namespace psnip;

static std::ostream&
operator<<(std::ostream& out, const IntRect& r)
{
	return out << "(" << r.left << "," << r.top << "," << r.right << ","
		<< r.bottom << ")";
}


static std::ostream&
operator<<(std::ostream& out, const IntPoint& p)
{
	return out << "(" << p.x << "," << p.y << ")";
}


static bool operator==(IntPoint a, IntPoint b) { return a.x == b.x && a.y == b.y; }


TEST(rect_from_corners_includes_both_pixels)
{
	IntRect r = RectFromCorners({30, 40}, {10, 20});
	CHECK_EQ(r, IntRect(10, 20, 30, 40));
	CHECK_EQ(r.Width(), 21);
	CHECK_EQ(r.Height(), 21);
	IntRect one = RectFromCorners({5, 5}, {5, 5});
	CHECK_EQ(one.Width(), 1);
	CHECK(one.IsValid());
	CHECK(!IntRect().IsValid());
	CHECK_EQ(IntRect().Width(), 0);
}


TEST(intersect)
{
	IntRect a(0, 0, 99, 99), b(50, 50, 149, 149), c(100, 0, 120, 10);
	CHECK(a.Intersects(b));
	CHECK_EQ(a.Intersect(b), IntRect(50, 50, 99, 99));
	CHECK(!a.Intersects(c));
	CHECK(!a.Intersect(c).IsValid());
}


TEST(nudge_stays_on_screen)
{
	IntRect screen(0, 0, 1279, 799);
	CHECK_EQ(NudgePoint({0, 0}, -1, -1, screen), (IntPoint{0, 0}));
	CHECK_EQ(NudgePoint({1275, 10}, 10, 0, screen), (IntPoint{1279, 10}));
	CHECK_EQ(NudgePoint({100, 100}, 1, -10, screen), (IntPoint{101, 90}));
}


TEST(decorated_frame)
{
	// Haiku's default decorator: 5 px border, the tab above the border
	CHECK_EQ(DecoratedFrame(IntRect(100, 100, 499, 399), 5, 21),
		IntRect(95, 74, 504, 404));
}


TEST(window_at_takes_front_most)
{
	std::vector<WindowBox> windows = {
		{3, IntRect(100, 100, 200, 200)},	// front
		{7, IntRect(0, 0, 500, 500)},
	};
	CHECK_EQ(WindowAt(windows, 150, 150), 0);
	CHECK_EQ(WindowAt(windows, 300, 300), 1);
	CHECK_EQ(WindowAt(windows, 600, 600), -1);
}


TEST(loupe_placement)
{
	IntRect screen(0, 0, 1279, 799);
	IntRect none;
	// default: below right of the pointer
	CHECK_EQ(PlaceLoupe({100, 100}, 120, 20, screen, none),
		(IntPoint{120, 120}));
	// bottom-right corner of the screen: flips to above left
	CHECK_EQ(PlaceLoupe({1270, 790}, 120, 20, screen, none),
		(IntPoint{1130, 650}));
	// selection below right: goes below left
	CHECK_EQ(PlaceLoupe({500, 300}, 120, 20, screen,
		IntRect(500, 300, 900, 700)), (IntPoint{360, 320}));
	// tiny screen: stays inside
	IntPoint p = PlaceLoupe({50, 50}, 120, 20, IntRect(0, 0, 99, 99), none);
	CHECK(p.x >= 0 && p.y >= 0);
}
