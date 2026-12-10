/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "PowerSnipApp.h"

#include <Bitmap.h>
#include <Screen.h>

#include <stdio.h>
#include <time.h>

#include "EditorWindow.h"
#include "Protocol.h"
#include "SettingsFile.h"


PowerSnipApp::PowerSnipApp()
	:
	BApplication(kAppSignature)
{
	LoadSettings(fSettings);
}


PowerSnipApp::~PowerSnipApp()
{
	SaveSettings(fSettings);
}


void
PowerSnipApp::ReadyToRun()
{
}


void
PowerSnipApp::ArgvReceived(int32 argc, char** argv)
{
}


void
PowerSnipApp::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCaptureScreen:
			_CaptureScreen();
			break;
		default:
			BApplication::MessageReceived(message);
	}
}


void
PowerSnipApp::AboutRequested()
{
}


void
PowerSnipApp::_CaptureScreen()
{
	BScreen screen;
	BBitmap* bitmap = NULL;
	if (screen.GetBitmap(&bitmap, false) != B_OK || bitmap == NULL)
		return;
	BMessage info;
	info.AddString(kInfoSource, "screen");
	info.AddRect(kInfoFrame, screen.Frame());
	info.AddInt64(kInfoWhen, (int64)time(NULL));
	(new EditorWindow(bitmap, info))->Show();
}
