/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_EDITOR_WINDOW_H
#define POWERSNIP_EDITOR_WINDOW_H

// The image editor. The app relies on:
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
//
// OpenFile() opens an image (anything the Translation Kit reads) or a
// .powersnip document in a new editor window; OpenClipboard() opens the
// image on the clipboard. Both show an alert when that fails.

#include <Entry.h>
#include <Message.h>
#include <String.h>
#include <Window.h>

#include "EditorDefs.h"
#include "EditorDocument.h"

class BBitmap;
class BButton;
class BFilePanel;
class BMenuBar;
class BMenuField;
class BMenuItem;
class BScrollView;
class BStringView;
class CanvasView;
class PropertyBar;


class EditorWindow : public BWindow {
public:
								EditorWindow(BBitmap* capture,
									const BMessage& captureInfo);
	virtual						~EditorWindow();

	static	status_t			OpenFile(const entry_ref& ref);
	static	void				OpenClipboard();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MenusBeginning();

private:
								EditorWindow(const BMessage& captureInfo);
			void				_Init();
			void				_BuildMenus(BMenuBar* bar);
			BView*				_BuildToolbar();
			BView*				_BuildToolStrip();
			BView*				_BuildStatusBar();

			void				_SetTool(int32 tool);
			void				_DocumentChanged();
			void				_SelectionChanged();
			void				_UpdateTitle();
			void				_UpdateStatus();
			void				_SetStatusMessage(const char* message);

			void				_ApplyProperty(BMessage* message);
			void				_Arrange(int32 how);
			void				_Copy(bool cut);
			void				_Paste();
			void				_Duplicate();
			void				_Effect(int32 effect);
			void				_ShowResizeDialog();

			void				_Save();
			void				_SaveAs();
			status_t			_SaveTo(const char* path);
			void				_CopyImage();
			void				_Print();
			void				_OpenPanel();
			void				_SaveFrame();

			psnip::EditorDocument fDocument;
			BMessage			fCaptureInfo;
			BString				fPath;			// where Save writes
			bool				fExported;		// saved, copied or printed
			bool				fQuitAfterSave;

			CanvasView*			fCanvas;
			BScrollView*		fScroller;
			PropertyBar*		fPropertyBar;
			BButton*			fToolButtons[kToolCount];
			BButton*			fUndoButton;
			BButton*			fRedoButton;
			BMenuItem*			fUndoItem;
			BMenuItem*			fRedoItem;
			BMenuField*			fZoomField;
			BStringView*		fSizeView;
			BStringView*		fStatusView;
			BFilePanel*			fSavePanel;
			BFilePanel*			fOpenPanel;
};

#endif	// POWERSNIP_EDITOR_WINDOW_H
