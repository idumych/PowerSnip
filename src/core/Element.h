/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_ELEMENT_H
#define POWERSNIP_ELEMENT_H


#include <stdint.h>
#include <functional>
#include <string>
#include <vector>

#include "FloatGeometry.h"


namespace psnip {


enum ElementType {
	kRectangle = 0,
	kEllipse,
	kLine,
	kArrow,
	kFreehand,
	kText,
	kSpeechBubble,
	kCounter,
	kHighlight,
	kObfuscate,
	kElementTypeCount
};

enum HighlightMode {
	kHighlightText = 0,		// multiply with a marker colour
	kHighlightArea,			// dim everything else
	kHighlightGrayscale,	// grey everything else
	kHighlightMagnify
};

enum ObfuscateMode {
	kObfuscatePixelate = 0,
	kObfuscateBlur
};

enum {
	kArrowHeadStart	= 1,
	kArrowHeadEnd	= 2
};

enum TextAlignment {
	kAlignLeft = 0,
	kAlignCenter,
	kAlignRight
};

enum {
	kNoHandle = -1,
	// box handles, clockwise from the top left
	kHandleTopLeft = 0,
	kHandleTop,
	kHandleTopRight,
	kHandleRight,
	kHandleBottomRight,
	kHandleBottom,
	kHandleBottomLeft,
	kHandleLeft,
	kHandleTail,			// speech bubble
	// lines
	kHandleStart = 0,
	kHandleEnd = 1
};


/*!	One object drawn on top of the image. Box-shaped elements keep their
	corners in \c start (top left) and \c end (bottom right); lines and
	arrows keep their end points there, in drawing order.
*/
struct Element {
	int32_t			id = 0;
	ElementType		type = kRectangle;
	Point			start;
	Point			end;
	Point			tail;			// speech bubble
	std::vector<Point> points;		// freehand

	float			lineWidth = 2;
	uint32_t		lineColor = 0xffff0000;
	uint32_t		fillColor = 0x00ffffff;	// transparent
	bool			shadow = true;
	int				arrowHeads = kArrowHeadEnd;

	std::string		text;
	std::string		fontFamily;
	float			fontSize = 16;
	bool			bold = false;
	bool			italic = false;
	int				alignment = kAlignLeft;

	int				mode = 0;		// HighlightMode or ObfuscateMode
	int				pixelSize = 8;
	int				blurRadius = 4;
	int				brightness = 70;
	int				magnification = 2;

	int				number = 0;		// counters, kept up to date by EditorDocument

	bool			operator==(const Element& other) const;
	bool			operator!=(const Element& other) const
						{ return !(*this == other); }

	bool			IsLineLike() const
						{ return type == kLine || type == kArrow; }
	bool			IsFilter() const
						{ return type == kHighlight || type == kObfuscate; }
	bool			HasText() const
						{ return type == kText || type == kSpeechBubble; }

	//! The shape's geometric bounds, normalized.
	Rect			Bounds() const;
	//! Everything drawing may touch: stroke, arrow heads, shadow.
	Rect			DrawBounds() const;

	bool			HitTest(const Point& where, float tolerance) const;
	void			MoveBy(float dx, float dy);

	int				HandleCount() const;
	Point			HandlePosition(int handle) const;
	int				HandleAt(const Point& where, float tolerance) const;
	//!	Moves \a handle of \a original to \a to and stores the result in
	//	this element (which may be \a original's copy).
	void			DragHandle(const Element& original, int handle,
						const Point& to);
	//!	Maps all geometry from the current bounds into \a bounds.
	void			SetBounds(const Rect& bounds);
	//!	Applies \a map to every point (rotations, crops), then puts box
	//	corners back in order.
	void			Transform(const std::function<Point(const Point&)>& map);
	void			Normalize();
};


//! The three points of an arrow head whose tip is at \a tip.
void	ArrowHead(const Point& tip, const Point& from, float lineWidth,
			Point& left, Point& right);

//! The outline of a speech bubble: a rounded rectangle with a tail.
std::vector<Point> BubbleOutline(const Rect& box, const Point& tail,
			float cornerRadius);

//! Greedy word wrap into lines at most \a width wide.
std::vector<std::string> WrapText(const std::string& text, float width,
			const std::function<float(const std::string&)>& measure);


}	// namespace psnip


#endif	// POWERSNIP_ELEMENT_H
