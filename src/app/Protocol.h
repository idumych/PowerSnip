/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_PROTOCOL_H
#define POWERSNIP_PROTOCOL_H

// Messages between PowerSnip's parts: the app, its Deskbar replicant (runs
// inside Deskbar), the input_server filter (runs inside input_server) and
// the editor. docs/design.md describes who sends what.
//
// Senders outside the app (replicant, filter) deliver with
// be_roster->Launch(kAppSignature, &message): it starts PowerSnip with the
// message, or hands it to the running instance (PowerSnip is single-launch).

#include <SupportDefs.h>


#define POWERSNIP_APP_SIGNATURE "application/x-vnd.idumych-PowerSnip"

static const char* const kAppSignature = POWERSNIP_APP_SIGNATURE;
static const char* const kAppName = "PowerSnip";
// Folder in B_USER_SETTINGS_DIRECTORY and the settings file in it
static const char* const kSettingsFolder = "PowerSnip";
static const char* const kSettingsFile = "settings";
// Marker file in kSettingsFolder: the user removed the Deskbar item, so
// don't put it back at the next launch.
static const char* const kDeskbarRemovedFile = "deskbar_removed";
// Name of the replicant in Deskbar (BDeskbar::HasItem/RemoveItem)
static const char* const kDeskbarItemName = "PowerSnip";


// ── Commands to the app (BApplication) ──────────────────────────────────
enum {
	kMsgCaptureRegion		= 'PSrg',	// interactive region/window selection
	kMsgCaptureLastRegion	= 'PSlr',
	kMsgCaptureWindow		= 'PSwn',	// [kFieldToken]: that window, else the
										// active one
	kMsgCaptureScreen		= 'PSfs',	// the whole screen
	kMsgOpenClipboard		= 'PScb',	// image on the clipboard -> destinations
	kMsgOpenFile			= 'PSof',	// show an open panel; with "refs":
										// open those files
	kMsgOpenLastLocation	= 'PSll',	// the last capture's folder in Tracker
	kMsgShowPreferences		= 'PSpf',
	kMsgShowHelp			= 'PShp',
	kMsgSetSetting			= 'PSss',	// kFieldName + kFieldValue (a bool or
										// int32, the type of the setting)
	kMsgSettingsChanged		= 'PSsc',	// app -> its windows, after a change

	// Internal steps of a capture (app only)
	kMsgGrab				= 'PSgr',	// delay elapsed: take the picture
	kMsgRegionSelected		= 'PSrs',	// selection window -> app:
										// kFieldFrame, or kFieldCancel
	kMsgDestination			= 'PSds',	// destination menu -> app:
										// kFieldDestination [+ kFieldSignature]
	kMsgSaveAsPanel			= 'PSsp',	// save panel -> app: "directory", "name"
};

// Field names shared by the messages above
#define kFieldTrigger		"ps:trigger"		// string: "hotkey", "deskbar",
												// "cli", "app"
#define kFieldToken			"ps:token"			// int32 app_server window token
#define kFieldFrame			"ps:frame"			// BRect, screen coordinates
#define kFieldCancel		"ps:cancel"			// bool
#define kFieldName			"ps:name"			// string, a psnip::kKey*
#define kFieldValue			"ps:value"			// bool or int32
#define kFieldDestination	"ps:destination"	// int32, a Destination
#define kFieldSignature		"ps:signature"		// string, an app signature
#define kFieldCaptureId		"ps:capture"		// int32, which pending capture


// What to do with a capture (the "after capture" menu)
enum Destination {
	kDestSaveAs = 1,		// file panel
	kDestSaveDirectly,		// output folder + file name pattern, no questions
	kDestEditor,
	kDestClipboard,
	kDestPrint,
	kDestOpenWith,			// + kFieldSignature: save to a temporary file and
							// open it with that app
	kDestClose,				// discard
};


// ── Capture info: the BMessage that goes with every captured BBitmap ────
// The editor gets it in EditorWindow(BBitmap*, const BMessage&) and may
// pass it on to the destination helpers (Destinations.h), which use it for
// file names. All fields are optional except kInfoSource.
#define kInfoSource			"source"	// string: "region", "window",
										// "screen", "clipboard", "file"
#define kInfoTitle			"title"		// string: window title, file name
#define kInfoFrame			"frame"		// BRect: where it was on screen
#define kInfoWhen			"when"		// int64: time taken, seconds since
										// the epoch (time_t)
#define kInfoPath			"path"		// string: the file it came from, or
										// the last file it was saved to
#define kInfoToken			"token"		// int32: window token (window
										// captures)

#endif	// POWERSNIP_PROTOCOL_H
