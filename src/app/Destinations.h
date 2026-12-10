/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_DESTINATIONS_H
#define POWERSNIP_DESTINATIONS_H

// Where a capture can go: files, the clipboard, the printer, other apps.
// Plain functions, usable from any thread, by the app and by the editor.
// None of them takes ownership of the bitmap.

#include <Message.h>
#include <Path.h>
#include <String.h>

class BBitmap;
class BEntry;

namespace psnip { struct Settings; }


// Writes the bitmap in the given psnip::ImageFormat through the Translation
// Kit and sets the file's MIME type. JPEG uses quality (1 … 100) when the
// translator takes it.
status_t SaveBitmap(const BBitmap* bitmap, const char* path, int32 format,
	int32 jpegQuality);

// "Save directly": into the output folder under the file name pattern,
// without asking; a name that's taken gets " (2)" etc. Returns the path
// written in *saved. Bumps settings.counter when the pattern uses ${NUM}
// (the caller saves the settings).
status_t SaveDirectly(const BBitmap* bitmap, const BMessage& captureInfo,
	psnip::Settings& settings, BPath* saved);

// The file name the pattern gives for this capture, with extension (no
// folder), e.g. for the save panel.
BString SuggestedFileName(const BMessage& captureInfo,
	const psnip::Settings& settings);

// The output folder; "" in the settings means the Desktop.
BPath OutputFolder(const psnip::Settings& settings);

// Puts the image on the clipboard as an archived BBitmap under
// "image/bitmap" (what Screenshot writes and ShowImage reads) and as PNG
// data under "image/png".
// On VitruvianOS only the PNG goes there, and only when it fits
// (ClipboardFits()); otherwise it returns B_BUFFER_OVERFLOW and leaves the
// clipboard alone.
status_t CopyBitmapToClipboard(const BBitmap* bitmap);

// Whether a clipboard commit of about this many bytes is safe. Always on
// Haiku. VitruvianOS 0.6's registrar crashes on a commit that BMessage
// sends through an area (over 40 KB), and the session loses its app roster.
bool ClipboardFits(size_t bytes);

// The image on the clipboard, or NULL. The caller owns the result.
BBitmap* BitmapFromClipboard();

// Page setup and print dialogs, then prints the image scaled to fit the
// page. Blocks until done: call it from a thread of its own.
status_t PrintBitmap(const BBitmap* bitmap, const char* jobName);

// Writes a PNG to PowerSnip's temporary folder and opens it with the app
// that has this signature.
status_t OpenBitmapWith(const BBitmap* bitmap, const BMessage& captureInfo,
	const char* signature);

#endif	// POWERSNIP_DESTINATIONS_H
