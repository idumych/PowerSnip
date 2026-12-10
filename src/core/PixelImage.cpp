/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "PixelImage.h"

#include <string.h>


namespace psnip {


PixelImage::PixelImage(int width, int height, uint32_t fill)
	:
	fWidth(width > 0 ? width : 0),
	fHeight(height > 0 ? height : 0),
	fPixels((size_t)fWidth * fHeight, fill)
{
}


PixelBuffer
PixelImage::Buffer()
{
	PixelBuffer buffer = { fPixels.data(), fWidth, fHeight, fWidth };
	return buffer;
}


bool
PixelImage::operator==(const PixelImage& o) const
{
	return fWidth == o.fWidth && fHeight == o.fHeight
		&& fPixels == o.fPixels;
}


// #pragma mark - helpers


//! Clips \a area to the buffer; the result is [x0, x1) x [y0, y1).
static bool
ClipArea(const PixelBuffer& buffer, const Rect& area, int& x0, int& y0,
	int& x1, int& y1)
{
	x0 = std::max(0, (int)std::floor(area.left));
	y0 = std::max(0, (int)std::floor(area.top));
	x1 = std::min(buffer.width, (int)std::ceil(area.right));
	y1 = std::min(buffer.height, (int)std::ceil(area.bottom));
	return x0 < x1 && y0 < y1;
}


static inline uint32_t
GrayOf(uint32_t c)
{
	uint32_t y = (ChannelR(c) * 77 + ChannelG(c) * 150 + ChannelB(c) * 29)
		>> 8;
	return MakeColor(y, y, y, ChannelA(c));
}


static inline uint32_t
Blend(uint32_t under, uint32_t over)
{
	uint32_t a = ChannelA(over);
	if (a == 255)
		return over;
	if (a == 0)
		return under;
	uint32_t underAlpha = ChannelA(under);
	// source over, straight alpha
	uint32_t outAlpha = a + underAlpha * (255 - a) / 255;
	if (outAlpha == 0)
		return 0;
	auto mix = [&](uint32_t o, uint32_t u) {
		return (o * a + u * underAlpha * (255 - a) / 255) / outAlpha;
	};
	return MakeColor(mix(ChannelR(over), ChannelR(under)),
		mix(ChannelG(over), ChannelG(under)),
		mix(ChannelB(over), ChannelB(under)), outAlpha);
}


// #pragma mark - transforms


PixelImage
CropImage(const PixelImage& source, int x, int y, int width, int height)
{
	if (x < 0) {
		width += x;
		x = 0;
	}
	if (y < 0) {
		height += y;
		y = 0;
	}
	width = std::min(width, source.Width() - x);
	height = std::min(height, source.Height() - y);
	if (width <= 0 || height <= 0)
		return PixelImage();
	PixelImage result(width, height);
	for (int row = 0; row < height; row++) {
		memcpy(result.Bits() + (size_t)row * width,
			source.Bits() + (size_t)(y + row) * source.Width() + x,
			width * sizeof(uint32_t));
	}
	return result;
}


PixelImage
RotateImage(const PixelImage& source, bool clockwise)
{
	int w = source.Width();
	int h = source.Height();
	PixelImage result(h, w);
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			if (clockwise)
				result.SetPixel(h - 1 - y, x, source.Pixel(x, y));
			else
				result.SetPixel(y, w - 1 - x, source.Pixel(x, y));
		}
	}
	return result;
}


PixelImage
FlipImage(const PixelImage& source, bool horizontal)
{
	int w = source.Width();
	int h = source.Height();
	PixelImage result(w, h);
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			if (horizontal)
				result.SetPixel(w - 1 - x, y, source.Pixel(x, y));
			else
				result.SetPixel(x, h - 1 - y, source.Pixel(x, y));
		}
	}
	return result;
}


PixelImage
ResizeImage(const PixelImage& source, int width, int height)
{
	if (width <= 0 || height <= 0 || source.IsEmpty())
		return PixelImage();
	PixelImage result(width, height);
	int sw = source.Width();
	int sh = source.Height();
	float sx = (float)sw / width;
	float sy = (float)sh / height;
	bool shrinking = sx > 1 || sy > 1;
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			if (shrinking) {
				// area average
				int x0 = (int)(x * sx);
				int y0 = (int)(y * sy);
				int x1 = std::min(sw, std::max(x0 + 1,
					(int)std::ceil((x + 1) * sx)));
				int y1 = std::min(sh, std::max(y0 + 1,
					(int)std::ceil((y + 1) * sy)));
				uint32_t a = 0, r = 0, g = 0, b = 0, n = 0;
				for (int yy = y0; yy < y1; yy++) {
					for (int xx = x0; xx < x1; xx++) {
						uint32_t c = source.Pixel(xx, yy);
						a += ChannelA(c);
						r += ChannelR(c);
						g += ChannelG(c);
						b += ChannelB(c);
						n++;
					}
				}
				result.SetPixel(x, y, MakeColor(r / n, g / n, b / n, a / n));
				continue;
			}
			// bilinear
			float cx = std::max(0.0f, (x + 0.5f) * sx - 0.5f);
			float cy = std::max(0.0f, (y + 0.5f) * sy - 0.5f);
			int x0 = std::min((int)cx, sw - 1);
			int y0 = std::min((int)cy, sh - 1);
			int x1 = std::min(x0 + 1, sw - 1);
			int y1 = std::min(y0 + 1, sh - 1);
			float tx = cx - x0;
			float ty = cy - y0;
			uint32_t c00 = source.Pixel(x0, y0);
			uint32_t c10 = source.Pixel(x1, y0);
			uint32_t c01 = source.Pixel(x0, y1);
			uint32_t c11 = source.Pixel(x1, y1);
			auto lerp = [&](int shift) {
				float v00 = (c00 >> shift) & 0xff;
				float v10 = (c10 >> shift) & 0xff;
				float v01 = (c01 >> shift) & 0xff;
				float v11 = (c11 >> shift) & 0xff;
				float upper = v00 + (v10 - v00) * tx;
				float lower = v01 + (v11 - v01) * tx;
				return (uint32_t)(upper + (lower - upper) * ty + 0.5f);
			};
			result.SetPixel(x, y,
				MakeColor(lerp(16), lerp(8), lerp(0), lerp(24)));
		}
	}
	return result;
}


PixelImage
RemoveStrip(const PixelImage& source, bool horizontal, int from, int to)
{
	if (from > to)
		std::swap(from, to);
	int w = source.Width();
	int h = source.Height();
	int limit = horizontal ? h : w;
	from = std::max(0, std::min(from, limit));
	to = std::max(0, std::min(to, limit));
	int cut = to - from;
	if (cut <= 0 || cut >= limit)
		return source;
	PixelImage result(horizontal ? w : w - cut, horizontal ? h - cut : h);
	for (int y = 0; y < result.Height(); y++) {
		for (int x = 0; x < result.Width(); x++) {
			int sx = x;
			int sy = y;
			if (horizontal && y >= from)
				sy += cut;
			if (!horizontal && x >= from)
				sx += cut;
			result.SetPixel(x, y, source.Pixel(sx, sy));
		}
	}
	return result;
}


PixelImage
AddBorder(const PixelImage& source, int width, uint32_t color)
{
	if (width <= 0)
		return source;
	PixelImage result(source.Width() + 2 * width, source.Height() + 2 * width,
		color);
	for (int y = 0; y < source.Height(); y++) {
		memcpy(result.Bits() + (size_t)(y + width) * result.Width() + width,
			source.Bits() + (size_t)y * source.Width(),
			source.Width() * sizeof(uint32_t));
	}
	return result;
}


PixelImage
AddDropShadow(const PixelImage& source, int size, int offset, int* margin)
{
	size = std::max(1, size);
	offset = std::max(0, offset);
	int w = source.Width() + 2 * size + offset;
	int h = source.Height() + 2 * size + offset;
	PixelImage result(w, h, 0x00000000);
	// the shadow: the image's alpha, darkened, at (size + offset), blurred
	for (int y = 0; y < source.Height(); y++) {
		for (int x = 0; x < source.Width(); x++) {
			uint32_t a = ChannelA(source.Pixel(x, y)) * 160 / 255;
			result.SetPixel(x + size + offset, y + size + offset,
				MakeColor(0, 0, 0, a));
		}
	}
	PixelBuffer buffer = result.Buffer();
	BoxBlur(buffer, Rect(0, 0, w, h), std::max(1, size / 2));
	for (int y = 0; y < source.Height(); y++) {
		for (int x = 0; x < source.Width(); x++) {
			uint32_t& dest = buffer.At(x + size, y + size);
			dest = Blend(dest, source.Pixel(x, y));
		}
	}
	if (margin != NULL)
		*margin = size;
	return result;
}


static uint32_t
NextRandom(uint32_t& state)
{
	// xorshift32
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}


static std::vector<int>
ToothProfile(int length, int toothHeight, int toothWidth, uint32_t& state)
{
	std::vector<int> profile(length, 0);
	toothWidth = std::max(2, toothWidth);
	int previous = 0;
	for (int start = 0; start < length; start += toothWidth) {
		int next = (int)(NextRandom(state) % (uint32_t)(toothHeight + 1));
		for (int i = 0; i < toothWidth && start + i < length; i++)
			profile[start + i] = previous + (next - previous) * i / toothWidth;
		previous = next;
	}
	return profile;
}


PixelImage
TornEdge(const PixelImage& source, int toothHeight, int toothWidth, int sides,
	uint32_t seed)
{
	PixelImage result = source;
	int w = result.Width();
	int h = result.Height();
	if (toothHeight <= 0 || w == 0 || h == 0)
		return result;
	uint32_t state = seed != 0 ? seed : 1;
	PixelBuffer buffer = result.Buffer();
	if (sides & 1) {
		std::vector<int> p = ToothProfile(w, toothHeight, toothWidth, state);
		for (int x = 0; x < w; x++)
			for (int y = 0; y < std::min(p[x], h); y++)
				buffer.At(x, y) = 0;
	}
	if (sides & 2) {
		std::vector<int> p = ToothProfile(h, toothHeight, toothWidth, state);
		for (int y = 0; y < h; y++)
			for (int x = std::max(0, w - p[y]); x < w; x++)
				buffer.At(x, y) = 0;
	}
	if (sides & 4) {
		std::vector<int> p = ToothProfile(w, toothHeight, toothWidth, state);
		for (int x = 0; x < w; x++)
			for (int y = std::max(0, h - p[x]); y < h; y++)
				buffer.At(x, y) = 0;
	}
	if (sides & 8) {
		std::vector<int> p = ToothProfile(h, toothHeight, toothWidth, state);
		for (int y = 0; y < h; y++)
			for (int x = 0; x < std::min(p[y], w); x++)
				buffer.At(x, y) = 0;
	}
	return result;
}


bool
AutoCropBounds(const PixelImage& source, int tolerance, int* left, int* top,
	int* right, int* bottom)
{
	if (source.IsEmpty())
		return false;
	uint32_t reference = source.Pixel(0, 0);
	auto differs = [&](uint32_t c) {
		for (int shift = 0; shift < 32; shift += 8) {
			int a = (c >> shift) & 0xff;
			int b = (reference >> shift) & 0xff;
			if (std::abs(a - b) > tolerance)
				return true;
		}
		return false;
	};
	int minX = source.Width();
	int minY = source.Height();
	int maxX = -1;
	int maxY = -1;
	for (int y = 0; y < source.Height(); y++) {
		for (int x = 0; x < source.Width(); x++) {
			if (differs(source.Pixel(x, y))) {
				minX = std::min(minX, x);
				maxX = std::max(maxX, x);
				minY = std::min(minY, y);
				maxY = std::max(maxY, y);
			}
		}
	}
	if (maxX < 0)
		return false;
	*left = minX;
	*top = minY;
	*right = maxX;
	*bottom = maxY;
	return true;
}


// #pragma mark - effects


void
Grayscale(const PixelBuffer& buffer)
{
	for (int y = 0; y < buffer.height; y++) {
		uint32_t* row = buffer.Row(y);
		for (int x = 0; x < buffer.width; x++)
			row[x] = GrayOf(row[x]);
	}
}


void
Invert(const PixelBuffer& buffer)
{
	for (int y = 0; y < buffer.height; y++) {
		uint32_t* row = buffer.Row(y);
		for (int x = 0; x < buffer.width; x++)
			row[x] = (row[x] & 0xff000000) | (~row[x] & 0x00ffffff);
	}
}


void
Pixelate(const PixelBuffer& buffer, const Rect& area, int cellSize)
{
	int x0, y0, x1, y1;
	if (!ClipArea(buffer, area, x0, y0, x1, y1) || cellSize < 2)
		return;
	for (int cy = y0; cy < y1; cy += cellSize) {
		int cy1 = std::min(cy + cellSize, y1);
		for (int cx = x0; cx < x1; cx += cellSize) {
			int cx1 = std::min(cx + cellSize, x1);
			uint32_t a = 0, r = 0, g = 0, b = 0, n = 0;
			for (int y = cy; y < cy1; y++) {
				for (int x = cx; x < cx1; x++) {
					uint32_t c = buffer.At(x, y);
					a += ChannelA(c);
					r += ChannelR(c);
					g += ChannelG(c);
					b += ChannelB(c);
					n++;
				}
			}
			uint32_t average = MakeColor(r / n, g / n, b / n, a / n);
			for (int y = cy; y < cy1; y++)
				for (int x = cx; x < cx1; x++)
					buffer.At(x, y) = average;
		}
	}
}


//! One box pass over \a count pixels spaced \a step apart.
static void
BoxPass(uint32_t* first, int count, int step, int radius,
	std::vector<uint32_t>& scratch)
{
	scratch.resize(count);
	for (int i = 0; i < count; i++)
		scratch[i] = first[(size_t)i * step];
	int window = 2 * radius + 1;
	int sum[4] = { 0, 0, 0, 0 };
	auto add = [&](uint32_t c, int sign) {
		sum[0] += sign * (int)ChannelA(c);
		sum[1] += sign * (int)ChannelR(c);
		sum[2] += sign * (int)ChannelG(c);
		sum[3] += sign * (int)ChannelB(c);
	};
	auto sample = [&](int i) {
		return scratch[std::max(0, std::min(count - 1, i))];
	};
	for (int i = -radius; i <= radius; i++)
		add(sample(i), 1);
	for (int i = 0; i < count; i++) {
		first[(size_t)i * step] = MakeColor(sum[1] / window, sum[2] / window,
			sum[3] / window, sum[0] / window);
		add(sample(i + radius + 1), 1);
		add(sample(i - radius), -1);
	}
}


void
BoxBlur(const PixelBuffer& buffer, const Rect& area, int radius)
{
	int x0, y0, x1, y1;
	if (!ClipArea(buffer, area, x0, y0, x1, y1) || radius < 1)
		return;
	std::vector<uint32_t> scratch;
	for (int pass = 0; pass < 3; pass++) {
		for (int y = y0; y < y1; y++)
			BoxPass(&buffer.At(x0, y), x1 - x0, 1, radius, scratch);
		for (int x = x0; x < x1; x++)
			BoxPass(&buffer.At(x, y0), y1 - y0, buffer.stride, radius, scratch);
	}
}


void
HighlightMultiply(const PixelBuffer& buffer, const Rect& area, uint32_t color)
{
	int x0, y0, x1, y1;
	if (!ClipArea(buffer, area, x0, y0, x1, y1))
		return;
	uint32_t r = ChannelR(color);
	uint32_t g = ChannelG(color);
	uint32_t b = ChannelB(color);
	for (int y = y0; y < y1; y++) {
		for (int x = x0; x < x1; x++) {
			uint32_t& c = buffer.At(x, y);
			c = MakeColor(ChannelR(c) * r / 255, ChannelG(c) * g / 255,
				ChannelB(c) * b / 255, ChannelA(c));
		}
	}
}


void
DimOutside(const PixelBuffer& buffer, const Rect& area, int brightness)
{
	int x0, y0, x1, y1;
	bool inside = ClipArea(buffer, area, x0, y0, x1, y1);
	brightness = std::max(0, std::min(100, brightness));
	for (int y = 0; y < buffer.height; y++) {
		uint32_t* row = buffer.Row(y);
		for (int x = 0; x < buffer.width; x++) {
			if (inside && x >= x0 && x < x1 && y >= y0 && y < y1)
				continue;
			uint32_t c = row[x];
			row[x] = MakeColor(ChannelR(c) * brightness / 100,
				ChannelG(c) * brightness / 100,
				ChannelB(c) * brightness / 100, ChannelA(c));
		}
	}
}


void
HighlightArea(const PixelBuffer& buffer, const Rect& area, int brightness,
	int blurRadius)
{
	int x0, y0, x1, y1;
	bool inside = ClipArea(buffer, area, x0, y0, x1, y1);
	std::vector<uint32_t> kept;
	if (inside) {
		for (int y = y0; y < y1; y++)
			kept.insert(kept.end(), &buffer.At(x0, y), &buffer.At(x0, y) + (x1 - x0));
	}
	if (blurRadius > 0) {
		BoxBlur(buffer, Rect(0, 0, buffer.width, buffer.height),
			blurRadius);
	}
	DimOutside(buffer, area, brightness);
	if (inside) {
		size_t i = 0;
		for (int y = y0; y < y1; y++, i += x1 - x0)
			memcpy(&buffer.At(x0, y), &kept[i], (x1 - x0) * sizeof(uint32_t));
	}
}


void
GrayscaleOutside(const PixelBuffer& buffer, const Rect& area)
{
	int x0, y0, x1, y1;
	bool inside = ClipArea(buffer, area, x0, y0, x1, y1);
	for (int y = 0; y < buffer.height; y++) {
		uint32_t* row = buffer.Row(y);
		for (int x = 0; x < buffer.width; x++) {
			if (inside && x >= x0 && x < x1 && y >= y0 && y < y1)
				continue;
			row[x] = GrayOf(row[x]);
		}
	}
}


void
Magnify(const PixelBuffer& buffer, const Rect& area, int factor)
{
	int x0, y0, x1, y1;
	if (!ClipArea(buffer, area, x0, y0, x1, y1) || factor < 2)
		return;
	int w = x1 - x0;
	int h = y1 - y0;
	std::vector<uint32_t> copy((size_t)w * h);
	for (int y = 0; y < h; y++) {
		memcpy(&copy[(size_t)y * w], &buffer.At(x0, y0 + y),
			w * sizeof(uint32_t));
	}
	float cx = w / 2.0f;
	float cy = h / 2.0f;
	for (int y = 0; y < h; y++) {
		int sy = (int)(cy + (y + 0.5f - cy) / factor);
		sy = std::max(0, std::min(h - 1, sy));
		for (int x = 0; x < w; x++) {
			int sx = (int)(cx + (x + 0.5f - cx) / factor);
			sx = std::max(0, std::min(w - 1, sx));
			buffer.At(x0 + x, y0 + y) = copy[(size_t)sy * w + sx];
		}
	}
}


}	// namespace psnip
