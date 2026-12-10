/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "RegionWindow.h"

#include <Bitmap.h>
#include <Cursor.h>
#include <Region.h>
#include <Screen.h>
#include <String.h>
#include <View.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "Geometry.h"
#include "Protocol.h"

using psnip::IntPoint;
using psnip::IntRect;


namespace {

const rgb_color kAccent = {255, 150, 36, 255};		// the icon's orange
const rgb_color kHoverColor = {86, 160, 236, 255};	// the icon's blue
const rgb_color kDim = {0, 0, 0, 110};
const rgb_color kLabelBack = {24, 28, 36, 220};
const rgb_color kLabelText = {255, 255, 255, 255};

const int32 kLoupePixels = 15;		// source pixels across, odd
const int32 kLoupeZoom = 8;
const int32 kLoupeSize = kLoupePixels * kLoupeZoom;
const int32 kLoupeGap = 24;
const float kLoupeTextHeight = 18;
const int32 kDragThreshold = 3;


BRect
ToBRect(const IntRect& r)
{
	return BRect(r.left, r.top, r.right, r.bottom);
}


IntRect
ToIntRect(BRect r)
{
	return IntRect((int32)floorf(r.left), (int32)floorf(r.top),
		(int32)floorf(r.right), (int32)floorf(r.bottom));
}


// What is on screen, apart from the picture. The view redraws only what
// differs between two of these.
struct State {
	IntPoint pointer;
	IntRect selection;		// valid while selecting
	IntRect hover;			// the window under the pointer, if any
	bool magnifier = true;
	bool selecting = false;
};


class RegionView : public BView {
public:
	RegionView(BRect frame, const BBitmap* screen,
		const std::vector<WindowEntry>& windows, bool showMagnifier,
		bool windowBorder);
	virtual ~RegionView();

	void AttachedToWindow() override;
	void Draw(BRect updateRect) override;
	void MouseDown(BPoint where) override;
	void MouseMoved(BPoint where, uint32 transit,
		const BMessage* dragMessage) override;
	void MouseUp(BPoint where) override;
	void KeyDown(const char* bytes, int32 numBytes) override;

private:
	void _SetState(const State& state);
	State _StateAt(IntPoint pointer, bool selecting) const;
	BRegion _Decorations(const State& state) const;
	BRect _LoupeFrame(const State& state) const;
	BRect _LabelFrame(const State& state, BString* text) const;
	void _Compose(BView* view, BRect area);
	void _DrawLoupe(BView* view, const State& state);
	void _Confirm();
	void _TakeHover();

	const BBitmap* fScreen;
	BBitmap* fBuffer;		// offscreen composition, no flicker
	BView* fBufferView;
	std::vector<psnip::WindowBox> fWindows;
	std::vector<int32> fTokens;
	IntRect fBounds;
	State fState;
	IntPoint fAnchor;
	bool fButtonDown = false;
	bool fKeyboardAnchor = false;	// Enter started a selection
	IntPoint fDownPoint;
	BFont fFont;
};


RegionView::RegionView(BRect frame, const BBitmap* screen,
	const std::vector<WindowEntry>& windows, bool showMagnifier,
	bool windowBorder)
	:
	BView(frame, "region", B_FOLLOW_ALL, B_WILL_DRAW),
	fScreen(screen),
	fBuffer(NULL),
	fBufferView(NULL)
{
	fBounds = ToIntRect(screen->Bounds());
	for (const WindowEntry& window : windows) {
		psnip::WindowBox box;
		box.token = window.token;
		box.frame = ToIntRect(windowBorder ? window.DecoratedFrame()
			: window.frame).Intersect(fBounds);
		if (box.frame.IsValid())
			fWindows.push_back(box);
	}
	fState.magnifier = showMagnifier;
	SetViewColor(B_TRANSPARENT_COLOR);

	fBuffer = new BBitmap(screen->Bounds(), B_RGB32, true);
	if (fBuffer->IsValid()) {
		fBufferView = new BView(screen->Bounds(), "buffer", 0, 0);
		fBuffer->AddChild(fBufferView);
	} else {
		delete fBuffer;
		fBuffer = NULL;
	}
	fFont = *be_plain_font;
	fFont.SetSize(12);
}


RegionView::~RegionView()
{
	delete fBuffer;
}


void
RegionView::AttachedToWindow()
{
	BCursor cross(B_CURSOR_ID_CROSS_HAIR);
	SetViewCursor(&cross);
	MakeFocus(true);
	BPoint where;
	uint32 buttons;
	GetMouse(&where, &buttons, false);
	fState = _StateAt(IntPoint{(int32)where.x, (int32)where.y}, false);
}


State
RegionView::_StateAt(IntPoint pointer, bool selecting) const
{
	State state = fState;
	state.selecting = selecting;
	state.pointer = psnip::ClampPoint(pointer, fBounds);
	if (state.selecting) {
		state.selection = psnip::RectFromCorners(fAnchor, state.pointer);
		state.hover = IntRect();
	} else {
		state.selection = IntRect();
		int32 index = psnip::WindowAt(fWindows, state.pointer.x,
			state.pointer.y);
		state.hover = index >= 0 ? fWindows[index].frame : IntRect();
	}
	return state;
}


BRect
RegionView::_LoupeFrame(const State& state) const
{
	if (!state.magnifier)
		return BRect();
	IntRect avoid = state.selecting ? state.selection : IntRect();
	IntPoint corner = psnip::PlaceLoupe(state.pointer, kLoupeSize
		+ (int32)kLoupeTextHeight, kLoupeGap, fBounds, avoid);
	return BRect(corner.x, corner.y, corner.x + kLoupeSize - 1,
		corner.y + kLoupeSize - 1 + kLoupeTextHeight);
}


BRect
RegionView::_LabelFrame(const State& state, BString* text) const
{
	IntRect r = state.selecting ? state.selection : state.hover;
	if (!r.IsValid())
		return BRect();
	BString label;
	label << r.Width() << " × " << r.Height();
	float width = fFont.StringWidth(label.String()) + 12;
	float height = 18;
	BRect frame(r.left, r.top - height - 3, r.left + width, r.top - 3);
	if (frame.top < fBounds.top)
		frame.OffsetTo(r.left + 3, r.top + 3);
	if (frame.right > fBounds.right)
		frame.OffsetBy(fBounds.right - frame.right, 0);
	if (text != NULL)
		*text = label;
	return frame;
}


BRegion
RegionView::_Decorations(const State& state) const
{
	BRegion region;
	IntRect r = state.selecting ? state.selection : state.hover;
	if (r.IsValid())
		region.Include(ToBRect(r).InsetByCopy(-2, -2));
	region.Include(_LabelFrame(state, NULL).InsetByCopy(-1, -1));
	region.Include(_LoupeFrame(state).InsetByCopy(-2, -2));
	if (!state.selecting) {
		// crosshair lines through the pointer
		region.Include(BRect(fBounds.left, state.pointer.y, fBounds.right,
			state.pointer.y));
		region.Include(BRect(state.pointer.x, fBounds.top, state.pointer.x,
			fBounds.bottom));
	}
	return region;
}


void
RegionView::_SetState(const State& state)
{
	BRegion dirty = _Decorations(fState);
	IntRect oldArea = fState.selecting ? fState.selection : fState.hover;
	IntRect newArea = state.selecting ? state.selection : state.hover;
	if (oldArea != newArea) {
		// the dimmed part changes inside both areas
		if (oldArea.IsValid())
			dirty.Include(ToBRect(oldArea));
		if (newArea.IsValid())
			dirty.Include(ToBRect(newArea));
		if (oldArea.IsValid() != newArea.IsValid())
			dirty.Include(Bounds());
	}
	if (fState.magnifier != state.magnifier)
		dirty.Include(Bounds());
	BRegion decorations = _Decorations(state);
	dirty.Include(&decorations);
	fState = state;
	for (int32 i = 0; i < dirty.CountRects(); i++)
		Invalidate(dirty.RectAt(i));
}


void
RegionView::_Compose(BView* view, BRect area)
{
	view->PushState();
	BRegion clip(area);
	view->ConstrainClippingRegion(&clip);
	view->SetDrawingMode(B_OP_COPY);
	view->DrawBitmap(fScreen, area, area);

	// dim everything but the selection or the hovered window
	IntRect clear = fState.selecting ? fState.selection : fState.hover;
	BRegion dim(area);
	if (clear.IsValid())
		dim.Exclude(ToBRect(clear));
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	view->SetHighColor(kDim);
	view->FillRegion(&dim);

	if (clear.IsValid()) {
		BRect frame = ToBRect(clear);
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(fState.selecting ? kAccent : kHoverColor);
		view->StrokeRect(frame);
		if (!fState.selecting)
			view->StrokeRect(frame.InsetByCopy(1, 1));
	}

	if (!fState.selecting) {
		// dotted crosshair across the screen
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(255, 255, 255);
		view->SetLowColor(0, 0, 0);
		pattern dots = {{0xcc, 0xcc, 0x33, 0x33, 0xcc, 0xcc, 0x33, 0x33}};
		view->StrokeLine(BPoint(fBounds.left, fState.pointer.y),
			BPoint(fBounds.right, fState.pointer.y), dots);
		view->StrokeLine(BPoint(fState.pointer.x, fBounds.top),
			BPoint(fState.pointer.x, fBounds.bottom), dots);
	}

	BString label;
	BRect labelFrame = _LabelFrame(fState, &label);
	if (labelFrame.IsValid() && labelFrame.Intersects(area)) {
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetHighColor(kLabelBack);
		view->FillRoundRect(labelFrame, 3, 3);
		view->SetHighColor(kLabelText);
		view->SetFont(&fFont);
		font_height fh;
		fFont.GetHeight(&fh);
		view->DrawString(label.String(), BPoint(labelFrame.left + 6,
			labelFrame.top + (labelFrame.Height() + fh.ascent - fh.descent)
				/ 2));
	}

	if (_LoupeFrame(fState).Intersects(area))
		_DrawLoupe(view, fState);
	view->PopState();
}


void
RegionView::_DrawLoupe(BView* view, const State& state)
{
	BRect frame = _LoupeFrame(state);
	BRect zoom(frame.left, frame.top, frame.left + kLoupeSize - 1,
		frame.top + kLoupeSize - 1);
	int32 half = kLoupePixels / 2;
	BRect source(state.pointer.x - half, state.pointer.y - half,
		state.pointer.x + half, state.pointer.y + half);

	view->SetDrawingMode(B_OP_COPY);
	view->SetHighColor(0, 0, 0);
	view->FillRect(zoom);
	// the part of the source inside the screen, scaled 1:kLoupeZoom
	BRect visible = source & fScreen->Bounds();
	if (visible.IsValid()) {
		BRect target(
			zoom.left + (visible.left - source.left) * kLoupeZoom,
			zoom.top + (visible.top - source.top) * kLoupeZoom,
			zoom.left + (visible.right - source.left + 1) * kLoupeZoom - 1,
			zoom.top + (visible.bottom - source.top + 1) * kLoupeZoom - 1);
		view->DrawBitmap(fScreen, visible, target);
	}
	// pixel grid
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(0, 0, 0, 60);
	for (int32 i = 1; i < kLoupePixels; i++) {
		float x = zoom.left + i * kLoupeZoom;
		float y = zoom.top + i * kLoupeZoom;
		view->StrokeLine(BPoint(x, zoom.top), BPoint(x, zoom.bottom));
		view->StrokeLine(BPoint(zoom.left, y), BPoint(zoom.right, y));
	}
	// the pixel under the pointer
	BRect center(zoom.left + half * kLoupeZoom, zoom.top + half * kLoupeZoom,
		zoom.left + (half + 1) * kLoupeZoom, zoom.top + (half + 1) * kLoupeZoom);
	view->SetDrawingMode(B_OP_COPY);
	view->SetHighColor(0, 0, 0);
	view->StrokeRect(center);
	view->SetHighColor(255, 255, 255);
	view->StrokeRect(center.InsetByCopy(1, 1));

	// coordinates below
	BRect text(frame.left, zoom.bottom + 1, frame.right, frame.bottom);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(kLabelBack);
	view->FillRect(text);
	BString coords;
	coords << state.pointer.x << ", " << state.pointer.y;
	view->SetFont(&fFont);
	view->SetHighColor(kLabelText);
	font_height fh;
	fFont.GetHeight(&fh);
	view->DrawString(coords.String(), BPoint(text.left + (text.Width()
		- fFont.StringWidth(coords.String())) / 2,
		text.top + (text.Height() + fh.ascent - fh.descent) / 2));

	view->SetDrawingMode(B_OP_COPY);
	view->SetHighColor(kAccent);
	view->StrokeRect(frame.InsetByCopy(-1, -1));
	view->SetHighColor(0, 0, 0);
	view->StrokeRect(frame.InsetByCopy(-2, -2));
}


void
RegionView::Draw(BRect updateRect)
{
	updateRect = updateRect & Bounds();
	if (fBuffer != NULL && fBuffer->Lock()) {
		_Compose(fBufferView, updateRect);
		fBufferView->Sync();
		fBuffer->Unlock();
		SetDrawingMode(B_OP_COPY);
		DrawBitmap(fBuffer, updateRect, updateRect);
	} else
		_Compose(this, updateRect);
}


void
RegionView::MouseDown(BPoint where)
{
	uint32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", (int32*)&buttons);
	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		static_cast<RegionWindow*>(Window())->Cancel();
		return;
	}
	SetMouseEventMask(B_POINTER_EVENTS,
		B_LOCK_WINDOW_FOCUS | B_NO_POINTER_HISTORY);
	fButtonDown = true;
	fDownPoint = IntPoint{(int32)where.x, (int32)where.y};
	if (!fKeyboardAnchor)
		fAnchor = psnip::ClampPoint(fDownPoint, fBounds);
}


void
RegionView::MouseMoved(BPoint where, uint32, const BMessage*)
{
	IntPoint p{(int32)where.x, (int32)where.y};
	bool selecting = fState.selecting;
	if (fButtonDown && !selecting
		&& (abs(p.x - fDownPoint.x) >= kDragThreshold
			|| abs(p.y - fDownPoint.y) >= kDragThreshold))
		selecting = true;
	_SetState(_StateAt(p, selecting));
}


void
RegionView::MouseUp(BPoint where)
{
	if (!fButtonDown)
		return;
	fButtonDown = false;
	_SetState(_StateAt(IntPoint{(int32)where.x, (int32)where.y},
		fState.selecting));
	if (fState.selecting)
		_Confirm();
	else
		_TakeHover();
}


void
RegionView::_Confirm()
{
	RegionWindow* window = static_cast<RegionWindow*>(Window());
	if (fState.selecting && fState.selection.IsValid())
		window->Finish(ToBRect(fState.selection), -1);
	else
		_TakeHover();
}


void
RegionView::_TakeHover()
{
	int32 index = psnip::WindowAt(fWindows, fState.pointer.x,
		fState.pointer.y);
	if (index < 0)
		return;
		// a click on the bare desktop captures nothing; try again
	static_cast<RegionWindow*>(Window())->Finish(
		ToBRect(fWindows[index].frame), fWindows[index].token);
}


void
RegionView::KeyDown(const char* bytes, int32 numBytes)
{
	int32 modifiers = 0;
	Window()->CurrentMessage()->FindInt32("modifiers", &modifiers);
	int32 step = (modifiers & B_CONTROL_KEY) != 0 ? 10 : 1;
	IntPoint p = fState.pointer;
	switch (bytes[0]) {
		case B_ESCAPE:
			static_cast<RegionWindow*>(Window())->Cancel();
			return;
		case B_LEFT_ARROW:
			p = psnip::NudgePoint(p, -step, 0, fBounds);
			break;
		case B_RIGHT_ARROW:
			p = psnip::NudgePoint(p, step, 0, fBounds);
			break;
		case B_UP_ARROW:
			p = psnip::NudgePoint(p, 0, -step, fBounds);
			break;
		case B_DOWN_ARROW:
			p = psnip::NudgePoint(p, 0, step, fBounds);
			break;
		case B_ENTER:
			if (!fState.selecting) {
				// start a selection at the pointer; Enter again takes it
				fKeyboardAnchor = true;
				fAnchor = fState.pointer;
				_SetState(_StateAt(p, true));
			} else
				_Confirm();
			return;
		case B_SPACE:
			_Confirm();
			return;
		case 'z':
		case 'Z':
		{
			State state = fState;
			state.magnifier = !state.magnifier;
			_SetState(state);
			return;
		}
		default:
			BView::KeyDown(bytes, numBytes);
			return;
	}
	_SetState(_StateAt(p, fState.selecting));
}

}	// namespace


RegionWindow::RegionWindow(const BBitmap* screen,
	const std::vector<WindowEntry>& windows, bool showMagnifier,
	bool windowBorder, BMessenger target)
	:
	BWindow(screen->Bounds(), "PowerSnip capture", B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_ALL_WINDOW_FEEL,
		B_NOT_MOVABLE | B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_ASYNCHRONOUS_CONTROLS,
		B_ALL_WORKSPACES),
	fTarget(target),
	fDone(false)
{
	AddChild(new RegionView(Bounds(), screen, windows, showMagnifier,
		windowBorder));
}


void
RegionWindow::Show()
{
	BWindow::Show();
	Activate(true);
}


void
RegionWindow::MessageReceived(BMessage* message)
{
	BWindow::MessageReceived(message);
}


void
RegionWindow::Finish(BRect frame, int32 token)
{
	if (fDone)
		return;
	fDone = true;
	BMessage message(kMsgRegionSelected);
	message.AddRect(kFieldFrame, frame);
	if (token >= 0)
		message.AddInt32(kFieldToken, token);
	fTarget.SendMessage(&message);
	Quit();
}


void
RegionWindow::Cancel()
{
	if (fDone)
		return;
	fDone = true;
	BMessage message(kMsgRegionSelected);
	message.AddBool(kFieldCancel, true);
	fTarget.SendMessage(&message);
	Quit();
}
