/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_PREFERENCES_WINDOW_H
#define POWERSNIP_PREFERENCES_WINDOW_H

// The preferences window. Changes apply at once (the app saves them);
// Revert goes back to the settings the window opened with, Defaults to
// PowerSnip's defaults.

#include <Window.h>

#include "Settings.h"

class BButton;
class BCheckBox;
class BFilePanel;
class BMenuField;
class BSlider;
class BStringView;
class BTextControl;


class PreferencesWindow : public BWindow {
public:
								PreferencesWindow(
									const psnip::Settings& settings);
	virtual						~PreferencesWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			void				_SetControls(const psnip::Settings& s);
			void				_ReadControls();
			void				_Apply();
			void				_UpdatePreview();
			void				_UpdateFilterStatus();

			psnip::Settings		fSettings;
			psnip::Settings		fOriginal;

			BTextControl*		fFolder;
			BButton*			fBrowse;
			BTextControl*		fPattern;
			BStringView*		fPreview;
			BMenuField*			fFormat;
			BSlider*			fQuality;
			BCheckBox*			fPointer;
			BCheckBox*			fSound;
			BCheckBox*			fMagnifier;
			BCheckBox*			fBorder;
			BTextControl*		fDelay;
			BMenuField*			fAfter;
			BCheckBox*			fPrintKey;
			BStringView*		fFilterStatus;
			BButton*			fRestart;
			BButton*			fRevert;
			BFilePanel*			fFolderPanel;
};

// Is PowerSnipFilter loaded into input_server?
bool IsFilterLoaded();
// Asks input_server to quit; the app_server starts it again.
status_t RestartInputServer();

#endif	// POWERSNIP_PREFERENCES_WINDOW_H
