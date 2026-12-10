/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "Settings.h"
#include "FileNamePattern.h"
#include "Test.h"

using namespace psnip;


TEST(settings_defaults)
{
	Settings s;
	CHECK_EQ(s.fileNamePattern, std::string(kDefaultFileNamePattern));
	CHECK_EQ(s.format, (int32_t)kFormatPNG);
	CHECK(s.usePrintKey);
	CHECK(s.showMagnifier);
	CHECK_EQ(s.afterCapture, (int32_t)kAfterAsk);
	CHECK(!s.lastRegion.IsValid());
}


TEST(settings_validate)
{
	Settings s;
	s.format = 17;
	s.jpegQuality = 0;
	s.delayMs = -5;
	s.afterCapture = 99;
	s.counter = 0;
	s.fileNamePattern = "   ";
	s.Validate();
	CHECK_EQ(s.format, (int32_t)kFormatPNG);
	CHECK_EQ(s.jpegQuality, 1);
	CHECK_EQ(s.delayMs, 0);
	CHECK_EQ(s.afterCapture, (int32_t)kAfterAsk);
	CHECK_EQ(s.counter, 1);
	CHECK_EQ(s.fileNamePattern, std::string(kDefaultFileNamePattern));
	s.delayMs = 99999;
	s.jpegQuality = 300;
	s.Validate();
	CHECK_EQ(s.delayMs, 30000);
	CHECK_EQ(s.jpegQuality, 100);
}


TEST(formats)
{
	CHECK_EQ(std::string(FormatExtension(kFormatJPEG)), std::string("jpg"));
	CHECK_EQ(std::string(FormatMimeType(kFormatWebP)), std::string("image/webp"));
	CHECK_EQ(std::string(FormatName(kFormatBMP)), std::string("BMP"));
	CHECK_EQ(std::string(FormatExtension(99)), std::string("png"));
}
