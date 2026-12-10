/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_EDITOR_WINDOW_H
#define POWERSNIP_EDITOR_WINDOW_H

// The image editor (src/editor/, owned by the editor work). The app only
// relies on this constructor:
//
//   EditorWindow(BBitmap* capture, const BMessage& captureInfo)
//
// - capture: B_RGBA32 (or B_RGB32) bitmap; the window takes ownership and
//   deletes it.
// - captureInfo: the fields in src/app/Protocol.h (kInfoSource …); the
//   window keeps a copy.
// The app calls (new EditorWindow(bitmap, info))->Show() from its own
// thread; the window runs on its own like any BWindow and quitting it
// doesn't quit the app.

#include <Message.h>
#include <Window.h>

class BBitmap;
struct entry_ref;


class EditorWindow : public BWindow {
public:
								EditorWindow(BBitmap* capture,
									const BMessage& captureInfo);
	virtual						~EditorWindow();

	// Opens an image file (any Translation Kit format, or an editable
	// .powersnip document) in a new editor; shows an alert on failure.
	static	status_t			OpenFile(const entry_ref& ref);
	// Opens the image on the clipboard in a new editor.
	static	void				OpenClipboard();

private:
			BBitmap*			fCapture;
			BMessage			fCaptureInfo;
};

#endif	// POWERSNIP_EDITOR_WINDOW_H
