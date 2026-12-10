/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_RENDERER_H
#define POWERSNIP_RENDERER_H

// Draws a document at 100 %: the base image, then every element in z-order.
// Shapes are drawn with a BView into the bitmap; highlight and obfuscate
// elements work on the pixels drawn so far (psnip effects in PixelImage.h).

#include <Font.h>
#include <SupportDefs.h>

#include "EditorDocument.h"

class BBitmap;
class BView;


namespace Renderer {

//!	A B_RGBA32 bitmap that accepts views, with one view attached.
BBitmap*	CreateCanvas(int32 width, int32 height);

//!	Renders \a document into \a canvas (made by CreateCanvas, same size).
//	The text of element \a hiddenId (being edited in place) is left out.
void		Render(const psnip::EditorDocument& document, BBitmap* canvas,
				int32 hiddenId = -1);

//!	The finished image in a new plain B_RGBA32 bitmap; the caller owns it.
BBitmap*	Flatten(const psnip::EditorDocument& document);

//!	The font of a text, bubble or counter element.
void		ElementFont(const psnip::Element& element, BFont& font);

//!	The text area inside a text or bubble element.
BRect		TextRect(const psnip::Element& element);

//!	Copies the base image into a bitmap of any 32-bit space.
void		CopyImageToBitmap(const psnip::PixelImage& image, BBitmap* bitmap);
//!	The pixels of a B_RGB32/B_RGBA32 bitmap (others are converted).
psnip::PixelImage ImageFromBitmap(const BBitmap* bitmap);

}	// namespace Renderer


#endif	// POWERSNIP_RENDERER_H
