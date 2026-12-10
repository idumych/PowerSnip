/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "Geometry.h"

#include <algorithm>


namespace psnip {


bool
IntRect::Intersects(const IntRect& o) const
{
	return IsValid() && o.IsValid() && left <= o.right && o.left <= right
		&& top <= o.bottom && o.top <= bottom;
}


IntRect
IntRect::Intersect(const IntRect& o) const
{
	return IntRect(std::max(left, o.left), std::max(top, o.top),
		std::min(right, o.right), std::min(bottom, o.bottom));
}


IntRect
RectFromCorners(IntPoint a, IntPoint b)
{
	return IntRect(std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x),
		std::max(a.y, b.y));
}


IntPoint
ClampPoint(IntPoint p, const IntRect& bounds)
{
	if (!bounds.IsValid())
		return p;
	p.x = std::min(std::max(p.x, bounds.left), bounds.right);
	p.y = std::min(std::max(p.y, bounds.top), bounds.bottom);
	return p;
}


IntPoint
NudgePoint(IntPoint p, int32_t dx, int32_t dy, const IntRect& bounds)
{
	p.x += dx;
	p.y += dy;
	return ClampPoint(p, bounds);
}


IntRect
DecoratedFrame(const IntRect& content, int32_t borderSize, int32_t tabHeight)
{
	return IntRect(content.left - borderSize,
		content.top - borderSize - tabHeight, content.right + borderSize,
		content.bottom + borderSize);
}


int32_t
WindowAt(const std::vector<WindowBox>& frontToBack, int32_t x, int32_t y)
{
	for (size_t i = 0; i < frontToBack.size(); i++) {
		if (frontToBack[i].frame.Contains(x, y))
			return (int32_t)i;
	}
	return -1;
}


IntPoint
PlaceLoupe(IntPoint p, int32_t size, int32_t gap, const IntRect& bounds,
	const IntRect& selection)
{
	// Below right first (where the pointer's own arrow isn't), then the
	// other three corners.
	const IntPoint candidates[] = {
		{p.x + gap, p.y + gap},
		{p.x - gap - size, p.y + gap},
		{p.x + gap, p.y - gap - size},
		{p.x - gap - size, p.y - gap - size},
	};
	int32_t firstInside = -1;
	for (int32_t i = 0; i < 4; i++) {
		IntRect box(candidates[i].x, candidates[i].y,
			candidates[i].x + size - 1, candidates[i].y + size - 1);
		if (box.Intersect(bounds) != box)
			continue;
		if (firstInside < 0)
			firstInside = i;
		if (!box.Intersects(selection))
			return candidates[i];
	}
	if (firstInside >= 0)
		return candidates[firstInside];
	// The screen is smaller than the loupe's room: keep it on screen.
	IntPoint q = candidates[0];
	q.x = std::max(bounds.left, std::min(q.x, bounds.right - size + 1));
	q.y = std::max(bounds.top, std::min(q.y, bounds.bottom - size + 1));
	return q;
}


}	// namespace psnip
