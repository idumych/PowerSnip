/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "Renderer.h"

#include <Bitmap.h>
#include <Polygon.h>
#include <Region.h>
#include <Shape.h>
#include <View.h>

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <vector>


using psnip::Element;
using psnip::PixelBuffer;
using psnip::PixelImage;


namespace {


rgb_color
ToRGB(uint32 color)
{
	rgb_color c = { (uint8)((color >> 16) & 0xff), (uint8)((color >> 8) & 0xff),
		(uint8)(color & 0xff), (uint8)(color >> 24) };
	return c;
}


inline BPoint
ToBPoint(const psnip::Point& p)
{
	return BPoint(p.x, p.y);
}


/*!	Draws one element. In the shadow pass every colour becomes a
	translucent black and the shape is offset; filters have no shadow.
*/
class ElementPainter {
public:
	ElementPainter(BView* view, const Element& element, bool shadow)
		:
		fView(view),
		fElement(element),
		fShadow(shadow)
	{
	}

	void Paint()
	{
		fView->PushState();
		if (fShadow)
			fView->SetOrigin(3, 3);
		fView->SetPenSize(std::max(1.0f, fElement.lineWidth));
		fView->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);

		switch (fElement.type) {
			case psnip::kRectangle:
				_Rectangle();
				break;
			case psnip::kEllipse:
				_Ellipse();
				break;
			case psnip::kLine:
			case psnip::kArrow:
				_Line();
				break;
			case psnip::kFreehand:
				_Freehand();
				break;
			case psnip::kText:
				_Text();
				break;
			case psnip::kSpeechBubble:
				_Bubble();
				break;
			case psnip::kCounter:
				_Counter();
				break;
			default:
				break;
		}
		fView->PopState();
	}

private:
	rgb_color _Color(uint32 color) const
	{
		rgb_color c = ToRGB(color);
		if (fShadow) {
			uint8 alpha = c.alpha * 70 / 255;
			c = (rgb_color){ 0, 0, 0, alpha };
		}
		return c;
	}

	bool _HasFill() const { return (fElement.fillColor >> 24) != 0; }
	bool _HasLine() const
	{
		return fElement.lineWidth > 0 && (fElement.lineColor >> 24) != 0;
	}

	BRect _Box() const
	{
		psnip::Rect r = fElement.Bounds();
		return BRect(r.left, r.top, r.right, r.bottom);
	}

	void _Rectangle()
	{
		BRect box = _Box();
		if (_HasFill()) {
			fView->SetHighColor(_Color(fElement.fillColor));
			fView->FillRect(box);
		}
		if (_HasLine()) {
			fView->SetHighColor(_Color(fElement.lineColor));
			fView->StrokeRect(box);
		}
	}

	void _Ellipse()
	{
		BRect box = _Box();
		if (_HasFill()) {
			fView->SetHighColor(_Color(fElement.fillColor));
			fView->FillEllipse(box);
		}
		if (_HasLine()) {
			fView->SetHighColor(_Color(fElement.lineColor));
			fView->StrokeEllipse(box);
		}
	}

	void _Head(const psnip::Point& tip, const psnip::Point& from)
	{
		psnip::Point left, right;
		psnip::ArrowHead(tip, from, fElement.lineWidth, left, right);
		BPoint points[3] = { ToBPoint(tip), ToBPoint(left), ToBPoint(right) };
		fView->FillPolygon(points, 3);
	}

	void _Line()
	{
		if (!_HasLine())
			return;
		fView->SetHighColor(_Color(fElement.lineColor));
		psnip::Point a = fElement.start;
		psnip::Point b = fElement.end;
		int heads = fElement.arrowHeads;
		// stop the stroke inside the heads, so its round cap doesn't show
		float length = psnip::Distance(a, b);
		float inset = (8 + fElement.lineWidth * 3) * 0.6f;
		psnip::Point lineA = a;
		psnip::Point lineB = b;
		if (length > 2 * inset) {
			float dx = (b.x - a.x) / length * inset;
			float dy = (b.y - a.y) / length * inset;
			if (heads & psnip::kArrowHeadStart)
				lineA = psnip::Point(a.x + dx, a.y + dy);
			if (heads & psnip::kArrowHeadEnd)
				lineB = psnip::Point(b.x - dx, b.y - dy);
		}
		fView->StrokeLine(ToBPoint(lineA), ToBPoint(lineB));
		if (heads & psnip::kArrowHeadEnd)
			_Head(b, a);
		if (heads & psnip::kArrowHeadStart)
			_Head(a, b);
	}

	void _Freehand()
	{
		if (!_HasLine() || fElement.points.empty())
			return;
		fView->SetHighColor(_Color(fElement.lineColor));
		if (fElement.points.size() == 1) {
			BPoint p = ToBPoint(fElement.points[0]);
			fView->StrokeLine(p, p);
			return;
		}
		BShape shape;
		shape.MoveTo(ToBPoint(fElement.points[0]));
		for (size_t i = 1; i < fElement.points.size(); i++)
			shape.LineTo(ToBPoint(fElement.points[i]));
		fView->MovePenTo(B_ORIGIN);
		fView->StrokeShape(&shape);
	}

	void _DrawText(BRect area)
	{
		if (fElement.text.empty())
			return;
		BFont font;
		Renderer::ElementFont(fElement, font);
		fView->SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		float lineHeight = ceilf(height.ascent + height.descent
			+ height.leading);
		std::vector<std::string> lines = psnip::WrapText(fElement.text,
			area.Width(), [&](const std::string& s) {
				return font.StringWidth(s.c_str());
			});
		// in the current coordinates, so the shadow's origin applies too
		BRegion clip(area.InsetByCopy(-1, -1));
		fView->ConstrainClippingRegion(&clip);
		fView->SetHighColor(_Color(fElement.lineColor));
		fView->SetDrawingMode(B_OP_ALPHA);
		float y = area.top + ceilf(height.ascent);
		for (const std::string& line : lines) {
			float width = font.StringWidth(line.c_str());
			float x = area.left;
			if (fElement.alignment == psnip::kAlignCenter)
				x = area.left + (area.Width() - width) / 2;
			else if (fElement.alignment == psnip::kAlignRight)
				x = area.right - width;
			fView->DrawString(line.c_str(), BPoint(x, y));
			y += lineHeight;
			if (y - height.ascent > area.bottom)
				break;
		}
		fView->ConstrainClippingRegion(NULL);
	}

	void _Text()
	{
		BRect box = _Box();
		if (_HasFill()) {
			fView->SetHighColor(_Color(fElement.fillColor));
			fView->FillRect(box);
		}
		if (_HasLine()) {
			fView->SetHighColor(_Color(fElement.lineColor));
			fView->StrokeRect(box);
		}
		_DrawText(Renderer::TextRect(fElement));
	}

	void _Bubble()
	{
		std::vector<psnip::Point> outline = psnip::BubbleOutline(
			fElement.Bounds(), fElement.tail, 10);
		std::vector<BPoint> points;
		for (const psnip::Point& p : outline)
			points.push_back(ToBPoint(p));
		if (_HasFill()) {
			fView->SetHighColor(_Color(fElement.fillColor));
			fView->FillPolygon(points.data(), points.size());
		}
		if (_HasLine()) {
			fView->SetHighColor(_Color(fElement.lineColor));
			fView->StrokePolygon(points.data(), points.size(), true);
		}
		_DrawText(Renderer::TextRect(fElement));
	}

	void _Counter()
	{
		BRect box = _Box();
		fView->SetHighColor(_Color(fElement.fillColor));
		fView->FillEllipse(box);
		if (fShadow)
			return;
		char label[16];
		snprintf(label, sizeof(label), "%d", fElement.number);
		BFont font;
		Renderer::ElementFont(fElement, font);
		font.SetSize(std::max(6.0f, box.Height() * 0.55f));
		fView->SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		float width = font.StringWidth(label);
		fView->SetHighColor(_Color(fElement.lineColor));
		fView->SetDrawingMode(B_OP_ALPHA);
		fView->DrawString(label, BPoint(
			box.left + (box.Width() - width) / 2,
			box.top + (box.Height() + height.ascent - height.descent) / 2));
	}

	BView*			fView;
	const Element&	fElement;
	bool			fShadow;
};


PixelBuffer
BufferOf(BBitmap* bitmap)
{
	PixelBuffer buffer = { (uint32_t*)bitmap->Bits(),
		(int)bitmap->Bounds().IntegerWidth() + 1,
		(int)bitmap->Bounds().IntegerHeight() + 1,
		(int)(bitmap->BytesPerRow() / 4) };
	return buffer;
}


void
ApplyFilter(BBitmap* canvas, const Element& element)
{
	PixelBuffer buffer = BufferOf(canvas);
	psnip::Rect area = element.Bounds();
	switch (element.type) {
		case psnip::kHighlight:
			switch (element.mode) {
				case psnip::kHighlightArea:
					psnip::HighlightArea(buffer, area, element.brightness,
						element.blurRadius);
					break;
				case psnip::kHighlightGrayscale:
					psnip::GrayscaleOutside(buffer, area);
					break;
				case psnip::kHighlightMagnify:
					psnip::Magnify(buffer, area, element.magnification);
					break;
				default:
					psnip::HighlightMultiply(buffer, area, element.fillColor);
					break;
			}
			break;
		case psnip::kObfuscate:
			if (element.mode == psnip::kObfuscateBlur)
				psnip::BoxBlur(buffer, area, element.blurRadius);
			else
				psnip::Pixelate(buffer, area, element.pixelSize);
			break;
		default:
			break;
	}
}


}	// namespace


BBitmap*
Renderer::CreateCanvas(int32 width, int32 height)
{
	BRect bounds(0, 0, std::max<int32>(1, width) - 1,
		std::max<int32>(1, height) - 1);
	BBitmap* canvas = new BBitmap(bounds, B_BITMAP_ACCEPTS_VIEWS, B_RGBA32);
	if (canvas->InitCheck() != B_OK) {
		delete canvas;
		return NULL;
	}
	BView* view = new BView(bounds, "canvas", B_FOLLOW_NONE, 0);
	canvas->AddChild(view);
	return canvas;
}


void
Renderer::CopyImageToBitmap(const PixelImage& image, BBitmap* bitmap)
{
	int32 width = std::min<int32>(image.Width(),
		bitmap->Bounds().IntegerWidth() + 1);
	int32 height = std::min<int32>(image.Height(),
		bitmap->Bounds().IntegerHeight() + 1);
	uint8* bits = (uint8*)bitmap->Bits();
	for (int32 y = 0; y < height; y++) {
		memcpy(bits + y * bitmap->BytesPerRow(),
			image.Bits() + (size_t)y * image.Width(), width * 4);
	}
}


PixelImage
Renderer::ImageFromBitmap(const BBitmap* source)
{
	if (source == NULL)
		return PixelImage();
	int32 width = source->Bounds().IntegerWidth() + 1;
	int32 height = source->Bounds().IntegerHeight() + 1;
	const BBitmap* bitmap = source;
	BBitmap* converted = NULL;
	color_space space = source->ColorSpace();
	if (space != B_RGB32 && space != B_RGBA32) {
		converted = new BBitmap(source->Bounds(), B_RGBA32);
		if (converted->ImportBits(source) != B_OK) {
			delete converted;
			return PixelImage();
		}
		bitmap = converted;
		space = B_RGBA32;
	}
	PixelImage image(width, height);
	const uint8* bits = (const uint8*)bitmap->Bits();
	for (int32 y = 0; y < height; y++) {
		uint32_t* row = image.Bits() + (size_t)y * width;
		memcpy(row, bits + y * bitmap->BytesPerRow(), width * 4);
		// B_RGB32's fourth byte is undefined (often 0)
		if (space == B_RGB32) {
			for (int32 x = 0; x < width; x++)
				row[x] |= 0xff000000;
		}
	}
	delete converted;
	return image;
}


void
Renderer::ElementFont(const Element& element, BFont& font)
{
	font = *be_plain_font;
	uint16 face = 0;
	if (element.bold)
		face |= B_BOLD_FACE;
	if (element.italic)
		face |= B_ITALIC_FACE;
	if (!element.fontFamily.empty()) {
		font_family family;
		strlcpy(family, element.fontFamily.c_str(), sizeof(family));
		if (font.SetFamilyAndFace(family, face == 0 ? B_REGULAR_FACE : face)
				!= B_OK)
			font.SetFace(face == 0 ? B_REGULAR_FACE : face);
	} else if (face != 0)
		font.SetFace(face);
	font.SetSize(std::max(4.0f, element.fontSize));
}


BRect
Renderer::TextRect(const Element& element)
{
	psnip::Rect r = element.Bounds();
	float inset = std::max(2.0f, element.lineWidth) + 3;
	if (element.type == psnip::kSpeechBubble)
		inset += 4;
	BRect rect(r.left + inset, r.top + inset, r.right - inset,
		r.bottom - inset);
	if (!rect.IsValid())
		rect = BRect(r.left, r.top, r.right, r.bottom);
	return rect;
}


void
Renderer::Render(const psnip::EditorDocument& document, BBitmap* canvas,
	int32 hiddenId)
{
	if (canvas == NULL || !canvas->Lock())
		return;
	BView* view = canvas->ChildAt(0);
	CopyImageToBitmap(document.GetImage(), canvas);

	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	for (const Element& element : document.Elements()) {
		if (element.IsFilter()) {
			view->Sync();
			ApplyFilter(canvas, element);
			continue;
		}
		Element copy;
		const Element* painted = &element;
		if (element.id == hiddenId) {
			// its text is being edited in place: draw the box only
			copy = element;
			copy.text.clear();
			painted = &copy;
		}
		if (painted->shadow)
			ElementPainter(view, *painted, true).Paint();
		ElementPainter(view, *painted, false).Paint();
	}
	view->PopState();
	view->Sync();
	canvas->Unlock();
}


BBitmap*
Renderer::Flatten(const psnip::EditorDocument& document)
{
	BBitmap* canvas = CreateCanvas(document.Width(), document.Height());
	if (canvas == NULL)
		return NULL;
	Render(document, canvas);
	BBitmap* result = new BBitmap(canvas->Bounds(), B_RGBA32);
	if (result->InitCheck() == B_OK) {
		memcpy(result->Bits(), canvas->Bits(),
			std::min(result->BitsLength(), canvas->BitsLength()));
	} else {
		delete result;
		result = NULL;
	}
	delete canvas;
	return result;
}
