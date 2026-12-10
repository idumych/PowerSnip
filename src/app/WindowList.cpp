/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "WindowList.h"

#include <Entry.h>
#include <InterfaceDefs.h>
#include <Messenger.h>
#include <Roster.h>
#include <Window.h>

#include <stdlib.h>

#ifdef APP_VOS
#	include <WindowInfo.h>
		// src/vos: V\OS's SDK leaves the private headers out
#else
#	include <private/interface/WindowInfo.h>
#endif

#include "Protocol.h"


static const char* const kDeskbarSignature = "application/x-vnd.Be-TSKB";


BRect
WindowEntry::DecoratedFrame() const
{
	BRect r = frame;
	r.InsetBy(-borderSize, -borderSize);
	r.top -= tabHeight;
	return r;
}


static bool
FillEntry(int32 token, WindowEntry& entry, bool onlyCapturable)
{
	client_window_info* info = get_window_info(token);
	if (info == NULL)
		return false;
	bool ok = true;
	if (onlyCapturable) {
		// public feels only (normal, modal, floating): no menus, desktop,
		// window-screen or other private feels
		ok = info->feel <= B_FLOATING_ALL_WINDOW_FEEL && !info->is_mini
			&& info->show_hide_level <= 0
			&& info->window_right > info->window_left
			&& info->window_bottom > info->window_top;
	}
	if (ok) {
		entry.token = token;
		entry.team = info->team;
		entry.title = info->name;
		entry.frame.Set(info->window_left, info->window_top,
			info->window_right, info->window_bottom);
		entry.borderSize = info->border_size;
		entry.tabHeight = info->tab_height;
		entry.feel = info->feel;
		entry.workspaces = info->workspaces;
	}
	free(info);
	return ok;
}


static status_t
CollectWindows(std::vector<WindowEntry>& windows, const team_id* exclude,
	int excludeCount)
{
	windows.clear();
	int32* tokens = NULL;
	int32 count = 0;
	status_t status = BPrivate::get_window_order(current_workspace(), &tokens,
		&count);
	if (status != B_OK)
		return status;
	for (int32 i = 0; i < count; i++) {
		WindowEntry entry;
		if (!FillEntry(tokens[i], entry, true))
			continue;
		bool excluded = false;
		for (int j = 0; j < excludeCount; j++) {
			if (exclude[j] >= 0 && entry.team == exclude[j])
				excluded = true;
		}
		if (!excluded)
			windows.push_back(entry);
	}
	free(tokens);
	return B_OK;
}


status_t
GetWindowList(std::vector<WindowEntry>& windows, team_id excludeTeam)
{
	return CollectWindows(windows, &excludeTeam, 1);
}


status_t
GetListedWindows(std::vector<WindowEntry>& windows)
{
	// TeamFor() fails (a negative error) when the app isn't running; such
	// entries exclude nothing.
	team_id exclude[2] = {
		be_roster->TeamFor(kDeskbarSignature),
		be_roster->TeamFor(kAppSignature),
	};
	return CollectWindows(windows, exclude, 2);
}


status_t
GetWindow(int32 token, WindowEntry& entry)
{
	return FillEntry(token, entry, false) ? B_OK : B_BAD_VALUE;
}


status_t
GetActiveWindow(WindowEntry& entry)
{
	app_info appInfo;
	status_t status = be_roster->GetActiveAppInfo(&appInfo);
	if (status != B_OK)
		return status;
	std::vector<WindowEntry> windows;
	status = GetWindowList(windows);
	if (status != B_OK)
		return status;
	const WindowEntry* floating = NULL;
	for (const WindowEntry& window : windows) {
		if (window.team != appInfo.team)
			continue;
		if (window.feel <= B_MODAL_ALL_WINDOW_FEEL) {
			entry = window;
			return B_OK;
		}
		if (floating == NULL)
			floating = &window;
	}
	if (floating == NULL)
		return B_ENTRY_NOT_FOUND;
	entry = *floating;
	return B_OK;
}


void
BringWindowToFront(int32 token)
{
	do_window_action(token, B_BRING_TO_FRONT, BRect(), false);
}


status_t
GetTabFrame(const WindowEntry& entry, BRect& tabFrame)
{
	BMessenger messenger(NULL, entry.team);
	if (!messenger.IsValid())
		return B_BAD_VALUE;
	BMessage request(B_GET_PROPERTY);
	request.AddSpecifier("TabFrame");
	request.AddSpecifier("Window", entry.title.String());
	BMessage reply;
	status_t status = messenger.SendMessage(&request, &reply, 100000, 100000);
	if (status != B_OK)
		return status;
	status = reply.FindRect("result", &tabFrame);
	return status == B_OK && tabFrame.IsValid() ? B_OK : B_ERROR;
}


BString
WindowLabel(const WindowEntry& entry)
{
	BString label(entry.title);
	app_info info;
	if (be_roster->GetRunningAppInfo(entry.team, &info) == B_OK
		&& label != info.ref.name) {
		if (label.IsEmpty())
			label = info.ref.name;
		else
			label << " — " << info.ref.name;
	}
	if (label.IsEmpty())
		label = "Untitled window";
	return label;
}
