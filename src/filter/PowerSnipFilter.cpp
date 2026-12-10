/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

// input_server filter add-on: takes the Print Screen key for PowerSnip.
//
// Renku/Haiku have no global hotkey API; every BWindow handles PrtScr itself
// and launches the system's Screenshot (BWindow::_HandleKeyDown). This
// filter sees the key before any window does. When PowerSnip's "use the
// Print Screen key" setting is on it swallows the key (down, repeats and
// up, so no window ever sees it) and asks PowerSnip to capture:
//
//   PrtScr        capture region         Alt+PrtScr    capture active window
//   Ctrl+PrtScr   capture full screen    Shift+PrtScr  capture last region
//
// Other combinations, and everything while the setting is off, pass
// through unchanged. Alt+PrtScr arrives as the SysRq key (0x7e) from PS/2
// keyboards, so both key codes count.
//
// The filter reads the setting from PowerSnip's settings file each time the
// key goes down (a key press is rare, the file is small), so it follows the
// app without any message from it.

#include <InputServerFilter.h>

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <OS.h>
#include <new>
#include <Path.h>
#include <Roster.h>

#include "Protocol.h"
#include "Settings.h"


static const int32 kPrintKey = 0x0e;	// B_PRINT_KEY
static const int32 kSysReqKey = 0x7e;	// Alt+PrtScr on PS/2

// Alt+PrtScr captures a window, Ctrl+PrtScr the screen, as the menus say.
// Haiku's keymap makes Alt the Command key. V\OS's makes Ctrl the Command
// key, Alt the Control key and Super the Option key, and there Linux's
// magic SysRq handler takes Alt+PrtScr before input_server sees it, so
// Super+PrtScr captures a window (Alt+PrtScr too, where SysRq is off).
#ifdef APP_VOS
static const int32 kWindowModifier = B_OPTION_KEY;
static const int32 kWindowModifier2 = B_CONTROL_KEY;
static const int32 kScreenModifier = B_COMMAND_KEY;
#else
static const int32 kWindowModifier = B_COMMAND_KEY;
static const int32 kWindowModifier2 = B_COMMAND_KEY;
static const int32 kScreenModifier = B_CONTROL_KEY;
#endif


class PowerSnipFilter : public BInputServerFilter {
public:
								PowerSnipFilter();
	virtual	status_t			InitCheck();
	virtual	filter_result		Filter(BMessage* message, BList* outList);

private:
			bool				_Enabled();

			bool				fSwallowing;	// we took the key down
};


static status_t
deliver_thread(void* data)
{
	BMessage* message = (BMessage*)data;
	// Launch() starts PowerSnip with the message, or hands it to the
	// running instance (it is single-launch).
	be_roster->Launch(kAppSignature, message);
	delete message;
	return B_OK;
}


PowerSnipFilter::PowerSnipFilter()
	:
	fSwallowing(false)
{
}


status_t
PowerSnipFilter::InitCheck()
{
	return B_OK;
}


bool
PowerSnipFilter::_Enabled()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return false;
	path.Append(kSettingsFolder);
	path.Append(kSettingsFile);
	BFile file(path.Path(), B_READ_ONLY);
	BMessage settings;
	bool enabled = true;
		// PowerSnip's default: installed means it takes the key
	if (file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK)
		settings.FindBool(psnip::kKeyUsePrintKey, &enabled);
	else if (file.InitCheck() != B_ENTRY_NOT_FOUND)
		enabled = false;
			// a settings file we can't read: leave the key alone
	return enabled;
}


filter_result
PowerSnipFilter::Filter(BMessage* message, BList* /*outList*/)
{
	switch (message->what) {
		case B_KEY_DOWN:
		case B_UNMAPPED_KEY_DOWN:
		case B_KEY_UP:
		case B_UNMAPPED_KEY_UP:
			break;
		default:
			return B_DISPATCH_MESSAGE;
	}

	int32 key;
	if (message->FindInt32("key", &key) != B_OK
		|| (key != kPrintKey && key != kSysReqKey))
		return B_DISPATCH_MESSAGE;

	bool down = message->what == B_KEY_DOWN
		|| message->what == B_UNMAPPED_KEY_DOWN;
	if (!down) {
		// swallow the key up only if we swallowed its key down
		bool swallowed = fSwallowing;
		fSwallowing = false;
		return swallowed ? B_SKIP_MESSAGE : B_DISPATCH_MESSAGE;
	}

	if (message->HasInt32("be:key_repeat"))
		return fSwallowing ? B_SKIP_MESSAGE : B_DISPATCH_MESSAGE;

	int32 modifiers = 0;
	message->FindInt32("modifiers", &modifiers);
	modifiers &= B_SHIFT_KEY | B_COMMAND_KEY | B_CONTROL_KEY | B_OPTION_KEY
		| B_MENU_KEY;

	uint32 what;
	if (modifiers == 0 && key == kPrintKey)
		what = kMsgCaptureRegion;
	else if (modifiers == kWindowModifier || modifiers == kWindowModifier2)
		what = kMsgCaptureWindow;
	else if (modifiers == kScreenModifier)
		what = kMsgCaptureScreen;
	else if (modifiers == B_SHIFT_KEY)
		what = kMsgCaptureLastRegion;
	else
		return B_DISPATCH_MESSAGE;

	if (!_Enabled())
		return B_DISPATCH_MESSAGE;

	BMessage* request = new BMessage(what);
	request->AddString(kFieldTrigger, "hotkey");
	thread_id thread = spawn_thread(deliver_thread, "PowerSnip hotkey",
		B_NORMAL_PRIORITY, request);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete request;
		return B_DISPATCH_MESSAGE;
	}
	fSwallowing = true;
	return B_SKIP_MESSAGE;
}


extern "C" BInputServerFilter*
instantiate_input_filter()
{
	return new(std::nothrow) PowerSnipFilter();
}
