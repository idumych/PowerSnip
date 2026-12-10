/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_CAPTURE_H
#define POWERSNIP_CAPTURE_H

// Taking and cutting screen pictures.

#include <Rect.h>
#include <Region.h>

class BBitmap;


// The whole main screen, B_RGB32. NULL on failure. The caller owns it.
BBitmap* GrabScreen(bool withPointer);

// A copy of part of a screen picture (clipped to it), B_RGB32 with opaque
// alpha. NULL if nothing is left.
BBitmap* CropBitmap(const BBitmap* source, BRect area);

// Like CropBitmap, B_RGBA32, with the pixels outside shape made fully
// transparent (a window with its tab, whose corners beside the tab show
// the desktop otherwise).
BBitmap* CropBitmapToShape(const BBitmap* source, BRect area,
	const BRegion& shape);

#endif	// POWERSNIP_CAPTURE_H
