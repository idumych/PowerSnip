/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "Element.h"


namespace psnip {


static const float kPi = 3.14159265f;


bool
Element::operator==(const Element& o) const
{
	return id == o.id && type == o.type && start == o.start && end == o.end
		&& tail == o.tail && points == o.points && lineWidth == o.lineWidth
		&& lineColor == o.lineColor && fillColor == o.fillColor
		&& shadow == o.shadow && arrowHeads == o.arrowHeads
		&& text == o.text && fontFamily == o.fontFamily
		&& fontSize == o.fontSize && bold == o.bold && italic == o.italic
		&& alignment == o.alignment && mode == o.mode
		&& pixelSize == o.pixelSize && blurRadius == o.blurRadius
		&& brightness == o.brightness && magnification == o.magnification
		&& number == o.number;
}


Rect
Element::Bounds() const
{
	if (type == kFreehand && !points.empty()) {
		Rect bounds(points[0].x, points[0].y, points[0].x, points[0].y);
		for (const Point& p : points)
			bounds = bounds.Union(Rect(p.x, p.y, p.x, p.y));
		return bounds;
	}
	return Rect::FromPoints(start, end);
}


Rect
Element::DrawBounds() const
{
	Rect bounds = Bounds();
	float margin = lineWidth / 2 + 2;
	if (type == kArrow)
		margin += 10 + lineWidth * 3;
	if (shadow)
		margin += 5;
	if (type == kSpeechBubble)
		bounds = bounds.Union(Rect(tail.x, tail.y, tail.x, tail.y));
	return bounds.InsetBy(-margin, -margin);
}


bool
Element::HitTest(const Point& where, float tolerance) const
{
	float slack = std::max(tolerance, lineWidth / 2 + 1);
	Rect bounds = Bounds();
	switch (type) {
		case kRectangle:
		{
			if ((fillColor >> 24) != 0 && bounds.Contains(where))
				return true;
			Rect inner = bounds.InsetBy(slack, slack);
			return bounds.InsetBy(-slack, -slack).Contains(where)
				&& !(inner.IsValid() && inner.Contains(where));
		}
		case kEllipse:
		case kCounter:
		{
			Point center = bounds.Center();
			float rx = bounds.Width() / 2;
			float ry = bounds.Height() / 2;
			if (rx < 1 || ry < 1)
				return bounds.InsetBy(-slack, -slack).Contains(where);
			float dx = (where.x - center.x) / rx;
			float dy = (where.y - center.y) / ry;
			float d = std::sqrt(dx * dx + dy * dy);
			if ((type == kCounter || (fillColor >> 24) != 0) && d <= 1)
				return true;
			return std::fabs(d - 1) * std::min(rx, ry) <= slack;
		}
		case kLine:
		case kArrow:
			return DistanceToSegment(where, start, end) <= slack;
		case kFreehand:
			if (points.size() == 1)
				return Distance(where, points[0]) <= slack;
			for (size_t i = 1; i < points.size(); i++) {
				if (DistanceToSegment(where, points[i - 1], points[i])
						<= slack)
					return true;
			}
			return false;
		case kSpeechBubble:
		{
			if (bounds.InsetBy(-slack, -slack).Contains(where))
				return true;
			return DistanceToSegment(where, bounds.Center(), tail) <= slack;
		}
		case kText:
		case kHighlight:
		case kObfuscate:
		default:
			return bounds.InsetBy(-tolerance, -tolerance).Contains(where);
	}
}


void
Element::MoveBy(float dx, float dy)
{
	Point delta(dx, dy);
	start = start + delta;
	end = end + delta;
	tail = tail + delta;
	for (Point& p : points)
		p = p + delta;
}


int
Element::HandleCount() const
{
	if (IsLineLike())
		return 2;
	if (type == kSpeechBubble)
		return 9;
	return 8;
}


Point
Element::HandlePosition(int handle) const
{
	if (IsLineLike())
		return handle == kHandleStart ? start : end;
	Rect b = Bounds();
	float cx = (b.left + b.right) / 2;
	float cy = (b.top + b.bottom) / 2;
	switch (handle) {
		case kHandleTopLeft:		return Point(b.left, b.top);
		case kHandleTop:			return Point(cx, b.top);
		case kHandleTopRight:		return Point(b.right, b.top);
		case kHandleRight:			return Point(b.right, cy);
		case kHandleBottomRight:	return Point(b.right, b.bottom);
		case kHandleBottom:			return Point(cx, b.bottom);
		case kHandleBottomLeft:		return Point(b.left, b.bottom);
		case kHandleLeft:			return Point(b.left, cy);
		case kHandleTail:			return tail;
	}
	return Point();
}


int
Element::HandleAt(const Point& where, float tolerance) const
{
	// the tail first: it may sit on top of a box handle
	for (int i = HandleCount() - 1; i >= 0; i--) {
		Point p = HandlePosition(i);
		if (std::fabs(p.x - where.x) <= tolerance
			&& std::fabs(p.y - where.y) <= tolerance)
			return i;
	}
	return kNoHandle;
}


static Point
MapPoint(const Point& p, const Rect& from, const Rect& to)
{
	float x = from.Width() == 0 ? to.left + (p.x - from.left)
		: to.left + (p.x - from.left) * (to.right - to.left) / from.Width();
	float y = from.Height() == 0 ? to.top + (p.y - from.top)
		: to.top + (p.y - from.top) * (to.bottom - to.top) / from.Height();
	return Point(x, y);
}


//! Maps the geometry from \a from into \a to, which may be flipped.
static void
MapGeometry(Element& element, const Rect& from, const Rect& to)
{
	element.start = MapPoint(element.start, from, to);
	element.end = MapPoint(element.end, from, to);
	for (Point& p : element.points)
		p = MapPoint(p, from, to);
	element.Normalize();
}


void
Element::DragHandle(const Element& original, int handle, const Point& to)
{
	if (this != &original)
		*this = original;
	if (IsLineLike()) {
		if (handle == kHandleStart)
			start = to;
		else if (handle == kHandleEnd)
			end = to;
		return;
	}
	if (handle == kHandleTail) {
		tail = to;
		return;
	}
	Rect from = original.Bounds();
	Rect target = from;
	switch (handle) {
		case kHandleTopLeft:		target.left = to.x; target.top = to.y; break;
		case kHandleTop:			target.top = to.y; break;
		case kHandleTopRight:		target.right = to.x; target.top = to.y; break;
		case kHandleRight:			target.right = to.x; break;
		case kHandleBottomRight:	target.right = to.x; target.bottom = to.y;
			break;
		case kHandleBottom:			target.bottom = to.y; break;
		case kHandleBottomLeft:		target.left = to.x; target.bottom = to.y;
			break;
		case kHandleLeft:			target.left = to.x; break;
		default:
			return;
	}
	MapGeometry(*this, from, target);
}


void
Element::SetBounds(const Rect& bounds)
{
	MapGeometry(*this, Bounds(), bounds);
}


void
Element::Transform(const std::function<Point(const Point&)>& map)
{
	start = map(start);
	end = map(end);
	tail = map(tail);
	for (Point& p : points)
		p = map(p);
	Normalize();
}


void
Element::Normalize()
{
	if (IsLineLike() || type == kFreehand)
		return;
	Rect b = Rect::FromPoints(start, end);
	start = Point(b.left, b.top);
	end = Point(b.right, b.bottom);
}


// #pragma mark - shapes


void
ArrowHead(const Point& tip, const Point& from, float lineWidth, Point& left,
	Point& right)
{
	float dx = tip.x - from.x;
	float dy = tip.y - from.y;
	float length = std::sqrt(dx * dx + dy * dy);
	if (length == 0) {
		dx = 1;
		dy = 0;
	} else {
		dx /= length;
		dy /= length;
	}
	float headLength = 8 + lineWidth * 3;
	float halfWidth = headLength * 0.45f;
	Point base(tip.x - dx * headLength, tip.y - dy * headLength);
	left = Point(base.x - dy * halfWidth, base.y + dx * halfWidth);
	right = Point(base.x + dy * halfWidth, base.y - dx * halfWidth);
}


static void
AddArc(std::vector<Point>& outline, const Point& center, float radius,
	float fromDegrees, float toDegrees)
{
	const int kSteps = 4;
	for (int i = 0; i <= kSteps; i++) {
		float angle = (fromDegrees + (toDegrees - fromDegrees) * i / kSteps)
			* kPi / 180;
		outline.push_back(Point(center.x + std::cos(angle) * radius,
			center.y + std::sin(angle) * radius));
	}
}


std::vector<Point>
BubbleOutline(const Rect& box, const Point& tail, float cornerRadius)
{
	float l = box.left, t = box.top, r = box.right, b = box.bottom;
	float radius = std::max(0.0f, std::min(cornerRadius,
		std::min(box.Width(), box.Height()) / 2));

	// which edge the tail leaves from: 0 top, 1 right, 2 bottom, 3 left
	int edge = -1;
	Point center = box.Center();
	if (!box.Contains(tail) && box.Width() > 0 && box.Height() > 0) {
		float dx = (tail.x - center.x) / (box.Width() / 2);
		float dy = (tail.y - center.y) / (box.Height() / 2);
		if (std::fabs(dx) > std::fabs(dy))
			edge = dx > 0 ? 1 : 3;
		else
			edge = dy > 0 ? 2 : 0;
	}
	auto base = [&](float from, float to, float along, float& a, float& c) {
		float length = std::fabs(to - from);
		float half = std::min(length * 0.15f, 12.0f);
		float low = std::min(from, to) + radius + half;
		float high = std::max(from, to) - radius - half;
		float middle = low <= high
			? std::max(low, std::min(high, along)) : (from + to) / 2;
		a = middle - half;
		c = middle + half;
	};

	std::vector<Point> outline;
	float a, c;
	// top edge, left to right
	outline.push_back(Point(l + radius, t));
	if (edge == 0) {
		base(l, r, tail.x, a, c);
		outline.push_back(Point(a, t));
		outline.push_back(tail);
		outline.push_back(Point(c, t));
	}
	AddArc(outline, Point(r - radius, t + radius), radius, -90, 0);
	// right edge, top to bottom
	if (edge == 1) {
		base(t, b, tail.y, a, c);
		outline.push_back(Point(r, a));
		outline.push_back(tail);
		outline.push_back(Point(r, c));
	}
	AddArc(outline, Point(r - radius, b - radius), radius, 0, 90);
	// bottom edge, right to left
	if (edge == 2) {
		base(l, r, tail.x, a, c);
		outline.push_back(Point(c, b));
		outline.push_back(tail);
		outline.push_back(Point(a, b));
	}
	AddArc(outline, Point(l + radius, b - radius), radius, 90, 180);
	// left edge, bottom to top
	if (edge == 3) {
		base(t, b, tail.y, a, c);
		outline.push_back(Point(l, c));
		outline.push_back(tail);
		outline.push_back(Point(l, a));
	}
	AddArc(outline, Point(l + radius, t + radius), radius, 180, 270);
	return outline;
}


//! Byte length of the UTF-8 character starting at \a s[i].
static size_t
CharLength(const std::string& s, size_t i)
{
	size_t length = 1;
	while (i + length < s.size() && (s[i + length] & 0xc0) == 0x80)
		length++;
	return length;
}


std::vector<std::string>
WrapText(const std::string& text, float width,
	const std::function<float(const std::string&)>& measure)
{
	std::vector<std::string> lines;
	size_t paragraphStart = 0;
	while (true) {
		size_t paragraphEnd = text.find('\n', paragraphStart);
		std::string paragraph = text.substr(paragraphStart,
			paragraphEnd == std::string::npos
				? std::string::npos : paragraphEnd - paragraphStart);

		std::string line;
		size_t i = 0;
		while (i < paragraph.size()) {
			size_t wordEnd = paragraph.find(' ', i);
			if (wordEnd == std::string::npos)
				wordEnd = paragraph.size();
			std::string word = paragraph.substr(i, wordEnd - i);
			std::string candidate = line.empty() ? word : line + " " + word;
			if (line.empty() || measure(candidate) <= width) {
				line = candidate;
			} else {
				lines.push_back(line);
				line = word;
			}
			// a word wider than the box is broken between characters
			while (measure(line) > width && line.size() > 1) {
				size_t split = 0;
				size_t next = CharLength(line, 0);
				while (next < line.size()
					&& measure(line.substr(0, next)) <= width) {
					split = next;
					next += CharLength(line, next);
				}
				if (split == 0)
					split = CharLength(line, 0);
				if (split >= line.size())
					break;
				lines.push_back(line.substr(0, split));
				line = line.substr(split);
			}
			i = wordEnd + 1;
		}
		lines.push_back(line);

		if (paragraphEnd == std::string::npos)
			break;
		paragraphStart = paragraphEnd + 1;
	}
	return lines;
}


}	// namespace psnip
