/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "Settings.h"

#include <algorithm>

#include "FileNamePattern.h"


namespace psnip {


Settings::Settings()
	:
	fileNamePattern(kDefaultFileNamePattern)
{
}


void
Settings::Validate()
{
	if (format < 0 || format >= kFormatCount)
		format = kFormatPNG;
	jpegQuality = std::min(std::max(jpegQuality, (int32_t)1), (int32_t)100);
	delayMs = std::min(std::max(delayMs, (int32_t)0), (int32_t)30000);
	if (afterCapture < 0 || afterCapture >= kAfterCount)
		afterCapture = kAfterAsk;
	if (counter < 1)
		counter = 1;
	if (fileNamePattern.find_first_not_of(" ") == std::string::npos)
		fileNamePattern = kDefaultFileNamePattern;
	if (!lastRegion.IsValid())
		lastRegion = IntRect();
}


const char*
FormatExtension(int32_t format)
{
	switch (format) {
		case kFormatJPEG: return "jpg";
		case kFormatWebP: return "webp";
		case kFormatBMP: return "bmp";
		default: return "png";
	}
}


const char*
FormatMimeType(int32_t format)
{
	switch (format) {
		case kFormatJPEG: return "image/jpeg";
		case kFormatWebP: return "image/webp";
		case kFormatBMP: return "image/bmp";
		default: return "image/png";
	}
}


const char*
FormatName(int32_t format)
{
	switch (format) {
		case kFormatJPEG: return "JPEG";
		case kFormatWebP: return "WebP";
		case kFormatBMP: return "BMP";
		default: return "PNG";
	}
}


}	// namespace psnip
