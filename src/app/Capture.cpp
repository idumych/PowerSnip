/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "Capture.h"

#include <Application.h>
#include <Bitmap.h>
#include <Screen.h>

#include <math.h>
#include <OS.h>
#include <string.h>


BBitmap*
GrabScreen(bool withPointer)
{
	BScreen screen(B_MAIN_SCREEN_ID);
	if (!screen.IsValid())
		return NULL;
	// Renku's compositing app_server leaves the pointer in the picture even
	// when GetBitmap() is told not to draw it, so hide it for the moment of
	// the grab (long enough for the next composited frame).
	bool hide = !withPointer && be_app != NULL && !be_app->IsCursorHidden();
	if (hide) {
		be_app->HideCursor();
		snooze(60000);
	}
	BBitmap* bitmap = NULL;
	status_t status = screen.GetBitmap(&bitmap, withPointer);
	if (hide)
		be_app->ShowCursor();
	if (status != B_OK || bitmap == NULL) {
		delete bitmap;
		return NULL;
	}
	return bitmap;
}


static BBitmap*
Crop(const BBitmap* source, BRect area, color_space space,
	const BRegion* shape)
{
	if (source == NULL)
		return NULL;
	area.left = floorf(area.left);
	area.top = floorf(area.top);
	area.right = floorf(area.right);
	area.bottom = floorf(area.bottom);
	area = area & source->Bounds();
	if (!area.IsValid())
		return NULL;
	color_space sourceSpace = source->ColorSpace();
	if (sourceSpace != B_RGB32 && sourceSpace != B_RGBA32)
		return NULL;

	BBitmap* result = new BBitmap(area.OffsetToCopy(0, 0), space);
	if (!result->IsValid()) {
		delete result;
		return NULL;
	}
	int32 width = area.IntegerWidth() + 1;
	int32 height = area.IntegerHeight() + 1;
	const uint8* src = (const uint8*)source->Bits();
	uint8* dst = (uint8*)result->Bits();
	int32 srcBpr = source->BytesPerRow();
	int32 dstBpr = result->BytesPerRow();
	for (int32 y = 0; y < height; y++) {
		const uint8* srcRow = src + (int32)(area.top + y) * srcBpr
			+ (int32)area.left * 4;
		uint32* dstRow = (uint32*)(dst + y * dstBpr);
		memcpy(dstRow, srcRow, width * 4);
		for (int32 x = 0; x < width; x++) {
			// B_RGB32's fourth byte is undefined: make it opaque, or clear
			// outside the shape
			uint8* pixel = (uint8*)&dstRow[x];
			bool inside = shape == NULL
				|| shape->Contains(BPoint(area.left + x, area.top + y));
			pixel[3] = inside ? 255 : 0;
			if (!inside)
				pixel[0] = pixel[1] = pixel[2] = 0;
		}
	}
	return result;
}


BBitmap*
CropBitmap(const BBitmap* source, BRect area)
{
	return Crop(source, area, B_RGB32, NULL);
}


BBitmap*
CropBitmapToShape(const BBitmap* source, BRect area, const BRegion& shape)
{
	return Crop(source, area, B_RGBA32, &shape);
}
