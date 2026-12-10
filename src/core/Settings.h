/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_SETTINGS_H
#define POWERSNIP_SETTINGS_H

// PowerSnip's settings as plain data, with defaults and validation.
// Portable: no BeAPI headers. src/app/SettingsFile stores them as a
// flattened BMessage in B_USER_SETTINGS_DIRECTORY/PowerSnip/settings,
// under the field names below (kKey*), which the input_server filter reads
// too.

#include <cstdint>
#include <string>

#include "Geometry.h"


namespace psnip {


enum ImageFormat {
	kFormatPNG = 0,
	kFormatJPEG,
	kFormatWebP,
	kFormatBMP,
	kFormatCount
};

// What happens after a capture.
enum AfterCapture {
	kAfterAsk = 0,		// show the destination menu
	kAfterSaveDirectly,
	kAfterEditor,
	kAfterClipboard,
	kAfterCount
};


struct Settings {
	std::string outputFolder;	// "" = the Desktop folder
	std::string fileNamePattern;
	int32_t format = kFormatPNG;
	int32_t jpegQuality = 85;	// 1 … 100
	bool captureMousePointer = false;
	bool playSound = false;
	bool showMagnifier = true;
	bool includeWindowBorder = true;
	int32_t delayMs = 0;		// 0 … 30000 before the picture is taken
	bool usePrintKey = true;	// the input_server filter takes PrtScr
	int32_t afterCapture = kAfterAsk;
	int32_t counter = 1;		// ${NUM}

	IntRect lastRegion;			// for "Capture last region"
	std::string lastCaptureFolder;

	Settings();

	// Clamps every value into its range; a bad pattern becomes the default.
	void Validate();
};


const char* FormatExtension(int32_t format);	// "png"
const char* FormatMimeType(int32_t format);		// "image/png"
const char* FormatName(int32_t format);			// "PNG"


// Field names in the settings BMessage (header-only, so the input_server
// filter can use them without linking the core).
inline constexpr const char* kKeyOutputFolder = "output_folder";
inline constexpr const char* kKeyFileNamePattern = "file_name_pattern";
inline constexpr const char* kKeyFormat = "format";
inline constexpr const char* kKeyJpegQuality = "jpeg_quality";
inline constexpr const char* kKeyCaptureMousePointer = "capture_mouse_pointer";
inline constexpr const char* kKeyPlaySound = "play_sound";
inline constexpr const char* kKeyShowMagnifier = "show_magnifier";
inline constexpr const char* kKeyIncludeWindowBorder = "include_window_border";
inline constexpr const char* kKeyDelayMs = "delay_ms";
inline constexpr const char* kKeyUsePrintKey = "use_print_key";
inline constexpr const char* kKeyAfterCapture = "after_capture";
inline constexpr const char* kKeyCounter = "counter";
inline constexpr const char* kKeyLastRegion = "last_region";
inline constexpr const char* kKeyLastCaptureFolder = "last_capture_folder";


}	// namespace psnip

#endif	// POWERSNIP_SETTINGS_H
