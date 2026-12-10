/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_APP_H
#define POWERSNIP_APP_H

#include <Application.h>
#include <Message.h>
#include <Messenger.h>

#include <map>

#include "Settings.h"

class BBitmap;
class BFilePanel;


class PowerSnipApp : public BApplication {
public:
								PowerSnipApp();
	virtual						~PowerSnipApp();

	virtual	void				ReadyToRun();
	virtual	void				ArgvReceived(int32 argc, char** argv);
	virtual	void				RefsReceived(BMessage* message);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				AboutRequested();
	virtual	bool				QuitRequested();

	// The settings; lock the app when using them from another thread.
			psnip::Settings&	Settings() { return fSettings; }
			void				SettingsChanged();

private:
	struct Capture {
		BBitmap*	bitmap;
		BMessage	info;
	};

			void				_RequestCapture(BMessage* request);
			void				_Grab(BMessage* request);
			void				_RegionSelected(BMessage* message);
			void				_AfterCapture(BBitmap* bitmap,
									const BMessage& info);
			void				_ShowDestinationMenu(int32 id);
			void				_Deliver(int32 id, int32 destination,
									const char* signature);
			void				_SaveAs(BMessage* message);
			void				_Saved(const BPath& path);
			void				_OpenFilePanel();
			void				_OpenLastLocation();
			void				_ShowHelp();
			void				_ShowPreferences();
			void				_Notify(const char* title,
									const char* text);

			psnip::Settings		fSettings;
			bool				fBusy;		// a capture is under way
			BBitmap*			fScreen;	// while selecting a region
			BMessage			fRegionInfo;
			std::map<int32, Capture> fCaptures;	// waiting for a destination
			int32				fNextCapture;
			BFilePanel*			fOpenPanel;
			BFilePanel*			fSavePanel;
			BMessenger			fPreferences;
};

#endif	// POWERSNIP_APP_H
