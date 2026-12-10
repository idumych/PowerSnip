/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_REGION_WINDOW_H
#define POWERSNIP_REGION_WINDOW_H

// The capture screen: the frozen screen picture, full screen on top of
// everything, where the user drags a region or clicks a window. Sends
// kMsgRegionSelected (ps:frame [+ ps:token], or ps:cancel) to the target
// and quits.

#include <Messenger.h>
#include <Window.h>

#include <vector>

#include "WindowList.h"

class BBitmap;


class RegionWindow : public BWindow {
public:
								RegionWindow(const BBitmap* screen,
									const std::vector<WindowEntry>& windows,
									bool showMagnifier, bool windowBorder,
									BMessenger target);

	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Show();

			void				Finish(BRect frame, int32 token);
			void				Cancel();

private:
			BMessenger			fTarget;
			bool				fDone;
};

#endif	// POWERSNIP_REGION_WINDOW_H
