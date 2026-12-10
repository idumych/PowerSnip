/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "PowerSnipApp.h"

#include <Alert.h>
#include <Beep.h>
#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FilePanel.h>
#include <Invoker.h>
#include <FindDirectory.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <MimeType.h>
#include <Notification.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Region.h>
#include <Roster.h>
#include <Screen.h>
#include <String.h>

#if __has_include(<AboutWindow.h>)
#	include <AboutWindow.h>
#else
#	include <private/interface/AboutWindow.h>
#endif

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "Capture.h"
#include "DeskbarItem.h"
#include "Destinations.h"
#include "EditorWindow.h"
#include "PreferencesWindow.h"
#include "Protocol.h"
#include "RegionWindow.h"
#include "SettingsFile.h"
#include "WindowList.h"

using namespace psnip;


static const char* const kCaptureSound = "PowerSnip capture";
// Captures from the Deskbar menu wait for the menu to close.
static const bigtime_t kMenuCloseDelay = 250000;
// A window picked from the list is raised first, then grabbed.
static const bigtime_t kRaiseDelay = 300000;

#define kFieldWhat "ps:what"


static const char*
SourceName(uint32 what)
{
	switch (what) {
		case kMsgCaptureWindow: return "window";
		case kMsgCaptureScreen: return "screen";
		default: return "region";
	}
}


PowerSnipApp::PowerSnipApp()
	:
	BApplication(kAppSignature),
	fBusy(false),
	fScreen(NULL),
	fNextCapture(1),
	fOpenPanel(NULL),
	fSavePanel(NULL)
{
	LoadSettings(fSettings);
	add_system_beep_event(kCaptureSound);
}


PowerSnipApp::~PowerSnipApp()
{
	SaveSettings(fSettings);
	for (auto& entry : fCaptures)
		delete entry.second.bitmap;
	delete fScreen;
	delete fOpenPanel;
	delete fSavePanel;
}


void
PowerSnipApp::ReadyToRun()
{
	InstallDeskbarItem();
}


void
PowerSnipApp::ArgvReceived(int32 argc, char** argv)
{
	BMessage* current = CurrentMessage();
	const char* cwd = NULL;
	if (current != NULL)
		current->FindString("cwd", &cwd);

	bool editing = false;
	for (int32 i = 1; i < argc; i++) {
		const char* arg = argv[i];
		uint32 what = 0;
		if (editing && arg[0] != '-') {
			BPath path;
			if (arg[0] == '/' || cwd == NULL)
				path.SetTo(arg);
			else
				path.SetTo(cwd, arg);
			entry_ref ref;
			if (get_ref_for_path(path.Path(), &ref) == B_OK)
				EditorWindow::OpenFile(ref);
			else
				fprintf(stderr, "PowerSnip: can't open %s\n", arg);
			continue;
		}
		editing = false;
		if (strcmp(arg, "--region") == 0)
			what = kMsgCaptureRegion;
		else if (strcmp(arg, "--window") == 0)
			what = kMsgCaptureWindow;
		else if (strcmp(arg, "--screen") == 0)
			what = kMsgCaptureScreen;
		else if (strcmp(arg, "--last-region") == 0)
			what = kMsgCaptureLastRegion;
		else if (strcmp(arg, "--clipboard") == 0)
			what = kMsgOpenClipboard;
		else if (strcmp(arg, "--preferences") == 0)
			what = kMsgShowPreferences;
		else if (strcmp(arg, "--edit") == 0) {
			editing = true;
			continue;
		} else {
			printf("Usage: PowerSnip [--region | --window | --screen | "
				"--last-region | --clipboard | --preferences | "
				"--edit FILE...]\n");
			continue;
		}
		BMessage message(what);
		message.AddString(kFieldTrigger, "cli");
		PostMessage(&message);
	}
}


void
PowerSnipApp::RefsReceived(BMessage* message)
{
	entry_ref ref;
	for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
		EditorWindow::OpenFile(ref);
}


void
PowerSnipApp::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCaptureRegion:
		case kMsgCaptureLastRegion:
		case kMsgCaptureWindow:
		case kMsgCaptureScreen:
			_RequestCapture(message);
			break;

		case kMsgGrab:
			_Grab(message);
			break;

		case kMsgRegionSelected:
			_RegionSelected(message);
			break;

		case kMsgDestination:
		{
			int32 id = 0, destination = kDestClose;
			const char* signature = NULL;
			message->FindInt32(kFieldCaptureId, &id);
			message->FindInt32(kFieldDestination, &destination);
			message->FindString(kFieldSignature, &signature);
			if (message->GetInt32("which", 1) == 0)
				destination = kDestClose;
					// Cancel in the too-large-for-the-clipboard alert
			_Deliver(id, destination, signature);
			break;
		}

		case B_SAVE_REQUESTED:
			_SaveAs(message);
			break;

		case B_CANCEL:
		{
			// the save panel closed without saving: forget that capture
			int32 id;
			if (message->FindInt32(kFieldCaptureId, &id) == B_OK)
				_Deliver(id, kDestClose, NULL);
			break;
		}

		case kMsgOpenClipboard:
			EditorWindow::OpenClipboard();
			break;

		case kMsgOpenFile:
			if (message->HasRef("refs"))
				RefsReceived(message);
			else
				_OpenFilePanel();
			break;

		case kMsgOpenLastLocation:
			_OpenLastLocation();
			break;

		case kMsgShowPreferences:
			_ShowPreferences();
			break;

		case kMsgShowHelp:
			_ShowHelp();
			break;

		case kMsgSetSetting:
		{
			BMessage all;
			if (message->FindMessage(kFieldSettings, &all) == B_OK) {
				SettingsFromMessage(all, fSettings);
				SaveSettings(fSettings);
			} else if (ApplySetting(*message, fSettings)) {
				SettingsChanged();
			}
			break;
		}

		default:
			BApplication::MessageReceived(message);
	}
}


void
PowerSnipApp::SettingsChanged()
{
	SaveSettings(fSettings);
	if (fPreferences.IsValid()) {
		BMessage all;
		SettingsToMessage(fSettings, all);
		BMessage changed(kMsgSettingsChanged);
		changed.AddMessage(kFieldSettings, &all);
		fPreferences.SendMessage(&changed);
	}
}


void
PowerSnipApp::_RequestCapture(BMessage* request)
{
	if (fBusy)
		return;
		// one capture at a time; a second PrtScr while selecting is ignored
	if (request->what == kMsgCaptureLastRegion
		&& !fSettings.lastRegion.IsValid()) {
		// nothing to repeat yet: select a region instead (Greenshot does)
		request->what = kMsgCaptureRegion;
	}
	fBusy = true;

	BMessage grab(kMsgGrab);
	grab.AddInt32(kFieldWhat, request->what);
	const char* trigger = "app";
	request->FindString(kFieldTrigger, &trigger);
	grab.AddString(kFieldTrigger, trigger);
	int32 token;
	bigtime_t delay = (bigtime_t)fSettings.delayMs * 1000;
	if (strcmp(trigger, "deskbar") == 0)
		delay += kMenuCloseDelay;
	if (request->FindInt32(kFieldToken, &token) == B_OK) {
		grab.AddInt32(kFieldToken, token);
		BringWindowToFront(token);
		delay += kRaiseDelay;
	}
	if (delay <= 0)
		_Grab(&grab);
	else
		BMessageRunner::StartSending(be_app_messenger, &grab, delay, 1);
}


void
PowerSnipApp::_Grab(BMessage* request)
{
	uint32 what = kMsgCaptureRegion;
	request->FindInt32(kFieldWhat, (int32*)&what);
	const char* trigger = "app";
	request->FindString(kFieldTrigger, &trigger);
	// A capture started from the menu never shows the pointer: it would be
	// on the menu (Greenshot does the same).
	bool pointer = fSettings.captureMousePointer
		&& strcmp(trigger, "deskbar") != 0;

	BBitmap* screen = GrabScreen(pointer && what != kMsgCaptureRegion);
	if (screen == NULL) {
		fBusy = false;
		_Notify("Capture failed", "PowerSnip couldn't read the screen.");
		return;
	}

	BMessage info;
	info.AddString(kInfoSource, SourceName(what));
	info.AddInt64(kInfoWhen, (int64)time(NULL));

	switch (what) {
		case kMsgCaptureRegion:
		{
			std::vector<WindowEntry> windows;
			GetWindowList(windows, Team());
			fScreen = screen;
			fRegionInfo = info;
			RegionWindow* window = new RegionWindow(fScreen, windows,
				fSettings.showMagnifier, fSettings.includeWindowBorder,
				be_app_messenger);
			window->Show();
			return;
		}

		case kMsgCaptureLastRegion:
		{
			IntRect r = fSettings.lastRegion;
			BRect frame(r.left, r.top, r.right, r.bottom);
			BBitmap* bitmap = CropBitmap(screen, frame);
			delete screen;
			info.AddRect(kInfoFrame, frame);
			fBusy = false;
			if (bitmap != NULL)
				_AfterCapture(bitmap, info);
			return;
		}

		case kMsgCaptureWindow:
		{
			WindowEntry window;
			int32 token;
			status_t status = request->FindInt32(kFieldToken, &token) == B_OK
				? GetWindow(token, window) : GetActiveWindow(window);
			BBitmap* bitmap = NULL;
			if (status == B_OK) {
				BRect frame = window.frame;
				if (fSettings.includeWindowBorder) {
					frame = window.DecoratedFrame();
					BRegion shape(window.frame.InsetByCopy(-window.borderSize,
						-window.borderSize));
					BRect tab;
					if (GetTabFrame(window, tab) == B_OK)
						shape.Include(tab);
					else {
						shape.Include(BRect(frame.left, frame.top,
							frame.right, window.frame.top));
					}
					bitmap = CropBitmapToShape(screen, frame, shape);
				} else
					bitmap = CropBitmap(screen, frame);
				info.AddRect(kInfoFrame, frame);
				info.AddString(kInfoTitle, window.title);
				info.AddInt32(kInfoToken, window.token);
			}
			delete screen;
			fBusy = false;
			if (bitmap != NULL)
				_AfterCapture(bitmap, info);
			else {
				_Notify("Capture failed",
					"PowerSnip found no window to capture.");
			}
			return;
		}

		default:
		{
			info.AddRect(kInfoFrame, screen->Bounds());
			fBusy = false;
			_AfterCapture(screen, info);
			return;
		}
	}
}


void
PowerSnipApp::_RegionSelected(BMessage* message)
{
	BBitmap* screen = fScreen;
	fScreen = NULL;
	fBusy = false;
	if (screen == NULL)
		return;
	BRect frame;
	if (message->GetBool(kFieldCancel, false)
		|| message->FindRect(kFieldFrame, &frame) != B_OK) {
		delete screen;
		return;
	}
	BMessage info = fRegionInfo;
	BBitmap* bitmap = NULL;
	int32 token;
	WindowEntry window;
	if (message->FindInt32(kFieldToken, &token) == B_OK
		&& GetWindow(token, window) == B_OK) {
		// a click on a window: as a window capture, without the desktop
		// beside the tab
		info.ReplaceString(kInfoSource, "window");
		info.AddString(kInfoTitle, window.title);
		info.AddInt32(kInfoToken, token);
		BRect tab;
		if (fSettings.includeWindowBorder && GetTabFrame(window, tab) == B_OK) {
			BRegion shape(window.frame.InsetByCopy(-window.borderSize,
				-window.borderSize));
			shape.Include(tab);
			bitmap = CropBitmapToShape(screen, frame, shape);
		}
	}
	if (bitmap == NULL)
		bitmap = CropBitmap(screen, frame);
	delete screen;
	info.AddRect(kInfoFrame, frame);
	fSettings.lastRegion = IntRect((int32)frame.left, (int32)frame.top,
		(int32)frame.right, (int32)frame.bottom);
	SaveSettings(fSettings);
	if (bitmap != NULL)
		_AfterCapture(bitmap, info);
}


void
PowerSnipApp::_AfterCapture(BBitmap* bitmap, const BMessage& info)
{
	if (fSettings.playSound)
		system_beep(kCaptureSound);

	int32 id = fNextCapture++;
	fCaptures[id] = Capture{bitmap, info};
	switch (fSettings.afterCapture) {
		case kAfterSaveDirectly:
			_Deliver(id, kDestSaveDirectly, NULL);
			break;
		case kAfterEditor:
			_Deliver(id, kDestEditor, NULL);
			break;
		case kAfterClipboard:
			_Deliver(id, kDestClipboard, NULL);
			break;
		default:
			_ShowDestinationMenu(id);
	}
}


namespace {

struct MenuJob {
	BPopUpMenu* menu;
	BPoint where;
	int32 id;
};


status_t
destination_menu_thread(void* data)
{
	MenuJob* job = (MenuJob*)data;
	BMenuItem* item = job->menu->Go(job->where, false, false, false);
	BMessage result(kMsgDestination);
	if (item != NULL && item->Message() != NULL)
		result = *item->Message();
	else
		result.AddInt32(kFieldDestination, kDestClose);
	result.AddInt32(kFieldCaptureId, job->id);
	be_app_messenger.SendMessage(&result);
	delete job->menu;
	delete job;
	return B_OK;
}


BMessage*
DestinationMessage(int32 destination, const char* signature = NULL)
{
	BMessage* message = new BMessage(kMsgDestination);
	message->AddInt32(kFieldDestination, destination);
	if (signature != NULL)
		message->AddString(kFieldSignature, signature);
	return message;
}

}	// namespace


void
PowerSnipApp::_ShowDestinationMenu(int32 id)
{
	BPopUpMenu* menu = new BPopUpMenu("destination", false, false);
	menu->AddItem(new BMenuItem("Save as" B_UTF8_ELLIPSIS,
		DestinationMessage(kDestSaveAs)));
	menu->AddItem(new BMenuItem("Save directly",
		DestinationMessage(kDestSaveDirectly)));
	menu->AddItem(new BMenuItem("Open in image editor",
		DestinationMessage(kDestEditor)));
	menu->AddItem(new BMenuItem("Copy to clipboard",
		DestinationMessage(kDestClipboard)));
	menu->AddItem(new BMenuItem("Print" B_UTF8_ELLIPSIS,
		DestinationMessage(kDestPrint)));

	// apps that open PNG images
	BMessage apps;
	if (BMimeType("image/png").GetSupportingApps(&apps) == B_OK) {
		bool separated = false;
		const char* signature;
		for (int32 i = 0; apps.FindString("applications", i, &signature)
				== B_OK; i++) {
			entry_ref ref;
			if (strcasecmp(signature, kAppSignature) == 0
				|| be_roster->FindApp(signature, &ref) != B_OK)
				continue;
			if (!separated) {
				menu->AddSeparatorItem();
				separated = true;
			}
			BString label("Open in ");
			label << ref.name;
			menu->AddItem(new BMenuItem(label.String(),
				DestinationMessage(kDestOpenWith, signature)));
		}
	}
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Close", DestinationMessage(kDestClose)));

	MenuJob* job = new MenuJob{menu, BPoint(), id};
	uint32 buttons;
	if (get_mouse(&job->where, &buttons) != B_OK)
		job->where = BScreen().Frame().LeftTop() + BPoint(100, 100);
	thread_id thread = spawn_thread(destination_menu_thread,
		"PowerSnip destinations", B_NORMAL_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete menu;
		delete job;
		_Deliver(id, kDestClose, NULL);
	}
}


namespace {

struct PrintJob {
	BBitmap* bitmap;
	BString name;
};


status_t
print_thread(void* data)
{
	PrintJob* job = (PrintJob*)data;
	PrintBitmap(job->bitmap, job->name.String());
	delete job->bitmap;
	delete job;
	return B_OK;
}

}	// namespace


void
PowerSnipApp::_Deliver(int32 id, int32 destination, const char* signature)
{
	auto found = fCaptures.find(id);
	if (found == fCaptures.end())
		return;
	BBitmap* bitmap = found->second.bitmap;
	BMessage info = found->second.info;
	bool keep = false;		// still waiting (save panel)
	bool handedOver = false;	// someone else deletes the bitmap now

	switch (destination) {
		case kDestSaveAs:
		{
			if (fSavePanel == NULL) {
				fSavePanel = new BFilePanel(B_SAVE_PANEL, &be_app_messenger,
					NULL, 0, false);
				fSavePanel->Window()->SetTitle("Save as");
			}
			BMessage panelMessage(B_SAVE_REQUESTED);
			panelMessage.AddInt32(kFieldCaptureId, id);
			fSavePanel->SetMessage(&panelMessage);
			BPath folder = fSettings.lastCaptureFolder.empty()
				? OutputFolder(fSettings)
				: BPath(fSettings.lastCaptureFolder.c_str());
			fSavePanel->SetPanelDirectory(folder.Path());
			fSavePanel->SetSaveText(SuggestedFileName(info, fSettings));
			fSavePanel->Show();
			keep = true;
			break;
		}

		case kDestSaveDirectly:
		{
			BPath path;
			status_t status = SaveDirectly(bitmap, info, fSettings, &path);
			if (status == B_OK)
				_Saved(path);
			else {
				BString text("PowerSnip couldn't save the capture in ");
				text << OutputFolder(fSettings).Path() << ": "
					<< strerror(status);
				_Notify("Saving failed", text.String());
			}
			break;
		}

		case kDestEditor:
			(new EditorWindow(bitmap, info))->Show();
			handedOver = true;
			break;

		case kDestClipboard:
		{
			status_t status = CopyBitmapToClipboard(bitmap);
			if (status == B_OK)
				_Notify("Copied", "The capture is on the clipboard.");
			else if (status == B_BUFFER_OVERFLOW) {
				// V\OS: offer to save it instead; the capture waits
				BAlert* alert = new BAlert("Too large for the clipboard",
					"This capture is too large for the clipboard on this "
					"system, which only holds small images. Save it instead.",
					"Cancel", "Save as" B_UTF8_ELLIPSIS, NULL,
					B_WIDTH_AS_USUAL, B_WARNING_ALERT);
				alert->SetShortcut(0, B_ESCAPE);
				BMessage* answer = new BMessage(kMsgDestination);
				answer->AddInt32(kFieldCaptureId, id);
				answer->AddInt32(kFieldDestination, kDestSaveAs);
				alert->Go(new BInvoker(answer, be_app_messenger));
				keep = true;
			}
			break;
		}

		case kDestPrint:
		{
			PrintJob* job = new PrintJob{bitmap, "PowerSnip capture"};
			thread_id thread = spawn_thread(print_thread, "PowerSnip print",
				B_NORMAL_PRIORITY, job);
			if (thread >= 0 && resume_thread(thread) == B_OK)
				handedOver = true;
			else
				delete job;
			break;
		}

		case kDestOpenWith:
			if (signature != NULL)
				OpenBitmapWith(bitmap, info, signature);
			break;

		default:
			break;
	}

	if (keep)
		return;
	if (!handedOver)
		delete bitmap;
	fCaptures.erase(found);
}


void
PowerSnipApp::_SaveAs(BMessage* message)
{
	int32 id;
	entry_ref directory;
	const char* name;
	if (message->FindInt32(kFieldCaptureId, &id) != B_OK
		|| message->FindRef("directory", &directory) != B_OK
		|| message->FindString("name", &name) != B_OK)
		return;
	auto found = fCaptures.find(id);
	if (found == fCaptures.end())
		return;

	// the format from the extension, else the preferred one
	int32 format = fSettings.format;
	const char* dot = strrchr(name, '.');
	if (dot != NULL) {
		for (int32 i = 0; i < kFormatCount; i++) {
			if (strcasecmp(dot + 1, FormatExtension(i)) == 0
				|| (i == kFormatJPEG && strcasecmp(dot + 1, "jpeg") == 0))
				format = i;
		}
	}
	BPath path(&directory);
	path.Append(name);
	status_t status = SaveBitmap(found->second.bitmap, path.Path(), format,
		fSettings.jpegQuality);
	if (status != B_OK) {
		BString text;
		text << "PowerSnip couldn't save " << name << ": "
			<< strerror(status);
		BAlert* alert = new BAlert("Saving failed", text.String(), "OK",
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->Go(NULL);
	} else
		_Saved(path);
	delete found->second.bitmap;
	fCaptures.erase(found);
}


void
PowerSnipApp::_Saved(const BPath& path)
{
	BPath folder;
	path.GetParent(&folder);
	fSettings.lastCaptureFolder = folder.Path();
	SaveSettings(fSettings);
	BString text("Saved as ");
	text << path.Leaf();
	_Notify("Capture saved", text.String());
}


void
PowerSnipApp::_Notify(const char* title, const char* text)
{
	BNotification notification(B_INFORMATION_NOTIFICATION);
	notification.SetGroup("PowerSnip");
	notification.SetTitle(title);
	notification.SetContent(text);
	notification.Send();
}


void
PowerSnipApp::_OpenFilePanel()
{
	if (fOpenPanel == NULL) {
		BMessage message(B_REFS_RECEIVED);
		fOpenPanel = new BFilePanel(B_OPEN_PANEL, &be_app_messenger, NULL,
			B_FILE_NODE, true, &message);
		fOpenPanel->Window()->SetTitle("Open image");
	}
	if (!fSettings.lastCaptureFolder.empty())
		fOpenPanel->SetPanelDirectory(fSettings.lastCaptureFolder.c_str());
	fOpenPanel->Show();
}


void
PowerSnipApp::_OpenLastLocation()
{
	BPath folder = fSettings.lastCaptureFolder.empty()
		? OutputFolder(fSettings) : BPath(fSettings.lastCaptureFolder.c_str());
	entry_ref ref;
	if (get_ref_for_path(folder.Path(), &ref) != B_OK
		|| !BEntry(&ref).IsDirectory())
		get_ref_for_path(OutputFolder(fSettings).Path(), &ref);
	be_roster->Launch(&ref);
}


void
PowerSnipApp::_ShowHelp()
{
	static const directory_which kWhich[] = {B_SYSTEM_DOCUMENTATION_DIRECTORY,
		B_USER_NONPACKAGED_DATA_DIRECTORY};
	BPath path;
	for (directory_which which : kWhich) {
		if (find_directory(which, &path) != B_OK)
			continue;
		path.Append("packages/powersnip/help.html");
		if (BEntry(path.Path()).Exists())
			break;
		path.Unset();
	}
	if (path.InitCheck() != B_OK) {
		// running from the source tree
		app_info info;
		GetAppInfo(&info);
		BPath app(&info.ref);
		app.GetParent(&path);
		path.Append("docs/help.html");
	}
	entry_ref ref;
	if (get_ref_for_path(path.Path(), &ref) != B_OK
		|| be_roster->Launch(&ref) < B_OK) {
		BAlert* alert = new BAlert("Help", "PowerSnip's help file is missing. "
			"Reinstalling the package puts it back.", "OK");
		alert->Go(NULL);
	}
}


void
PowerSnipApp::_ShowPreferences()
{
	if (fPreferences.IsValid()) {
		fPreferences.SendMessage(kMsgShowPreferences);
			// the window brings itself to the front
		return;
	}
	PreferencesWindow* window = new PreferencesWindow(fSettings);
	fPreferences = BMessenger(window);
	window->Show();
}


void
PowerSnipApp::AboutRequested()
{
	BAboutWindow* about = new BAboutWindow(kAppName, kAppSignature);
	about->AddDescription("A screenshot tool: capture a region, a window or "
		"the whole screen, then save, copy, print or annotate it.\n\n"
		"Inspired by Greenshot's workflow, written from scratch; not "
		"affiliated with the Greenshot project.");
	about->AddCopyright(2026, "Ian Dumych");
	about->AddText("Distributed under the terms of the MIT licence.");
	about->Show();
}


bool
PowerSnipApp::QuitRequested()
{
	BMessage* message = CurrentMessage();
	if (message != NULL && message->GetBool("remove_deskbar_item", false))
		RemoveDeskbarItem();
	return BApplication::QuitRequested();
}
