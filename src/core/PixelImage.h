/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_PIXEL_IMAGE_H
#define POWERSNIP_PIXEL_IMAGE_H


#include <stdint.h>
#include <vector>

#include "FloatGeometry.h"


namespace psnip {


/*!	Pixels are 0xAARRGGBB in a uint32, which is the memory layout of
	B_RGBA32 on little-endian machines, so a BBitmap's bits can be wrapped
	in a PixelBuffer directly.
*/
static inline uint8_t ChannelA(uint32_t c) { return c >> 24; }
static inline uint8_t ChannelR(uint32_t c) { return (c >> 16) & 0xff; }
static inline uint8_t ChannelG(uint32_t c) { return (c >> 8) & 0xff; }
static inline uint8_t ChannelB(uint32_t c) { return c & 0xff; }
static inline uint32_t
MakeColor(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 255)
{
	return (a << 24) | (r << 16) | (g << 8) | b;
}


//! A view on pixels owned by someone else (an PixelImage or a BBitmap).
struct PixelBuffer {
	uint32_t*	bits;
	int			width;
	int			height;
	int			stride;		// in pixels

	uint32_t* Row(int y) const { return bits + (size_t)y * stride; }
	uint32_t& At(int x, int y) const { return Row(y)[x]; }
};


class PixelImage {
public:
							PixelImage() : fWidth(0), fHeight(0) {}
							PixelImage(int width, int height,
								uint32_t fill = 0xffffffff);

			int				Width() const { return fWidth; }
			int				Height() const { return fHeight; }
			bool			IsEmpty() const
								{ return fWidth <= 0 || fHeight <= 0; }
			uint32_t		Pixel(int x, int y) const
								{ return fPixels[(size_t)y * fWidth + x]; }
			void			SetPixel(int x, int y, uint32_t c)
								{ fPixels[(size_t)y * fWidth + x] = c; }
			uint32_t*		Bits() { return fPixels.data(); }
			const uint32_t*	Bits() const { return fPixels.data(); }
			PixelBuffer		Buffer();

			bool			operator==(const PixelImage& o) const;

private:
			int				fWidth;
			int				fHeight;
			std::vector<uint32_t> fPixels;
};


//	Whole-image transforms: each returns a new image.
PixelImage	CropImage(const PixelImage& source, int x, int y, int width, int height);
PixelImage	RotateImage(const PixelImage& source, bool clockwise);
PixelImage	FlipImage(const PixelImage& source, bool horizontal);
PixelImage	ResizeImage(const PixelImage& source, int width, int height);
//!	Cuts rows [from, to) (horizontal) or columns [from, to) out and joins
//	the rest.
PixelImage	RemoveStrip(const PixelImage& source, bool horizontal, int from, int to);
PixelImage	AddBorder(const PixelImage& source, int width, uint32_t color);
//!	Puts the image on a larger transparent canvas with a soft shadow at
//	(offset, offset). The image ends up at (margin, margin).
PixelImage	AddDropShadow(const PixelImage& source, int size, int offset, int* margin);
//!	Tears the selected edges (bit 0 top, 1 right, 2 bottom, 3 left) into
//	transparent teeth of \a toothHeight with a horizontal pitch of
//	\a toothWidth. Deterministic for a given seed.
PixelImage	TornEdge(const PixelImage& source, int toothHeight, int toothWidth,
			int sides, uint32_t seed = 1);
//!	The smallest rectangle (inclusive pixel bounds) holding everything that
//	differs from the top-left pixel's colour by more than \a tolerance.
//	Returns false when the whole image is that colour.
bool	AutoCropBounds(const PixelImage& source, int tolerance, int* left,
			int* top, int* right, int* bottom);

//	In-place effects on a buffer, restricted to a rectangle (clipped).
void	Grayscale(const PixelBuffer& buffer);
void	Invert(const PixelBuffer& buffer);
void	Pixelate(const PixelBuffer& buffer, const Rect& area, int cellSize);
//!	Three separable box passes of \a radius, which come close to a
//	Gaussian at O(1) per pixel.
void	BoxBlur(const PixelBuffer& buffer, const Rect& area, int radius);
//!	Multiplies the area with \a color, like a text highlighter.
void	HighlightMultiply(const PixelBuffer& buffer, const Rect& area,
			uint32_t color);
//!	Scales everything outside \a area to \a brightness percent.
void	DimOutside(const PixelBuffer& buffer, const Rect& area,
			int brightness);
//!	Greenshot's area highlight: everything outside \a area blurred by
//	\a blurRadius (0: not blurred) and dimmed to \a brightness percent.
void	HighlightArea(const PixelBuffer& buffer, const Rect& area,
			int brightness, int blurRadius);
void	GrayscaleOutside(const PixelBuffer& buffer, const Rect& area);
//!	Enlarges the centre of \a area by \a factor to fill the area.
void	Magnify(const PixelBuffer& buffer, const Rect& area, int factor);


}	// namespace psnip


#endif	// POWERSNIP_PIXEL_IMAGE_H
