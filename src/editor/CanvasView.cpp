/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "CanvasView.h"

#include <Bitmap.h>
#include <Cursor.h>
#include <Region.h>
#include <ScrollBar.h>
#include <TextView.h>
#include <Window.h>

#include <algorithm>
#include <cmath>

#include "EditorDefs.h"
#include "EditorSettings.h"
#include "Renderer.h"


using psnip::Element;
using psnip::Point;


namespace {

enum {
	kMsgFinishText = 'CVft'
};

const float kHandleSize = 7;
const float kCounterSize = 30;


//!	The text editor shown over a text or bubble element; Escape ends it.
class InlineTextView : public BTextView {
public:
	InlineTextView(BRect frame, BRect textRect)
		:
		BTextView(frame, "inline text", textRect, B_FOLLOW_NONE,
			B_WILL_DRAW | B_NAVIGABLE)
	{
	}

	void KeyDown(const char* bytes, int32 numBytes) override
	{
		if (numBytes == 1 && bytes[0] == B_ESCAPE) {
			Window()->PostMessage(kMsgFinishText, Parent());
			return;
		}
		BTextView::KeyDown(bytes, numBytes);
	}
};


const char*
AddName(int32 type)
{
	switch (type) {
		case psnip::kRectangle:		return "Add rectangle";
		case psnip::kEllipse:		return "Add ellipse";
		case psnip::kLine:			return "Add line";
		case psnip::kArrow:			return "Add arrow";
		case psnip::kFreehand:		return "Add freehand line";
		case psnip::kText:			return "Add text";
		case psnip::kSpeechBubble:	return "Add speech bubble";
		case psnip::kCounter:		return "Add step number";
		case psnip::kHighlight:		return "Add highlight";
		case psnip::kObfuscate:		return "Add obfuscation";
	}
	return "Add object";
}


rgb_color
ToRGB(uint32 c)
{
	rgb_color color = { (uint8)(c >> 16), (uint8)(c >> 8), (uint8)c,
		(uint8)(c >> 24) };
	return color;
}

}	// namespace


CanvasView::CanvasView(psnip::EditorDocument* document)
	:
	BView("canvas", B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
	fDocument(document),
	fRendered(NULL),
	fDirty(true),
	fZoom(1),
	fTool(kToolSelect),
	fCropMode(kCropRectangle),
	fDrag(kDragNone),
	fDragId(-1),
	fHandle(psnip::kNoHandle),
	fHasCrop(false),
	fTextEditor(NULL),
	fEditingId(-1)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


CanvasView::~CanvasView()
{
	delete fRendered;
}


void
CanvasView::AttachedToWindow()
{
	BView::AttachedToWindow();
	_UpdateScrollBars();
}


// #pragma mark - coordinates


Point
CanvasView::_ToDocument(BPoint where) const
{
	return Point(where.x / fZoom, where.y / fZoom);
}


BPoint
CanvasView::_ToView(const Point& point) const
{
	return BPoint(point.x * fZoom, point.y * fZoom);
}


BRect
CanvasView::_ToView(const psnip::Rect& rect) const
{
	return BRect(rect.left * fZoom, rect.top * fZoom, rect.right * fZoom,
		rect.bottom * fZoom);
}


Point
CanvasView::_Clamp(const Point& point) const
{
	return Point(std::max(0.0f, std::min((float)fDocument->Width(), point.x)),
		std::max(0.0f, std::min((float)fDocument->Height(), point.y)));
}


// #pragma mark - state


void
CanvasView::SetTool(int32 tool)
{
	if (fTextEditor != NULL)
		FinishTextEditing();
	if (fTool == kToolCrop && tool != kToolCrop)
		CancelCrop();
	fTool = tool;
	if (tool != kToolSelect && tool != kToolCrop) {
		fDocument->ClearSelection();
		_Notify(kMsgEditorSelectionChanged);
	}
	Invalidate();
}


void
CanvasView::SetCropMode(int32 mode)
{
	fCropMode = mode;
	fHasCrop = false;
	Invalidate();
}


float
CanvasView::FitZoom() const
{
	BRect bounds = Bounds();
	if (fDocument->Width() <= 0 || fDocument->Height() <= 0)
		return 1;
	float zoom = std::min((bounds.Width() + 1) / fDocument->Width(),
		(bounds.Height() + 1) / fDocument->Height());
	return std::min(1.0f, std::max(0.05f, zoom));
}


void
CanvasView::SetZoom(float zoom)
{
	if (fTextEditor != NULL)
		FinishTextEditing();
	zoom = std::max(0.05f, std::min(16.0f, zoom));
	if (zoom == fZoom)
		return;
	// keep the centre of what is visible in place
	BRect bounds = Bounds();
	Point center = _ToDocument(BPoint((bounds.left + bounds.right) / 2,
		(bounds.top + bounds.bottom) / 2));
	fZoom = zoom;
	_UpdateScrollBars();
	BPoint target(center.x * fZoom - bounds.Width() / 2,
		center.y * fZoom - bounds.Height() / 2);
	float maxX = std::max(0.0f, fDocument->Width() * fZoom - bounds.Width());
	float maxY = std::max(0.0f, fDocument->Height() * fZoom - bounds.Height());
	ScrollTo(BPoint(std::max(0.0f, std::min(maxX, target.x)),
		std::max(0.0f, std::min(maxY, target.y))));
	Invalidate();
	_Notify(kMsgEditorZoomChanged);
}


void
CanvasView::DocumentChanged()
{
	fDirty = true;
	if (fHasCrop) {
		// the image may have shrunk under the crop rectangle
		fCrop.right = std::min(fCrop.right, (float)fDocument->Width());
		fCrop.bottom = std::min(fCrop.bottom, (float)fDocument->Height());
		if (!fCrop.IsValid())
			fHasCrop = false;
	}
	_UpdateScrollBars();
	Invalidate();
}


void
CanvasView::_Notify(uint32 what)
{
	if (Window() != NULL)
		Window()->PostMessage(what);
}


void
CanvasView::_Commit(const char* name, const char* mergeKey)
{
	fDocument->Commit(name, fBefore, mergeKey);
	_Notify(kMsgEditorDocumentChanged);
}


void
CanvasView::_UpdateScrollBars()
{
	BRect bounds = Bounds();
	float width = fDocument->Width() * fZoom;
	float height = fDocument->Height() * fZoom;
	if (BScrollBar* bar = ScrollBar(B_HORIZONTAL)) {
		float range = std::max(0.0f, width - bounds.Width() - 1);
		bar->SetRange(0, range);
		bar->SetProportion(width > 0
			? std::min(1.0f, (bounds.Width() + 1) / width) : 1);
		bar->SetSteps(16, std::max(16.0f, bounds.Width() / 2));
	}
	if (BScrollBar* bar = ScrollBar(B_VERTICAL)) {
		float range = std::max(0.0f, height - bounds.Height() - 1);
		bar->SetRange(0, range);
		bar->SetProportion(height > 0
			? std::min(1.0f, (bounds.Height() + 1) / height) : 1);
		bar->SetSteps(16, std::max(16.0f, bounds.Height() / 2));
	}
}


void
CanvasView::FrameResized(float width, float height)
{
	_UpdateScrollBars();
	Invalidate();
}


// #pragma mark - drawing


void
CanvasView::_Render()
{
	int32 width = std::max(1, fDocument->Width());
	int32 height = std::max(1, fDocument->Height());
	if (fRendered == NULL
		|| fRendered->Bounds().IntegerWidth() + 1 != width
		|| fRendered->Bounds().IntegerHeight() + 1 != height) {
		delete fRendered;
		fRendered = Renderer::CreateCanvas(width, height);
	}
	Renderer::Render(*fDocument, fRendered, fEditingId);
	fDirty = false;
}


void
CanvasView::Draw(BRect updateRect)
{
	if (fDirty)
		_Render();

	BRect image(0, 0, fDocument->Width() * fZoom - 1,
		fDocument->Height() * fZoom - 1);
	// the surroundings
	BRegion outside(updateRect);
	outside.Exclude(image);
	SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR),
		B_DARKEN_2_TINT));
	FillRegion(&outside);

	if (fRendered != NULL && image.Intersects(updateRect)) {
		// a checkerboard shows through transparent parts
		BRect visible = image & updateRect;
		SetHighColor(255, 255, 255);
		SetLowColor(204, 204, 204);
		pattern checker = { { 0xf0, 0xf0, 0xf0, 0xf0, 0x0f, 0x0f, 0x0f,
			0x0f } };
		FillRect(visible, checker);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(fRendered, fRendered->Bounds(), image,
			fZoom < 1 ? B_FILTER_BITMAP_BILINEAR : 0);
		SetDrawingMode(B_OP_COPY);
	}
	_DrawOverlays();
}


void
CanvasView::_DrawHandle(BPoint center)
{
	float half = floorf(kHandleSize / 2);
	BRect r(floorf(center.x) - half, floorf(center.y) - half,
		floorf(center.x) + half, floorf(center.y) + half);
	SetHighColor(255, 255, 255);
	FillRect(r);
	SetHighColor(0, 0, 0);
	StrokeRect(r);
}


void
CanvasView::_DrawOverlays()
{
	SetDrawingMode(B_OP_COPY);
	SetPenSize(1);
	const std::vector<int32_t>& selection = fDocument->Selection();
	for (int32_t id : selection) {
		const Element* e = fDocument->FindElement(id);
		if (e == NULL)
			continue;
		if (selection.size() > 1) {
			// several: a dotted frame each, no handles
			SetHighColor(0, 0, 0);
			SetLowColor(255, 255, 255);
			StrokeRect(_ToView(e->Bounds()).InsetByCopy(-2, -2),
				B_MIXED_COLORS);
			continue;
		}
		if (!e->IsLineLike()) {
			SetHighColor(0, 0, 0);
			SetLowColor(255, 255, 255);
			StrokeRect(_ToView(e->Bounds()), B_MIXED_COLORS);
		}
		for (int i = 0; i < e->HandleCount(); i++)
			_DrawHandle(_ToView(e->HandlePosition(i)));
	}

	if (fDrag == kDragRubberBand) {
		SetHighColor(0, 0, 0);
		SetLowColor(255, 255, 255);
		StrokeRect(_ToView(fRubberBand), B_MIXED_COLORS);
	}

	if (fTool == kToolCrop && fHasCrop) {
		BRect crop = _ToView(fCrop);
		if (fCropMode == kCropRectangle) {
			// dim everything that will go
			BRegion dim(BRect(0, 0, fDocument->Width() * fZoom - 1,
				fDocument->Height() * fZoom - 1));
			dim.Exclude(crop);
			SetDrawingMode(B_OP_ALPHA);
			SetHighColor(0, 0, 0, 110);
			FillRegion(&dim);
			SetDrawingMode(B_OP_COPY);
			SetHighColor(0, 0, 0);
			SetLowColor(255, 255, 255);
			StrokeRect(crop, B_MIXED_COLORS);
			Element frame = _CropElement();
			for (int i = 0; i < frame.HandleCount(); i++)
				_DrawHandle(_ToView(frame.HandlePosition(i)));
		} else {
			// the strip that will be cut out
			BRect band = fCropMode == kCropRemoveHorizontal
				? BRect(0, crop.top, fDocument->Width() * fZoom - 1,
					crop.bottom)
				: BRect(crop.left, 0, crop.right,
					fDocument->Height() * fZoom - 1);
			SetDrawingMode(B_OP_ALPHA);
			SetHighColor(220, 30, 30, 90);
			FillRect(band);
			SetDrawingMode(B_OP_COPY);
		}
	}
}


Element
CanvasView::_CropElement() const
{
	Element frame;
	frame.type = psnip::kRectangle;
	frame.start = Point(fCrop.left, fCrop.top);
	frame.end = Point(fCrop.right, fCrop.bottom);
	return frame;
}


// #pragma mark - mouse


void
CanvasView::MouseDown(BPoint where)
{
	if (fTextEditor != NULL) {
		FinishTextEditing();
		return;
	}
	MakeFocus(true);

	int32 buttons = 0;
	int32 clicks = 1;
	if (BMessage* message = Window()->CurrentMessage()) {
		message->FindInt32("buttons", &buttons);
		message->FindInt32("clicks", &clicks);
	}
	bool shift = (modifiers() & B_SHIFT_KEY) != 0;
	Point p = _ToDocument(where);
	float tolerance = 4 / fZoom;
	float handleTolerance = (kHandleSize / 2 + 1) / fZoom;

	SetMouseEventMask(B_POINTER_EVENTS,
		B_LOCK_WINDOW_FOCUS | B_NO_POINTER_HISTORY);
	fBefore = fDocument->Snapshot();
	fDragStart = p;
	fLast = p;
	fDrag = kDragNone;

	switch (fTool) {
		case kToolSelect:
		{
			const std::vector<int32_t>& selection = fDocument->Selection();
			if (selection.size() == 1) {
				const Element* e = fDocument->FindElement(selection[0]);
				int handle = e != NULL
					? e->HandleAt(p, handleTolerance) : psnip::kNoHandle;
				if (handle != psnip::kNoHandle) {
					fDrag = kDragHandle;
					fOriginal = *e;
					fDragId = e->id;
					fHandle = handle;
					return;
				}
			}
			int32 hit = fDocument->HitTest(p, tolerance);
			if (hit >= 0) {
				const Element* e = fDocument->FindElement(hit);
				if (clicks >= 2 && e->HasText()) {
					fDocument->Select(hit);
					BeginTextEditing(hit);
					return;
				}
				if (shift) {
					if (fDocument->IsSelected(hit)) {
						fDocument->Deselect(hit);
						_Notify(kMsgEditorSelectionChanged);
						Invalidate();
						return;
					}
					fDocument->Select(hit, true);
				} else if (!fDocument->IsSelected(hit))
					fDocument->Select(hit);
				fDrag = kDragMove;
			} else {
				if (!shift)
					fDocument->ClearSelection();
				fDrag = kDragRubberBand;
				fRubberBand = psnip::Rect(p.x, p.y, p.x, p.y);
			}
			_Notify(kMsgEditorSelectionChanged);
			Invalidate();
			return;
		}

		case kToolCrop:
		{
			p = _Clamp(p);
			fDragStart = p;
			fLast = p;
			if (fCropMode != kCropRectangle) {
				fHasCrop = true;
				fCrop = psnip::Rect(p.x, p.y, p.x, p.y);
				fDrag = kDragStrip;
				Invalidate();
				return;
			}
			if (fHasCrop) {
				Element frame = _CropElement();
				int handle = frame.HandleAt(p, handleTolerance);
				if (handle != psnip::kNoHandle) {
					fOriginal = frame;
					fHandle = handle;
					fDrag = kDragCropHandle;
					return;
				}
				if (fCrop.Contains(p)) {
					if (clicks >= 2) {
						ApplyCrop();
						return;
					}
					fDrag = kDragCropMove;
					return;
				}
			}
			fHasCrop = true;
			fCrop = psnip::Rect(p.x, p.y, p.x, p.y);
			fDrag = kDragCrop;
			Invalidate();
			return;
		}

		default:
		{
			int32 type = ElementTypeForTool(fTool);
			if (type < 0)
				return;
			EditorSettings& settings = EditorSettings::Default();
			settings.Lock();
			Element e = settings.Template(fTool);
			settings.Unlock();
			e.start = e.end = p;
			if (type == psnip::kFreehand)
				e.points.push_back(p);
			if (type == psnip::kCounter) {
				float half = kCounterSize / 2;
				e.start = Point(p.x - half, p.y - half);
				e.end = Point(p.x + half, p.y + half);
			}
			fDragId = fDocument->AddElement(e);
			fDocument->Select(fDragId);
			fDrag = type == psnip::kCounter ? kDragMove : kDragCreate;
			if (type == psnip::kCounter) {
				_Commit(AddName(type));
				fBefore = fDocument->Snapshot();
			}
			DocumentChanged();
			_Notify(kMsgEditorSelectionChanged);
			return;
		}
	}
}


void
CanvasView::MouseMoved(BPoint where, uint32 transit,
	const BMessage* dragMessage)
{
	if (fDrag == kDragNone) {
		_UpdateCursor(where);
		return;
	}
	Point p = _ToDocument(where);
	bool shift = (modifiers() & B_SHIFT_KEY) != 0;

	switch (fDrag) {
		case kDragCreate:
		{
			Element* e = fDocument->FindElement(fDragId);
			if (e == NULL)
				break;
			if (e->type == psnip::kFreehand) {
				if (psnip::Distance(p, e->points.back()) * fZoom >= 1.5f)
					e->points.push_back(p);
			} else if (e->IsLineLike()) {
				if (shift) {
					// snap to 15 degree steps
					float dx = p.x - fDragStart.x;
					float dy = p.y - fDragStart.y;
					float length = std::sqrt(dx * dx + dy * dy);
					float angle = std::atan2(dy, dx);
					float step = M_PI / 12;
					angle = std::round(angle / step) * step;
					p = Point(fDragStart.x + std::cos(angle) * length,
						fDragStart.y + std::sin(angle) * length);
				}
				e->end = p;
			} else {
				if (shift) {
					// squares and circles
					float dx = p.x - fDragStart.x;
					float dy = p.y - fDragStart.y;
					float size = std::max(std::fabs(dx), std::fabs(dy));
					p = Point(fDragStart.x + (dx < 0 ? -size : size),
						fDragStart.y + (dy < 0 ? -size : size));
				}
				e->start = fDragStart;
				e->end = p;
			}
			DocumentChanged();
			break;
		}
		case kDragMove:
		{
			float dx = p.x - fLast.x;
			float dy = p.y - fLast.y;
			for (int32_t id : fDocument->Selection()) {
				if (Element* e = fDocument->FindElement(id))
					e->MoveBy(dx, dy);
			}
			fLast = p;
			DocumentChanged();
			break;
		}
		case kDragHandle:
		{
			Element* e = fDocument->FindElement(fDragId);
			if (e != NULL) {
				e->DragHandle(fOriginal, fHandle, p);
				DocumentChanged();
			}
			break;
		}
		case kDragRubberBand:
			fRubberBand = psnip::Rect::FromPoints(fDragStart, p);
			Invalidate();
			break;
		case kDragCrop:
		case kDragStrip:
			fCrop = psnip::Rect::FromPoints(fDragStart, _Clamp(p));
			Invalidate();
			break;
		case kDragCropHandle:
		{
			Element frame;
			frame.DragHandle(fOriginal, fHandle, _Clamp(p));
			fCrop = frame.Bounds();
			Invalidate();
			break;
		}
		case kDragCropMove:
		{
			float dx = p.x - fLast.x;
			float dy = p.y - fLast.y;
			dx = std::max(-fCrop.left, std::min(fDocument->Width()
				- fCrop.right, dx));
			dy = std::max(-fCrop.top, std::min(fDocument->Height()
				- fCrop.bottom, dy));
			fCrop = fCrop.OffsetBy(dx, dy);
			fLast = Point(fLast.x + dx, fLast.y + dy);
			Invalidate();
			break;
		}
		default:
			break;
	}
}


void
CanvasView::MouseUp(BPoint where)
{
	Point p = _ToDocument(where);
	DragMode drag = fDrag;
	fDrag = kDragNone;

	switch (drag) {
		case kDragCreate:
		{
			Element* e = fDocument->FindElement(fDragId);
			if (e == NULL)
				break;
			e->Normalize();
			psnip::Rect bounds = e->Bounds();
			bool tiny = e->IsLineLike()
				? psnip::Distance(e->start, e->end) * fZoom < 3
				: e->type != psnip::kFreehand
					&& bounds.Width() * fZoom < 4 && bounds.Height() * fZoom < 4;
			if (tiny && e->HasText()) {
				// a click: a box of a sensible size
				float height = e->fontSize * 2 + 16;
				e->start = fDragStart;
				e->end = Point(fDragStart.x + 220, fDragStart.y + height);
				bounds = e->Bounds();
			} else if (tiny) {
				fDocument->Restore(fBefore);
				fDocument->ClearSelection();
				DocumentChanged();
				_Notify(kMsgEditorSelectionChanged);
				break;
			}
			if (e->type == psnip::kSpeechBubble) {
				e->tail = Point(bounds.left + bounds.Width() * 0.25f,
					bounds.bottom + std::max(30.0f, bounds.Height() * 0.6f));
			}
			int32 id = e->id;
			bool hasText = e->HasText();
			_Commit(AddName(e->type));
			DocumentChanged();
			if (hasText)
				BeginTextEditing(id);
			break;
		}
		case kDragMove:
			_Commit("Move");
			break;
		case kDragHandle:
			if (Element* e = fDocument->FindElement(fDragId))
				e->Normalize();
			_Commit("Resize");
			DocumentChanged();
			break;
		case kDragRubberBand:
		{
			std::vector<int32_t> ids = fDocument->ElementsIn(fRubberBand);
			for (int32_t id : ids)
				fDocument->Select(id, true);
			_Notify(kMsgEditorSelectionChanged);
			Invalidate();
			break;
		}
		case kDragCrop:
		case kDragCropHandle:
			if (fCrop.Width() * fZoom < 3 || fCrop.Height() * fZoom < 3)
				fHasCrop = false;
			_Notify(kMsgEditorSelectionChanged);
			Invalidate();
			break;
		case kDragStrip:
		{
			bool horizontal = fCropMode == kCropRemoveHorizontal;
			int from = (int)std::floor(horizontal ? fCrop.top : fCrop.left);
			int to = (int)std::ceil(horizontal ? fCrop.bottom : fCrop.right);
			fHasCrop = false;
			if (to - from >= 1 && fDocument->RemoveStrip(horizontal, from, to))
				_Notify(kMsgEditorDocumentChanged);
			DocumentChanged();
			break;
		}
		default:
			break;
	}
	(void)p;
	_UpdateCursor(where);
}


void
CanvasView::_UpdateCursor(BPoint where)
{
	BCursorID id = B_CURSOR_ID_SYSTEM_DEFAULT;
	Point p = _ToDocument(where);
	float handleTolerance = (kHandleSize / 2 + 1) / fZoom;
	if (fTool == kToolSelect) {
		const std::vector<int32_t>& selection = fDocument->Selection();
		int handle = psnip::kNoHandle;
		const Element* e = NULL;
		if (selection.size() == 1) {
			e = fDocument->FindElement(selection[0]);
			if (e != NULL)
				handle = e->HandleAt(p, handleTolerance);
		}
		if (handle != psnip::kNoHandle && !e->IsLineLike()
			&& handle != psnip::kHandleTail) {
			static const BCursorID kResize[] = {
				B_CURSOR_ID_RESIZE_NORTH_WEST_SOUTH_EAST,
				B_CURSOR_ID_RESIZE_NORTH_SOUTH,
				B_CURSOR_ID_RESIZE_NORTH_EAST_SOUTH_WEST,
				B_CURSOR_ID_RESIZE_EAST_WEST,
				B_CURSOR_ID_RESIZE_NORTH_WEST_SOUTH_EAST,
				B_CURSOR_ID_RESIZE_NORTH_SOUTH,
				B_CURSOR_ID_RESIZE_NORTH_EAST_SOUTH_WEST,
				B_CURSOR_ID_RESIZE_EAST_WEST
			};
			id = kResize[handle];
		} else if (handle != psnip::kNoHandle)
			id = B_CURSOR_ID_CROSS_HAIR;
		else if (fDocument->HitTest(p, 4 / fZoom) >= 0)
			id = B_CURSOR_ID_MOVE;
	} else if (fTool == kToolCrop) {
		id = B_CURSOR_ID_CROSS_HAIR;
		if (fHasCrop && fCropMode == kCropRectangle) {
			int handle = _CropElement().HandleAt(p, handleTolerance);
			if (handle != psnip::kNoHandle)
				id = B_CURSOR_ID_RESIZE_NORTH_WEST_SOUTH_EAST;
			else if (fCrop.Contains(p))
				id = B_CURSOR_ID_MOVE;
		}
	} else if (fTool == kToolText)
		id = B_CURSOR_ID_I_BEAM;
	else
		id = B_CURSOR_ID_CROSS_HAIR;
	BCursor cursor(id);
	SetViewCursor(&cursor);
}


// #pragma mark - commands


void
CanvasView::ApplyCrop()
{
	if (!fHasCrop || fCropMode != kCropRectangle)
		return;
	fHasCrop = false;
	if (fDocument->Crop(fCrop))
		_Notify(kMsgEditorDocumentChanged);
	DocumentChanged();
	_Notify(kMsgEditorToolDone);
}


void
CanvasView::CancelCrop()
{
	if (!fHasCrop)
		return;
	fHasCrop = false;
	Invalidate();
	_Notify(kMsgEditorSelectionChanged);
}


void
CanvasView::Nudge(float dx, float dy)
{
	if (fDocument->Selection().empty())
		return;
	fBefore = fDocument->Snapshot();
	for (int32_t id : fDocument->Selection()) {
		if (Element* e = fDocument->FindElement(id))
			e->MoveBy(dx, dy);
	}
	_Commit("Move", "nudge");
	DocumentChanged();
}


void
CanvasView::DeleteSelection()
{
	if (fDocument->Selection().empty())
		return;
	fBefore = fDocument->Snapshot();
	std::vector<int32_t> ids = fDocument->Selection();
	fDocument->RemoveElements(ids);
	_Commit("Delete");
	DocumentChanged();
	_Notify(kMsgEditorSelectionChanged);
}


void
CanvasView::BeginTextEditing(int32 id)
{
	if (fTextEditor != NULL)
		FinishTextEditing();
	Element* e = fDocument->FindElement(id);
	if (e == NULL || !e->HasText())
		return;
	fEditingId = id;
	fEditBefore = fDocument->Snapshot();

	BRect area = Renderer::TextRect(*e);
	BRect frame(area.left * fZoom, area.top * fZoom, area.right * fZoom,
		area.bottom * fZoom);
	BRect textRect = frame.OffsetToCopy(B_ORIGIN);
	InlineTextView* editor = new InlineTextView(frame, textRect);
	BFont font;
	Renderer::ElementFont(*e, font);
	font.SetSize(font.Size() * fZoom);
	rgb_color textColor = ToRGB(e->lineColor | 0xff000000);
	editor->SetStylable(false);
	editor->SetFontAndColor(&font, B_FONT_ALL, &textColor);
	editor->SetAlignment(e->alignment == psnip::kAlignCenter ? B_ALIGN_CENTER
		: e->alignment == psnip::kAlignRight ? B_ALIGN_RIGHT : B_ALIGN_LEFT);
	rgb_color background = (e->fillColor >> 24) >= 128
		? ToRGB(e->fillColor | 0xff000000) : (rgb_color){ 255, 255, 255, 255 };
	editor->SetViewColor(background);
	editor->SetLowColor(background);
	editor->SetText(e->text.c_str());
	editor->SelectAll();
	fTextEditor = editor;
	AddChild(editor);
	editor->MakeFocus(true);
	DocumentChanged();
}


void
CanvasView::FinishTextEditing()
{
	if (fTextEditor == NULL)
		return;
	BString text = fTextEditor->Text();
	fTextEditor->RemoveSelf();
	delete fTextEditor;
	fTextEditor = NULL;
	int32 id = fEditingId;
	fEditingId = -1;
	MakeFocus(true);

	Element* e = fDocument->FindElement(id);
	if (e != NULL) {
		fBefore = fEditBefore;
		if (text.IsEmpty() && e->type == psnip::kText) {
			// an empty text box is dropped
			fDocument->RemoveElements(std::vector<int32_t>(1, id));
			_Commit("Delete");
			_Notify(kMsgEditorSelectionChanged);
		} else {
			e->text = text.String();
			_Commit("Edit text");
		}
	}
	DocumentChanged();
}


// #pragma mark - keyboard


void
CanvasView::KeyDown(const char* bytes, int32 numBytes)
{
	if (numBytes != 1) {
		BView::KeyDown(bytes, numBytes);
		return;
	}
	uint32 mods = modifiers();
	float step = (mods & B_SHIFT_KEY) != 0 ? 10 : 1;
	switch (bytes[0]) {
		case B_DELETE:
		case B_BACKSPACE:
			DeleteSelection();
			return;
		case B_LEFT_ARROW:
			Nudge(-step, 0);
			return;
		case B_RIGHT_ARROW:
			Nudge(step, 0);
			return;
		case B_UP_ARROW:
			Nudge(0, -step);
			return;
		case B_DOWN_ARROW:
			Nudge(0, step);
			return;
		case B_ESCAPE:
			if (fTool == kToolCrop && fHasCrop)
				CancelCrop();
			else if (fTool != kToolSelect)
				_Notify(kMsgEditorToolDone);
			else if (!fDocument->Selection().empty()) {
				fDocument->ClearSelection();
				_Notify(kMsgEditorSelectionChanged);
				Invalidate();
			}
			return;
		case B_ENTER:
			if (fTool == kToolCrop && fHasCrop)
				ApplyCrop();
			else if (fDocument->Selection().size() == 1)
				BeginTextEditing(fDocument->Selection()[0]);
			return;
		case B_HOME:
		case B_END:
		case B_PAGE_UP:
		case B_PAGE_DOWN:
		{
			BMessage arrange(kMsgEditorArrange);
			arrange.AddInt32("how", bytes[0] == B_HOME ? 0
				: bytes[0] == B_PAGE_UP ? 1 : bytes[0] == B_PAGE_DOWN ? 2 : 3);
			Window()->PostMessage(&arrange);
			return;
		}
	}
	if ((mods & (B_COMMAND_KEY | B_CONTROL_KEY | B_OPTION_KEY)) == 0) {
		// one-key tools, as in Greenshot
		static const struct { char key; int32 tool; } kKeys[] = {
			{ 'r', kToolRectangle }, { 'e', kToolEllipse },
			{ 'l', kToolLine }, { 'a', kToolArrow }, { 'f', kToolFreehand },
			{ 't', kToolText }, { 's', kToolBubble }, { 'i', kToolCounter },
			{ 'h', kToolHighlight }, { 'o', kToolObfuscate },
			{ 'c', kToolCrop }
		};
		char key = tolower(bytes[0]);
		for (const auto& entry : kKeys) {
			if (entry.key == key) {
				BMessage message(kMsgEditorTool);
				message.AddInt32("tool", entry.tool);
				Window()->PostMessage(&message);
				return;
			}
		}
	}
	BView::KeyDown(bytes, numBytes);
}


void
CanvasView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgFinishText:
			FinishTextEditing();
			break;
		case B_MOUSE_WHEEL_CHANGED:
		{
			if ((modifiers() & B_COMMAND_KEY) == 0) {
				BView::MessageReceived(message);
				break;
			}
			float delta;
			if (message->FindFloat("be:wheel_delta_y", &delta) == B_OK
				&& delta != 0)
				SetZoom(delta < 0 ? fZoom * 1.25f : fZoom / 1.25f);
			break;
		}
		case B_SIMPLE_DATA:
		case B_MIME_DATA:
			// dropped files open in an editor of their own
			Window()->PostMessage(message);
			break;
		default:
			BView::MessageReceived(message);
	}
}
