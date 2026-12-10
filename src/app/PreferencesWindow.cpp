/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "PreferencesWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <CheckBox.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Slider.h>
#include <StringView.h>
#include <TextControl.h>

#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "Destinations.h"
#include "Protocol.h"
#include "SettingsFile.h"

using namespace psnip;


namespace {

enum {
	kMsgChanged = 'pchg',
	kMsgBrowse = 'pbrw',
	kMsgFolderChosen = 'pfch',
	kMsgRevert = 'prev',
	kMsgDefaults = 'pdef',
	kMsgRestartInput = 'prst',
	kMsgPollFilter = 'ppol',
};

const char* const kAfterLabels[] = {
	"Ask what to do",
	"Save directly",
	"Open in image editor",
	"Copy to clipboard",
};

}


bool
IsFilterLoaded()
{
	app_info info;
	if (be_roster->GetAppInfo("application/x-vnd.Be-input_server", &info)
			!= B_OK)
		return false;
	image_info image;
	int32 cookie = 0;
	while (get_next_image_info(info.team, &cookie, &image) == B_OK) {
		if (strstr(image.name, "PowerSnipFilter") != NULL)
			return true;
	}
	return false;
}


status_t
RestartInputServer()
{
	BMessenger inputServer("application/x-vnd.Be-input_server");
	if (!inputServer.IsValid())
		return B_ERROR;
	BMessage argv(B_ARGV_RECEIVED);
	argv.AddString("argv", "input_server");
	argv.AddString("argv", "-q");
	argv.AddInt32("argc", 2);
	return inputServer.SendMessage(&argv);
}


PreferencesWindow::PreferencesWindow(const Settings& settings)
	:
	BWindow(BRect(0, 0, 100, 100), "PowerSnip preferences", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE),
	fSettings(settings),
	fOriginal(settings),
	fFolderPanel(NULL)
{
	fFolder = new BTextControl("Folder:", "", new BMessage(kMsgChanged));
	fBrowse = new BButton("Browse" B_UTF8_ELLIPSIS, new BMessage(kMsgBrowse));
	fPattern = new BTextControl("File name:", "", new BMessage(kMsgChanged));
	fPattern->SetModificationMessage(new BMessage(kMsgChanged));
	float fieldWidth = be_plain_font->StringWidth("m") * 26;
	fFolder->TextView()->SetExplicitMinSize(BSize(fieldWidth, B_SIZE_UNSET));
	fPattern->TextView()->SetExplicitMinSize(BSize(fieldWidth, B_SIZE_UNSET));
	fPreview = new BStringView("preview", "");
	fPreview->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_2_TINT);

	BPopUpMenu* formats = new BPopUpMenu("format");
	for (int32 i = 0; i < kFormatCount; i++) {
		BMessage* message = new BMessage(kMsgChanged);
		message->AddInt32("format", i);
		formats->AddItem(new BMenuItem(FormatName(i), message));
	}
	fFormat = new BMenuField("Format:", formats);
	fQuality = new BSlider("quality", "JPEG quality", new BMessage(kMsgChanged),
		1, 100, B_HORIZONTAL);
	fQuality->SetLimitLabels("Smaller", "Better");
	fQuality->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fQuality->SetHashMarkCount(10);

	fPointer = new BCheckBox("Capture mouse pointer", new BMessage(kMsgChanged));
	fSound = new BCheckBox("Play camera sound", new BMessage(kMsgChanged));
	fMagnifier = new BCheckBox("Show magnifier", new BMessage(kMsgChanged));
	fBorder = new BCheckBox("Include window border",
		new BMessage(kMsgChanged));
	fDelay = new BTextControl("Wait before capture (ms):", "",
		new BMessage(kMsgChanged));
	for (uint32 c = 0; c < 256; c++) {
		if (c < '0' || c > '9')
			fDelay->TextView()->DisallowChar(c);
	}

	BPopUpMenu* after = new BPopUpMenu("after");
	for (int32 i = 0; i < kAfterCount; i++) {
		BMessage* message = new BMessage(kMsgChanged);
		message->AddInt32("after", i);
		after->AddItem(new BMenuItem(kAfterLabels[i], message));
	}
	fAfter = new BMenuField("After a capture:", after);

	fPrintKey = new BCheckBox("Use the Print Screen key",
		new BMessage(kMsgChanged));
	fFilterStatus = new BStringView("filter", "");
	fRestart = new BButton("Restart input_server",
		new BMessage(kMsgRestartInput));
	fRevert = new BButton("Revert", new BMessage(kMsgRevert));

	BBox* output = new BBox("output");
	output->SetLabel("Output");
	BBox* capture = new BBox("capture");
	capture->SetLabel("Capture");
	BBox* keyboard = new BBox("keyboard");
	keyboard->SetLabel("Keyboard");

	BLayoutBuilder::Grid<>(output, B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_DEFAULT_SPACING, B_USE_BIG_SPACING,
			B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.AddTextControl(fFolder, 0, 0)
		.Add(fBrowse, 2, 0)
		.AddTextControl(fPattern, 0, 1, B_ALIGN_HORIZONTAL_UNSET, 1, 2)
		.Add(fPreview, 1, 2, 2)
		.AddMenuField(fFormat, 0, 3)
		.Add(fQuality, 1, 4, 2);

	BLayoutBuilder::Group<>(capture, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_DEFAULT_SPACING, B_USE_BIG_SPACING,
			B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.Add(fPointer)
		.Add(fSound)
		.Add(fMagnifier)
		.Add(fBorder)
		.Add(fDelay)
		.Add(fAfter);

	BLayoutBuilder::Group<>(keyboard, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_DEFAULT_SPACING, B_USE_BIG_SPACING,
			B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.Add(fPrintKey)
		.AddGroup(B_HORIZONTAL)
			.Add(fFilterStatus)
			.AddGlue()
			.Add(fRestart)
		.End();

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.Add(output)
		.Add(capture)
		.Add(keyboard)
		.AddGroup(B_HORIZONTAL)
			.Add(new BButton("Defaults", new BMessage(kMsgDefaults)))
			.Add(fRevert)
			.AddGlue()
		.End();

	_SetControls(fSettings);
	_UpdateFilterStatus();

	BRect frame = LoadWindowFrame("preferences", BRect());
	if (frame.IsValid())
		MoveTo(frame.LeftTop());
	else
		CenterOnScreen();
	MoveOnScreen();
}


PreferencesWindow::~PreferencesWindow()
{
	delete fFolderPanel;
}


bool
PreferencesWindow::QuitRequested()
{
	SaveWindowFrame("preferences", Frame());
	return true;
}


void
PreferencesWindow::_SetControls(const Settings& s)
{
	fFolder->SetText(s.outputFolder.empty() ? OutputFolder(s).Path()
		: s.outputFolder.c_str());
	fPattern->SetText(s.fileNamePattern.c_str());
	if (BMenuItem* item = fFormat->Menu()->ItemAt(s.format))
		item->SetMarked(true);
	fQuality->SetValue(s.jpegQuality);
	fQuality->SetEnabled(s.format == kFormatJPEG);
	fPointer->SetValue(s.captureMousePointer);
	fSound->SetValue(s.playSound);
	fMagnifier->SetValue(s.showMagnifier);
	fBorder->SetValue(s.includeWindowBorder);
	BString delay;
	delay << s.delayMs;
	fDelay->SetText(delay.String());
	if (BMenuItem* item = fAfter->Menu()->ItemAt(s.afterCapture))
		item->SetMarked(true);
	fPrintKey->SetValue(s.usePrintKey);
	_UpdatePreview();
}


void
PreferencesWindow::_ReadControls()
{
	Settings& s = fSettings;
	BString folder(fFolder->Text());
	folder.Trim();
	// the default folder stays "" so it follows the Desktop
	Settings defaults;
	s.outputFolder = folder == OutputFolder(defaults).Path() ? ""
		: folder.String();
	s.fileNamePattern = fPattern->Text();
	s.format = fFormat->Menu()->IndexOf(fFormat->Menu()->FindMarked());
	s.jpegQuality = fQuality->Value();
	s.captureMousePointer = fPointer->Value() == B_CONTROL_ON;
	s.playSound = fSound->Value() == B_CONTROL_ON;
	s.showMagnifier = fMagnifier->Value() == B_CONTROL_ON;
	s.includeWindowBorder = fBorder->Value() == B_CONTROL_ON;
	s.delayMs = atoi(fDelay->Text());
	s.afterCapture = fAfter->Menu()->IndexOf(fAfter->Menu()->FindMarked());
	s.usePrintKey = fPrintKey->Value() == B_CONTROL_ON;
	s.Validate();
	fQuality->SetEnabled(s.format == kFormatJPEG);
}


void
PreferencesWindow::_Apply()
{
	BMessage all;
	SettingsToMessage(fSettings, all);
	BMessage message(kMsgSetSetting);
	message.AddMessage(kFieldSettings, &all);
	be_app->PostMessage(&message);
}


void
PreferencesWindow::_UpdatePreview()
{
	BMessage info;
	info.AddString(kInfoSource, "window");
	info.AddString(kInfoTitle, "Terminal");
	info.AddInt64(kInfoWhen, (int64)time(NULL));
	Settings preview = fSettings;
	preview.fileNamePattern = fPattern->Text();
	preview.Validate();
	BString text("Example: ");
	text << SuggestedFileName(info, preview);
	fPreview->SetText(text.String());
}


void
PreferencesWindow::_UpdateFilterStatus()
{
	bool loaded = IsFilterLoaded();
#ifdef APP_VOS
	// input_server on V\OS loads a newly installed filter by itself, and
	// restarting it mid-session strands the pointer: no restart button.
	fFilterStatus->SetText(loaded ? "The keyboard filter is active."
		: "The keyboard filter is not loaded.");
	if (!fRestart->IsHidden(fRestart))
		fRestart->Hide();
#else
	fFilterStatus->SetText(loaded ? "The keyboard filter is active."
		: "The keyboard filter loads when input_server restarts.");
	fRestart->SetEnabled(!loaded);
#endif
}


void
PreferencesWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgChanged:
			_ReadControls();
			_UpdatePreview();
			_Apply();
			break;

		case kMsgBrowse:
			if (fFolderPanel == NULL) {
				BMessenger target(this);
				fFolderPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL,
					B_DIRECTORY_NODE, false, new BMessage(kMsgFolderChosen));
				fFolderPanel->Window()->SetTitle("Choose the output folder");
				fFolderPanel->SetButtonLabel(B_DEFAULT_BUTTON, "Select");
			}
			fFolderPanel->SetPanelDirectory(fFolder->Text());
			fFolderPanel->Show();
			break;

		case kMsgFolderChosen:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK) {
				BPath path(&ref);
				fFolder->SetText(path.Path());
				_ReadControls();
				_Apply();
			}
			break;
		}

		case kMsgRevert:
			fSettings = fOriginal;
			_SetControls(fSettings);
			_Apply();
			break;

		case kMsgDefaults:
		{
			Settings defaults;
			// keep what isn't a preference
			defaults.lastRegion = fSettings.lastRegion;
			defaults.lastCaptureFolder = fSettings.lastCaptureFolder;
			defaults.counter = fSettings.counter;
			fSettings = defaults;
			_SetControls(fSettings);
			_Apply();
			break;
		}

		case kMsgRestartInput:
		{
			BAlert* alert = new BAlert("Restart input_server",
				"PowerSnip's keyboard filter loads when input_server starts. "
				"Restart it now? The keyboard and mouse stop for a moment.",
				"Cancel", "Restart", NULL, B_WIDTH_AS_USUAL, B_IDEA_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			if (alert->Go() == 1) {
				RestartInputServer();
				// look again while it comes back
				BMessage poll(kMsgPollFilter);
				BMessageRunner::StartSending(BMessenger(this), &poll, 1000000,
					5);
			}
			break;
		}

		case kMsgShowPreferences:
			Activate();
			break;

		case kMsgPollFilter:
			_UpdateFilterStatus();
			break;

		case kMsgSettingsChanged:
		{
			// changed elsewhere (the Deskbar's quick preferences)
			BMessage all;
			if (message->FindMessage(kFieldSettings, &all) == B_OK) {
				SettingsFromMessage(all, fSettings);
				_SetControls(fSettings);
			}
			break;
		}

		default:
			BWindow::MessageReceived(message);
	}
}
