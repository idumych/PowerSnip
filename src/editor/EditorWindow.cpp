/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

// Stub until the editor lands: shows the capture in a scrolling view so the
// app's "Open in image editor" path can be tested.

#include "EditorWindow.h"

#include <Bitmap.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <ScrollView.h>
#include <View.h>


namespace {

class BitmapView : public BView {
public:
	BitmapView(BBitmap* bitmap)
		:
		BView("bitmap", B_WILL_DRAW),
		fBitmap(bitmap)
	{
		SetExplicitPreferredSize(bitmap->Bounds().Size());
	}

	void Draw(BRect) override
	{
		SetDrawingMode(B_OP_ALPHA);
		DrawBitmap(fBitmap, BPoint(0, 0));
	}

private:
	BBitmap* fBitmap;
};

}


EditorWindow::EditorWindow(BBitmap* capture, const BMessage& captureInfo)
	:
	BWindow(BRect(100, 100, 700, 500), "PowerSnip editor", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS),
	fCapture(capture),
	fCaptureInfo(captureInfo)
{
	BView* view = new BitmapView(fCapture);
	BScrollView* scroller = new BScrollView("scroller", view, 0, true, true);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(scroller);
	CenterOnScreen();
}


EditorWindow::~EditorWindow()
{
	delete fCapture;
}


status_t
EditorWindow::OpenFile(const entry_ref& ref)
{
	return B_UNSUPPORTED;
}


void
EditorWindow::OpenClipboard()
{
}
