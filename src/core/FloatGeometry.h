/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_FLOAT_GEOMETRY_H
#define POWERSNIP_FLOAT_GEOMETRY_H


#include <algorithm>
#include <cmath>


namespace psnip {


struct Point {
	float x;
	float y;

	Point() : x(0), y(0) {}
	Point(float px, float py) : x(px), y(py) {}

	Point operator+(const Point& o) const { return Point(x + o.x, y + o.y); }
	Point operator-(const Point& o) const { return Point(x - o.x, y - o.y); }
	bool operator==(const Point& o) const { return x == o.x && y == o.y; }
	bool operator!=(const Point& o) const { return !(*this == o); }
};


struct Rect {
	float left;
	float top;
	float right;
	float bottom;

	Rect() : left(0), top(0), right(-1), bottom(-1) {}
	Rect(float l, float t, float r, float b)
		: left(l), top(t), right(r), bottom(b) {}
	static Rect FromPoints(const Point& a, const Point& b)
	{
		return Rect(std::min(a.x, b.x), std::min(a.y, b.y),
			std::max(a.x, b.x), std::max(a.y, b.y));
	}

	float Width() const { return right - left; }
	float Height() const { return bottom - top; }
	bool IsValid() const { return right >= left && bottom >= top; }
	bool Contains(const Point& p) const
	{
		return p.x >= left && p.x <= right && p.y >= top && p.y <= bottom;
	}
	bool Intersects(const Rect& r) const
	{
		return IsValid() && r.IsValid() && left <= r.right && r.left <= right
			&& top <= r.bottom && r.top <= bottom;
	}
	Rect InsetBy(float dx, float dy) const
	{
		return Rect(left + dx, top + dy, right - dx, bottom - dy);
	}
	Rect OffsetBy(float dx, float dy) const
	{
		return Rect(left + dx, top + dy, right + dx, bottom + dy);
	}
	Rect Union(const Rect& r) const
	{
		if (!IsValid())
			return r;
		if (!r.IsValid())
			return *this;
		return Rect(std::min(left, r.left), std::min(top, r.top),
			std::max(right, r.right), std::max(bottom, r.bottom));
	}
	Point Center() const
	{
		return Point((left + right) / 2, (top + bottom) / 2);
	}
};


inline float
Distance(const Point& a, const Point& b)
{
	return std::hypot(a.x - b.x, a.y - b.y);
}


//! Distance from \a p to the segment \a a - \a b.
inline float
DistanceToSegment(const Point& p, const Point& a, const Point& b)
{
	float dx = b.x - a.x;
	float dy = b.y - a.y;
	float lengthSquared = dx * dx + dy * dy;
	if (lengthSquared == 0)
		return Distance(p, a);
	float t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / lengthSquared;
	t = std::max(0.0f, std::min(1.0f, t));
	return Distance(p, Point(a.x + t * dx, a.y + t * dy));
}


}	// namespace psnip


#endif	// POWERSNIP_FLOAT_GEOMETRY_H
