/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_WINDOW_LIST_H
#define POWERSNIP_WINDOW_LIST_H

// Other teams' windows, through the private window-info API that the
// system's Screenshot uses (<private/interface/WindowInfo.h>, in libbe and
// haiku_devel on R1/beta6 and Renku). docs/design.md § Window information.

#include <OS.h>
#include <Rect.h>
#include <String.h>

#include <vector>


struct WindowEntry {
	int32		token = -1;		// app_server token
	team_id		team = -1;
	BString		title;
	BRect		frame;			// content, screen coordinates
	float		borderSize = 0;
	float		tabHeight = 0;
	uint32		feel = 0;
	uint32		workspaces = 0;

	// The frame with the decorator (border all round, tab above).
	BRect		DecoratedFrame() const;
};


// The capturable windows of the current workspace, front first: normal,
// modal and floating windows that are shown and not minimized. Windows of
// excludeTeam (PowerSnip itself) are left out.
status_t GetWindowList(std::vector<WindowEntry>& windows,
	team_id excludeTeam = -1);

// The windows "Capture window from list" offers: GetWindowList() without
// Deskbar's windows and PowerSnip's own (overlay, editors, preferences,
// alerts), told apart by their teams. Works from any team, including
// Deskbar's, where the tray item builds the menu.
status_t GetListedWindows(std::vector<WindowEntry>& windows);

// One window by token (any workspace).
status_t GetWindow(int32 token, WindowEntry& entry);

// The active window: the front-most normal or modal window of the active
// app on the current workspace.
status_t GetActiveWindow(WindowEntry& entry);

// Raises a window (for "Capture window from list").
void BringWindowToFront(int32 token);

// The tab's frame, asked from the window's team through scripting
// ("TabFrame" of the window with that title), as Screenshot does. Fails
// when the app doesn't answer within the timeout.
status_t GetTabFrame(const WindowEntry& entry, BRect& tabFrame);

// "Title — App name" for menus.
BString WindowLabel(const WindowEntry& entry);

#endif	// POWERSNIP_WINDOW_LIST_H
