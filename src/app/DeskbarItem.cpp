/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "DeskbarItem.h"

#include <Bitmap.h>
#include <Deskbar.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <IconUtils.h>
#include <MenuItem.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Resources.h>
#include <Roster.h>
#include <String.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <vector>

#include "Protocol.h"
#include "Settings.h"
#include "WindowList.h"

using namespace psnip;


namespace {

// PowerSnipFilter's window hotkey: Linux takes Alt+PrtScr (SysRq) on V\OS
#ifdef APP_VOS
const char* const kWindowKeys = "Super+PrtScr";
#else
const char* const kWindowKeys = "Alt+PrtScr";
#endif

enum {
	kMsgQuitApp = 'PSqt',
	kMsgAbout = 'PSab',
};


// A menu item with its hotkey drawn at the right, like "PrtScr"; BMenuItem
// shortcuts can only show Command+letter.
class HotkeyItem : public BMenuItem {
public:
	HotkeyItem(const char* label, BMessage* message, const char* keys)
		:
		BMenuItem(label, message),
		fKeys(keys)
	{
	}

protected:
	void GetContentSize(float* width, float* height) override
	{
		BMenuItem::GetContentSize(width, height);
		*width += Menu()->StringWidth(fKeys.String()) + 24;
	}

	void DrawContent() override
	{
		BMenuItem::DrawContent();
		BMenu* menu = Menu();
		BRect frame = Frame();
		font_height fh;
		menu->GetFontHeight(&fh);
		rgb_color old = menu->HighColor();
		rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
		rgb_color back = ui_color(B_MENU_BACKGROUND_COLOR);
		menu->SetHighColor(mix_color(text, back, IsEnabled() ? 150 : 90));
		menu->DrawString(fKeys.String(), BPoint(frame.right - 10
			- menu->StringWidth(fKeys.String()), ContentLocation().y
				+ fh.ascent));
		menu->SetHighColor(old);
	}

private:
	BString fKeys;
};


BMessage*
Command(uint32 what)
{
	BMessage* message = new BMessage(what);
	message->AddString(kFieldTrigger, "deskbar");
	return message;
}


BMessage*
SetSetting(const char* name, bool value)
{
	BMessage* message = new BMessage(kMsgSetSetting);
	message->AddString(kFieldName, name);
	message->AddBool(kFieldValue, value);
	return message;
}


BMessage*
SetSetting(const char* name, int32 value)
{
	BMessage* message = new BMessage(kMsgSetSetting);
	message->AddString(kFieldName, name);
	message->AddInt32(kFieldValue, value);
	return message;
}


// The settings as PowerSnip last saved them (the item can't ask the app,
// which may not be running).
void
ReadSettings(Settings& settings, BMessage& raw)
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return;
	path.Append(kSettingsFolder);
	path.Append(kSettingsFile);
	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK || raw.Unflatten(&file) != B_OK)
		return;
	raw.FindBool(kKeyCaptureMousePointer, &settings.captureMousePointer);
	raw.FindBool(kKeyShowMagnifier, &settings.showMagnifier);
	raw.FindBool(kKeyIncludeWindowBorder, &settings.includeWindowBorder);
	raw.FindBool(kKeyUsePrintKey, &settings.usePrintKey);
	raw.FindBool(kKeyPlaySound, &settings.playSound);
	raw.FindInt32(kKeyAfterCapture, &settings.afterCapture);
}

}	// namespace


PowerSnipReplicant::PowerSnipReplicant(BRect frame)
	:
	BView(frame, kDeskbarItemName, B_FOLLOW_NONE, B_WILL_DRAW),
	fIcon(NULL)
{
	_Init();
}


PowerSnipReplicant::PowerSnipReplicant(BMessage* archive)
	:
	BView(archive),
	fIcon(NULL)
{
	_Init();
}


PowerSnipReplicant::~PowerSnipReplicant()
{
	delete fIcon;
}


void
PowerSnipReplicant::_Init()
{
	entry_ref ref;
	if (be_roster->FindApp(kAppSignature, &ref) != B_OK)
		return;
	BFile file(&ref, B_READ_ONLY);
	BResources resources(&file);
	size_t size;
	const void* data = resources.LoadResource(B_VECTOR_ICON_TYPE, "BEOS:ICON",
		&size);
	if (data == NULL)
		return;
	BRect bounds = Bounds();
	float side = floorf(std::min(bounds.Width(), bounds.Height()));
	fIcon = new BBitmap(BRect(0, 0, side, side), B_RGBA32);
	if (BIconUtils::GetVectorIcon((const uint8*)data, size, fIcon) != B_OK) {
		delete fIcon;
		fIcon = NULL;
	}
}


BArchivable*
PowerSnipReplicant::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, "PowerSnipReplicant"))
		return NULL;
	return new PowerSnipReplicant(archive);
}


status_t
PowerSnipReplicant::Archive(BMessage* archive, bool deep) const
{
	status_t status = BView::Archive(archive, deep);
#ifndef APP_VOS
	// Haiku loads the class from the app. On V\OS it lives in the
	// PowerSnipDeskbar add-on, which Deskbar has loaded already; a signature
	// here would make instantiate_object() insist on an image carrying it.
	if (status == B_OK)
		status = archive->AddString("add_on", kAppSignature);
#endif
	if (status == B_OK)
		status = archive->AddString("class", "PowerSnipReplicant");
	return status;
}


void
PowerSnipReplicant::AttachedToWindow()
{
	BView::AttachedToWindow();
	AdoptParentColors();
	SetToolTip("PowerSnip: click to capture a region");
}


void
PowerSnipReplicant::Draw(BRect)
{
	if (fIcon == NULL) {
		SetHighColor(255, 150, 36);
		FillRect(Bounds().InsetByCopy(3, 3));
		return;
	}
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	BRect b = Bounds();
	BRect i = fIcon->Bounds();
	DrawBitmap(fIcon, BPoint(floorf((b.Width() - i.Width()) / 2),
		floorf((b.Height() - i.Height()) / 2)));
}


void
PowerSnipReplicant::MouseDown(BPoint where)
{
	uint32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", (int32*)&buttons);
	if ((buttons & B_PRIMARY_MOUSE_BUTTON) != 0
		&& (modifiers() & B_CONTROL_KEY) == 0) {
		// Greenshot's default: a click captures a region
		_Send(Command(kMsgCaptureRegion));
		return;
	}
	BPopUpMenu* menu = _BuildMenu();
	menu->SetTargetForItems(this);
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenu* sub = menu->ItemAt(i)->Submenu();
		if (sub != NULL)
			sub->SetTargetForItems(this);
	}
	menu->SetAsyncAutoDestruct(true);
	ConvertToScreen(&where);
	menu->Go(where, true, true, ConvertToScreen(Bounds()), true);
}


BPopUpMenu*
PowerSnipReplicant::_BuildMenu()
{
	Settings settings;
	BMessage raw;
	ReadSettings(settings, raw);
	bool haveLast = raw.HasRect(kKeyLastRegion);

	BPopUpMenu* menu = new BPopUpMenu("PowerSnip", false, false);
	menu->AddItem(new HotkeyItem("Capture region",
		Command(kMsgCaptureRegion), "PrtScr"));
	BMenuItem* last = new HotkeyItem("Capture last region",
		Command(kMsgCaptureLastRegion), "Shift+PrtScr");
	last->SetEnabled(haveLast);
	menu->AddItem(last);
	menu->AddItem(new HotkeyItem("Capture window",
		Command(kMsgCaptureRegion), kWindowKeys));
		// as in Greenshot, from the menu this picks the window on the
		// frozen screen (the active window would be Deskbar)
	menu->AddItem(new HotkeyItem("Capture full screen",
		Command(kMsgCaptureScreen), "Ctrl+PrtScr"));
	menu->AddSeparatorItem();

	BMenu* windows = new BMenu("Capture window from list");
	std::vector<WindowEntry> list;
	GetListedWindows(list);
	for (const WindowEntry& entry : list) {
		BMessage* message = Command(kMsgCaptureWindow);
		message->AddInt32(kFieldToken, entry.token);
		windows->AddItem(new BMenuItem(WindowLabel(entry).String(), message));
	}
	if (windows->CountItems() == 0) {
		BMenuItem* none = new BMenuItem("No windows", NULL);
		none->SetEnabled(false);
		windows->AddItem(none);
	}
	menu->AddItem(windows);
	menu->AddSeparatorItem();

	menu->AddItem(new BMenuItem("Open image from clipboard",
		Command(kMsgOpenClipboard)));
	menu->AddItem(new BMenuItem("Open image from file" B_UTF8_ELLIPSIS,
		Command(kMsgOpenFile)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Open last capture location",
		Command(kMsgOpenLastLocation)));
	menu->AddSeparatorItem();

	BMenu* quick = new BMenu("Quick preferences");
	static const struct {
		const char* label;
		int32 value;
	} kAfter[] = {
		{"Ask what to do after a capture", kAfterAsk},
		{"Save directly", kAfterSaveDirectly},
		{"Open in image editor", kAfterEditor},
		{"Copy to clipboard", kAfterClipboard},
	};
	for (const auto& after : kAfter) {
		BMenuItem* item = new BMenuItem(after.label,
			SetSetting(kKeyAfterCapture, after.value));
		item->SetMarked(settings.afterCapture == after.value);
		quick->AddItem(item);
	}
	quick->AddSeparatorItem();
	static const struct {
		const char* label;
		const char* key;
		bool Settings::* field;
	} kFlags[] = {
		{"Capture mouse pointer", kKeyCaptureMousePointer,
			&Settings::captureMousePointer},
		{"Show magnifier", kKeyShowMagnifier, &Settings::showMagnifier},
		{"Include window border", kKeyIncludeWindowBorder,
			&Settings::includeWindowBorder},
		{"Play camera sound", kKeyPlaySound, &Settings::playSound},
		{"Use the Print Screen key", kKeyUsePrintKey, &Settings::usePrintKey},
	};
	for (const auto& flag : kFlags) {
		bool on = settings.*flag.field;
		BMenuItem* item = new BMenuItem(flag.label, SetSetting(flag.key, !on));
		item->SetMarked(on);
		quick->AddItem(item);
	}
	menu->AddItem(quick);
	menu->AddItem(new BMenuItem("Preferences" B_UTF8_ELLIPSIS,
		Command(kMsgShowPreferences)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Help", Command(kMsgShowHelp)));
	menu->AddItem(new BMenuItem("About PowerSnip" B_UTF8_ELLIPSIS,
		new BMessage(kMsgAbout)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Quit", new BMessage(kMsgQuitApp)));
	return menu;
}


void
PowerSnipReplicant::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCaptureRegion:
		case kMsgCaptureLastRegion:
		case kMsgCaptureWindow:
		case kMsgCaptureScreen:
		case kMsgOpenClipboard:
		case kMsgOpenFile:
		case kMsgOpenLastLocation:
		case kMsgShowPreferences:
		case kMsgShowHelp:
		case kMsgSetSetting:
			_Send(new BMessage(*message));
			break;
		case kMsgAbout:
			_Send(new BMessage(B_ABOUT_REQUESTED));
			break;
		case kMsgQuitApp:
		{
			// The app removes this item when it quits. If it isn't
			// running, start it just to quit, so the item goes away too.
			BMessage* quit = new BMessage(B_QUIT_REQUESTED);
			quit->AddBool("remove_deskbar_item", true);
			_Send(quit);
			break;
		}
		default:
			BView::MessageReceived(message);
	}
}


static status_t
send_thread(void* data)
{
	BMessage* message = (BMessage*)data;
	BMessenger app(kAppSignature);
	if (app.IsValid())
		app.SendMessage(message);
	else
		be_roster->Launch(kAppSignature, message);
	delete message;
	return B_OK;
}


void
PowerSnipReplicant::_Send(BMessage* message)
{
	// Launch() can take a while; Deskbar's window thread mustn't wait.
	thread_id thread = spawn_thread(send_thread, "PowerSnip command",
		B_NORMAL_PRIORITY, message);
	if (thread < 0 || resume_thread(thread) != B_OK)
		delete message;
}


status_t
InstallDeskbarItem()
{
	BDeskbar deskbar;
	if (!deskbar.IsRunning())
		return B_ERROR;
	if (deskbar.HasItem(kDeskbarItemName))
		return B_OK;
	entry_ref ref;
	status_t status = be_roster->FindApp(kAppSignature, &ref);
#ifdef APP_VOS
	// Deskbar on V\OS can't load an item from the app (glibc won't dlopen a
	// PIE executable): it comes from the add-on beside the app's folder,
	// <apps>/../add-ons/PowerSnip/PowerSnipDeskbar.
	if (status == B_OK) {
		BPath path(&ref);
		status = path.GetParent(&path);
		if (status == B_OK)
			status = path.GetParent(&path);
		if (status == B_OK)
			status = path.Append("add-ons/PowerSnip/PowerSnipDeskbar");
		if (status == B_OK)
			status = get_ref_for_path(path.Path(), &ref);
	}
#endif
	if (status == B_OK)
		status = deskbar.AddItem(&ref);
	return status;
}


void
RemoveDeskbarItem()
{
	BDeskbar deskbar;
	if (deskbar.HasItem(kDeskbarItemName))
		deskbar.RemoveItem(kDeskbarItemName);
}


extern "C" BView*
instantiate_deskbar_item(float maxWidth, float maxHeight)
{
	float side = std::min(maxWidth, maxHeight) - 1;
	return new PowerSnipReplicant(BRect(0, 0, side, side));
}
