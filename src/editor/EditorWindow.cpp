/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "EditorWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <CheckBox.h>
#include <Clipboard.h>
#include <ControlLook.h>
#include <File.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Screen.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <TextControl.h>
#include <TranslationUtils.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <algorithm>
#include <string>

#include "CanvasView.h"
#include "Destinations.h"
#include "DocumentFile.h"
#include "EditorSettings.h"
#include "PowerSnipApp.h"
#include "PropertyBar.h"
#include "Protocol.h"
#include "Renderer.h"
#include "Settings.h"
#include "SettingsFile.h"
#include "ToolIcons.h"


using psnip::Element;


namespace {

const char* const kWindowName = "editor";
const char* const kUntitledTitle = "PowerSnip image editor";


psnip::Settings
CurrentSettings()
{
	psnip::Settings settings;
	PowerSnipApp* app = dynamic_cast<PowerSnipApp*>(be_app);
	if (app != NULL && app->Lock()) {
		settings = app->Settings();
		app->Unlock();
	}
	return settings;
}


BString
LeafOf(const char* path)
{
	const char* slash = strrchr(path, '/');
	return BString(slash != NULL ? slash + 1 : path);
}


BString
ExtensionOf(const char* path)
{
	BString leaf = LeafOf(path);
	int32 dot = leaf.FindLast('.');
	if (dot <= 0)
		return BString();
	BString extension;
	leaf.CopyInto(extension, dot + 1, leaf.Length() - dot - 1);
	extension.ToLower();
	return extension;
}


void
ShowError(const char* text)
{
	BAlert* alert = new BAlert("PowerSnip", text, "OK", NULL, NULL,
		B_WIDTH_AS_USUAL, B_STOP_ALERT);
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go(NULL);
}


const char*
PropertyName(int32 property)
{
	switch (property) {
		case kPropLineWidth:		return "Change line thickness";
		case kPropLineColor:		return "Change color";
		case kPropFillColor:		return "Change fill color";
		case kPropShadow:			return "Change shadow";
		case kPropArrowHeads:		return "Change arrowheads";
		case kPropFontFamily:		return "Change font";
		case kPropFontSize:			return "Change font size";
		case kPropBold:				return "Change bold";
		case kPropItalic:			return "Change italic";
		case kPropAlignment:		return "Change alignment";
		case kPropHighlightMode:
		case kPropObfuscateMode:	return "Change mode";
		case kPropPixelSize:		return "Change pixel size";
		case kPropBlurRadius:		return "Change blur radius";
		case kPropBrightness:		return "Change brightness";
		case kPropMagnification:	return "Change magnification";
	}
	return "Change property";
}


/*!	Sets one property on an element. Returns false when it doesn't apply
	to that kind of element.
*/
bool
SetProperty(Element& e, int32 property, int32 value, uint32 color,
	const char* string)
{
	switch (property) {
		case kPropLineWidth:
			if (e.IsFilter() || e.type == psnip::kCounter)
				return false;
			e.lineWidth = std::max<int32>(e.HasText() ? 0 : 1,
				std::min<int32>(value, 99));
			return true;
		case kPropLineColor:
			if (e.IsFilter())
				return false;
			e.lineColor = color;
			return true;
		case kPropFillColor:
			if (e.IsLineLike() || e.type == psnip::kFreehand
				|| e.type == psnip::kObfuscate)
				return false;
			e.fillColor = color;
			return true;
		case kPropShadow:
			if (e.IsFilter())
				return false;
			e.shadow = value != 0;
			return true;
		case kPropArrowHeads:
			if (!e.IsLineLike())
				return false;
			e.arrowHeads = value & 3;
			return true;
		case kPropFontFamily:
			if (!e.HasText() && e.type != psnip::kCounter)
				return false;
			e.fontFamily = string != NULL ? string : "";
			return true;
		case kPropFontSize:
			if (!e.HasText())
				return false;
			e.fontSize = std::max<int32>(4, std::min<int32>(value, 400));
			return true;
		case kPropBold:
			if (!e.HasText() && e.type != psnip::kCounter)
				return false;
			e.bold = value != 0;
			return true;
		case kPropItalic:
			if (!e.HasText())
				return false;
			e.italic = value != 0;
			return true;
		case kPropAlignment:
			if (!e.HasText())
				return false;
			e.alignment = std::max<int32>(0, std::min<int32>(value, 2));
			return true;
		case kPropHighlightMode:
			if (e.type != psnip::kHighlight)
				return false;
			e.mode = std::max<int32>(0, std::min<int32>(value, 3));
			return true;
		case kPropObfuscateMode:
			if (e.type != psnip::kObfuscate)
				return false;
			e.mode = std::max<int32>(0, std::min<int32>(value, 1));
			return true;
		case kPropPixelSize:
			if (e.type != psnip::kObfuscate)
				return false;
			e.pixelSize = std::max<int32>(2, std::min<int32>(value, 200));
			return true;
		case kPropBlurRadius:
			if (!e.IsFilter())
				return false;
			// area highlights may have no blur at all
			e.blurRadius = std::max<int32>(e.type == psnip::kHighlight ? 0 : 1,
				std::min<int32>(value, 100));
			return true;
		case kPropBrightness:
			if (e.type != psnip::kHighlight)
				return false;
			e.brightness = std::max<int32>(0, std::min<int32>(value, 100));
			return true;
		case kPropMagnification:
			if (e.type != psnip::kHighlight)
				return false;
			e.magnification = std::max<int32>(2, std::min<int32>(value, 16));
			return true;
	}
	return false;
}


// #pragma mark - ResizeWindow


enum {
	kMsgResizeWidth		= 'RZwd',
	kMsgResizeHeight	= 'RZht',
	kMsgResizeOK		= 'RZok'
};


//!	Asks for the new image size; sends kMsgEditorDoResize to the editor.
class ResizeWindow : public BWindow {
public:
	ResizeWindow(BWindow* editor, int32 width, int32 height)
		:
		BWindow(BRect(0, 0, 10, 10), "Resize image", B_TITLED_WINDOW_LOOK,
			B_MODAL_SUBSET_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE
				| B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
				| B_CLOSE_ON_ESCAPE),
		fEditor(editor),
		fWidth(width),
		fHeight(height),
		fAspect((float)width / std::max<int32>(1, height))
	{
		AddToSubset(editor);
		fWidthControl = _Number("Width:", width, kMsgResizeWidth);
		fHeightControl = _Number("Height:", height, kMsgResizeHeight);
		fKeepAspect = new BCheckBox("aspect", "Keep proportions", NULL);
		fKeepAspect->SetValue(B_CONTROL_ON);
		BButton* ok = new BButton("ok", "Resize", new BMessage(kMsgResizeOK));
		BButton* cancel = new BButton("cancel", "Cancel",
			new BMessage(B_QUIT_REQUESTED));
		BLayoutBuilder::Group<>(this, B_VERTICAL)
			.SetInsets(B_USE_WINDOW_SPACING)
			.AddGrid()
				.AddTextControl(fWidthControl, 0, 0)
				.AddTextControl(fHeightControl, 0, 1)
			.End()
			.Add(fKeepAspect)
			.AddGroup(B_HORIZONTAL)
				.AddGlue()
				.Add(cancel)
				.Add(ok)
			.End();
		ok->MakeDefault(true);
		CenterIn(editor->Frame());
	}

	void MessageReceived(BMessage* message) override
	{
		switch (message->what) {
			case kMsgResizeWidth:
			{
				// a value the program set comes back here too: act only on
				// real changes (porting.md: the BTextControl trap)
				int32 width = atoi(fWidthControl->Text());
				if (width <= 0 || width == fWidth)
					break;
				fWidth = width;
				if (fKeepAspect->Value() == B_CONTROL_ON) {
					fHeight = std::max<int32>(1, (int32)(width / fAspect + 0.5));
					_Set(fHeightControl, fHeight);
				}
				break;
			}
			case kMsgResizeHeight:
			{
				int32 height = atoi(fHeightControl->Text());
				if (height <= 0 || height == fHeight)
					break;
				fHeight = height;
				if (fKeepAspect->Value() == B_CONTROL_ON) {
					fWidth = std::max<int32>(1, (int32)(height * fAspect + 0.5));
					_Set(fWidthControl, fWidth);
				}
				break;
			}
			case kMsgResizeOK:
			{
				int32 width = atoi(fWidthControl->Text());
				int32 height = atoi(fHeightControl->Text());
				if (width < 1 || height < 1 || width > 32768
					|| height > 32768)
					break;
				BMessage resize(kMsgEditorDoResize);
				resize.AddInt32("width", width);
				resize.AddInt32("height", height);
				fEditor->PostMessage(&resize);
				Quit();
				break;
			}
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	BTextControl* _Number(const char* label, int32 value, uint32 what)
	{
		BString text;
		text << value;
		BTextControl* control = new BTextControl(label, label, text.String(),
			NULL);
		control->SetModificationMessage(new BMessage(what));
		for (uint32 c = 1; c < 256; c++) {
			if (c < '0' || c > '9')
				control->TextView()->DisallowChar(c);
		}
		return control;
	}

	void _Set(BTextControl* control, int32 value)
	{
		BString text;
		text << value;
		control->SetText(text.String());
	}

	BWindow*		fEditor;
	int32			fWidth;
	int32			fHeight;
	float			fAspect;
	BTextControl*	fWidthControl;
	BTextControl*	fHeightControl;
	BCheckBox*		fKeepAspect;
};


//!	Registers the .powersnip type the first time one is saved, so Tracker
//	shows its name and opens it with PowerSnip.
void
_InstallDocumentType()
{
	BMimeType type(POWERSNIP_DOCUMENT_TYPE);
	if (type.IsInstalled())
		return;
	if (type.Install() != B_OK)
		return;
	type.SetShortDescription("PowerSnip document");
	type.SetLongDescription("PowerSnip screenshot with editable objects");
	type.SetPreferredApp(kAppSignature);
	BMessage extensions;
	extensions.AddString("extensions", kDocumentExtension);
	type.SetFileExtensions(&extensions);
}


struct PrintJob {
	BBitmap*	bitmap;
	BString		name;
};


status_t
PrintThread(void* data)
{
	PrintJob* job = (PrintJob*)data;
	PrintBitmap(job->bitmap, job->name.String());
	delete job->bitmap;
	delete job;
	return B_OK;
}

}	// namespace


// #pragma mark - EditorWindow


EditorWindow::EditorWindow(BBitmap* capture, const BMessage& captureInfo)
	:
	BWindow(BRect(100, 100, 800, 600), kUntitledTitle, B_DOCUMENT_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fCaptureInfo(captureInfo),
	fExported(false),
	fQuitAfterSave(false),
	fSavePanel(NULL),
	fOpenPanel(NULL)
{
	fDocument.SetImage(Renderer::ImageFromBitmap(capture));
	delete capture;
	const char* source;
	const char* path;
	if (fCaptureInfo.FindString(kInfoSource, &source) == B_OK
		&& strcmp(source, "file") == 0
		&& fCaptureInfo.FindString(kInfoPath, &path) == B_OK) {
		fPath = path;
		fExported = true;
	}
	_Init();
}


EditorWindow::EditorWindow(const BMessage& captureInfo)
	:
	BWindow(BRect(100, 100, 800, 600), kUntitledTitle, B_DOCUMENT_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fCaptureInfo(captureInfo),
	fExported(true),
	fQuitAfterSave(false),
	fSavePanel(NULL),
	fOpenPanel(NULL)
{
	// the caller fills fDocument and calls _Init()
}


EditorWindow::~EditorWindow()
{
	delete fSavePanel;
	delete fOpenPanel;
}


void
EditorWindow::_Init()
{
	fCanvas = new CanvasView(&fDocument);
	fCanvas->SetExplicitMinSize(BSize(120, 120));
	fScroller = new BScrollView("scroller", fCanvas, 0, true, true,
		B_NO_BORDER);
	fPropertyBar = new PropertyBar();

	BMenuBar* menuBar = new BMenuBar("menu");
	_BuildMenus(menuBar);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.Add(_BuildToolbar())
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fPropertyBar)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL, 0)
			.Add(_BuildToolStrip())
			.Add(new BSeparatorView(B_VERTICAL))
			.Add(fScroller, 10)
		.End()
		.Add(_BuildStatusBar());

	AddShortcut('+', B_COMMAND_KEY, new BMessage(kMsgEditorZoomIn));
	AddShortcut('=', B_COMMAND_KEY, new BMessage(kMsgEditorZoomIn));
	AddShortcut('-', B_COMMAND_KEY, new BMessage(kMsgEditorZoomOut));
	BMessage* actual = new BMessage(kMsgEditorZoom);
	actual->AddFloat("zoom", 1);
	AddShortcut('0', B_COMMAND_KEY, actual);

	// window size: the image plus the bars, at most most of the screen
	BRect screen = BScreen(this).Frame();
	BSize preferred = GetLayout()->PreferredSize();
	float chromeWidth = preferred.width + 1;
	float chromeHeight = preferred.height + 1;
	float width = std::min(screen.Width() * 0.85f,
		std::max(560.0f, fDocument.Width() + chromeWidth + 20));
	float height = std::min(screen.Height() * 0.85f,
		std::max(420.0f, fDocument.Height() + chromeHeight + 20));
	BRect frame(0, 0, width, height);
	frame.OffsetTo(screen.left + (screen.Width() - width) / 2,
		screen.top + (screen.Height() - height) / 2 - 20);
	frame = LoadWindowFrame(kWindowName, frame);
	if (!screen.Contains(frame.LeftTop()))
		frame.OffsetTo(screen.LeftTop() + BPoint(50, 50));
	MoveTo(frame.LeftTop());
	ResizeTo(frame.Width(), frame.Height());

	fPropertyBar->SetTarget(BMessenger(this));
	_SetTool(kToolSelect);
	_UpdateTitle();
	_DocumentChanged();
	fCanvas->MakeFocus(true);

	// zoom to fit once the layout has sized the canvas
	BMessage fit(kMsgEditorZoom);
	fit.AddFloat("zoom", 0);
	fit.AddBool("shrink only", true);
	PostMessage(&fit);
}


// #pragma mark - building


static BMenuItem*
Item(const char* label, uint32 what, char shortcut = 0, uint32 modifiers = 0)
{
	return new BMenuItem(label, new BMessage(what), shortcut, modifiers);
}


void
EditorWindow::_BuildMenus(BMenuBar* bar)
{
	BMenu* file = new BMenu("File");
	file->AddItem(Item("Open" B_UTF8_ELLIPSIS, kMsgEditorOpen, 'O'));
	file->AddItem(Item("Open image from clipboard", kMsgEditorOpenClipboard));
	file->AddSeparatorItem();
	file->AddItem(Item("Save", kMsgEditorSave, 'S'));
	file->AddItem(Item("Save as" B_UTF8_ELLIPSIS, kMsgEditorSaveAs, 'S',
		B_SHIFT_KEY));
	file->AddSeparatorItem();
	file->AddItem(Item("Copy image to clipboard", kMsgEditorCopyImage, 'C',
		B_SHIFT_KEY));
	file->AddItem(Item("Print" B_UTF8_ELLIPSIS, kMsgEditorPrint, 'P'));
	file->AddSeparatorItem();
	file->AddItem(Item("Close", B_QUIT_REQUESTED, 'W'));
	bar->AddItem(file);

	BMenu* edit = new BMenu("Edit");
	edit->AddItem(fUndoItem = Item("Undo", kMsgEditorUndo, 'Z'));
	edit->AddItem(fRedoItem = Item("Redo", kMsgEditorRedo, 'Z', B_SHIFT_KEY));
	edit->AddSeparatorItem();
	edit->AddItem(Item("Cut", kMsgEditorCut, 'X'));
	edit->AddItem(Item("Copy", kMsgEditorCopy, 'C'));
	edit->AddItem(Item("Paste", kMsgEditorPaste, 'V'));
	edit->AddItem(Item("Duplicate", kMsgEditorDuplicate, 'D'));
	edit->AddItem(Item("Delete", kMsgEditorDelete));
	edit->AddSeparatorItem();
	edit->AddItem(Item("Select all", kMsgEditorSelectAll, 'A'));
	edit->AddItem(Item("Select none", kMsgEditorSelectNone));
	bar->AddItem(edit);

	BMenu* object = new BMenu("Object");
	static const struct { const char* label; int32 tool; } kTools[] = {
		{ "Add rectangle", kToolRectangle },
		{ "Add ellipse", kToolEllipse },
		{ "Add line", kToolLine },
		{ "Add arrow", kToolArrow },
		{ "Draw freehand", kToolFreehand },
		{ "Add text box", kToolText },
		{ "Add speech bubble", kToolBubble },
		{ "Add step number", kToolCounter },
		{ "Highlight", kToolHighlight },
		{ "Obfuscate", kToolObfuscate },
		{ "Crop", kToolCrop }
	};
	for (const auto& entry : kTools) {
		BMessage* message = new BMessage(kMsgEditorTool);
		message->AddInt32("tool", entry.tool);
		object->AddItem(new BMenuItem(entry.label, message));
	}
	object->AddSeparatorItem();
	BMenu* arrange = new BMenu("Arrange");
	static const char* const kArrange[] = {
		"Bring to front", "Bring forward", "Send backward", "Send to back"
	};
	for (int32 i = 0; i < 4; i++) {
		BMessage* message = new BMessage(kMsgEditorArrange);
		message->AddInt32("how", i);
		arrange->AddItem(new BMenuItem(kArrange[i], message));
	}
	object->AddItem(arrange);
	object->AddSeparatorItem();
	object->AddItem(Item("Auto crop", kMsgEditorAutoCrop));
	object->AddItem(Item("Resize image" B_UTF8_ELLIPSIS,
		kMsgEditorResizeImage));
	BMessage* rotate = new BMessage(kMsgEditorRotate);
	rotate->AddBool("clockwise", true);
	object->AddItem(new BMenuItem("Rotate clockwise", rotate));
	rotate = new BMessage(kMsgEditorRotate);
	rotate->AddBool("clockwise", false);
	object->AddItem(new BMenuItem("Rotate counterclockwise", rotate));
	BMessage* flip = new BMessage(kMsgEditorFlip);
	flip->AddBool("horizontal", true);
	object->AddItem(new BMenuItem("Flip horizontally", flip));
	flip = new BMessage(kMsgEditorFlip);
	flip->AddBool("horizontal", false);
	object->AddItem(new BMenuItem("Flip vertically", flip));
	BMenu* effects = new BMenu("Effects");
	static const char* const kEffects[] = {
		"Add border", "Add drop shadow", "Torn edges", "Grayscale", "Invert"
	};
	for (int32 i = 0; i < 5; i++) {
		BMessage* message = new BMessage(kMsgEditorEffect);
		message->AddInt32("effect", i);
		effects->AddItem(new BMenuItem(kEffects[i], message));
	}
	object->AddItem(effects);
	bar->AddItem(object);

	BMenu* help = new BMenu("Help");
	help->AddItem(Item("PowerSnip help", kMsgEditorHelp));
	BMenuItem* about = Item("About PowerSnip" B_UTF8_ELLIPSIS,
		B_ABOUT_REQUESTED);
	about->SetTarget(be_app);
	help->AddItem(about);
	bar->AddItem(help);
}


static float
IconSize()
{
	return be_control_look->ComposeIconSize(16).Width() + 1;
}


static BButton*
ToolbarButton(const char* name, int32 icon, const char* tip, BMessage* message,
	bool toggle = false)
{
	BButton* button = new BButton(name, NULL, message);
	float size = IconSize();
	BBitmap* bitmap = CreateIcon(icon, size);
	if (bitmap != NULL) {
		button->SetIcon(bitmap);
		delete bitmap;
	}
	button->SetFlat(true);
	button->SetToolTip(tip);
	if (toggle)
		button->SetBehavior(BButton::B_TOGGLE_BEHAVIOR);
	float edge = size + 8;
	button->SetExplicitSize(BSize(edge - 1, edge - 1));
	button->SetFlags(button->Flags() & ~B_NAVIGABLE);
	return button;
}


BView*
EditorWindow::_BuildToolbar()
{
	BGroupView* bar = new BGroupView("toolbar", B_HORIZONTAL, 0);
	bar->GroupLayout()->SetInsets(2, 1, 2, 1);
	auto add = [&](const char* name, int32 icon, const char* tip,
			uint32 what) {
		BButton* button = ToolbarButton(name, icon, tip, new BMessage(what));
		bar->GroupLayout()->AddView(button);
		return button;
	};
	auto separator = [&]() {
		BSeparatorView* separator = new BSeparatorView(B_VERTICAL);
		bar->GroupLayout()->AddView(separator);
	};
	add("save", kIconSave, "Save", kMsgEditorSave);
	add("copy image", kIconCopyImage, "Copy image to clipboard",
		kMsgEditorCopyImage);
	add("print", kIconPrint, "Print", kMsgEditorPrint);
	separator();
	add("cut", kIconCut, "Cut", kMsgEditorCut);
	add("copy", kIconCopy, "Copy", kMsgEditorCopy);
	add("paste", kIconPaste, "Paste", kMsgEditorPaste);
	add("delete", kIconDelete, "Delete", kMsgEditorDelete);
	fUndoButton = add("undo", kIconUndo, "Undo", kMsgEditorUndo);
	fRedoButton = add("redo", kIconRedo, "Redo", kMsgEditorRedo);
	separator();
	BMessage* front = new BMessage(kMsgEditorArrange);
	front->AddInt32("how", 0);
	bar->GroupLayout()->AddView(ToolbarButton("front", kIconToFront,
		"Bring to front", front));
	BMessage* back = new BMessage(kMsgEditorArrange);
	back->AddInt32("how", 3);
	bar->GroupLayout()->AddView(ToolbarButton("back", kIconToBack,
		"Send to back", back));
	separator();
	add("zoom out", kIconZoomOut, "Zoom out", kMsgEditorZoomOut);
	add("zoom in", kIconZoomIn, "Zoom in", kMsgEditorZoomIn);
	bar->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	return bar;
}


BView*
EditorWindow::_BuildToolStrip()
{
	static const char* const kTips[kToolCount] = {
		"Select (Esc)", "Rectangle (R)", "Ellipse (E)", "Line (L)",
		"Arrow (A)", "Freehand (F)", "Text (T)", "Speech bubble (S)",
		"Step number (I)", "Highlight (H)", "Obfuscate (O)", "Crop (C)"
	};
	BGroupView* strip = new BGroupView("tools", B_VERTICAL, 0);
	strip->GroupLayout()->SetInsets(2, 2, 2, 2);
	for (int32 tool = 0; tool < kToolCount; tool++) {
		BMessage* message = new BMessage(kMsgEditorTool);
		message->AddInt32("tool", tool);
		BString name;
		name.SetToFormat("tool %" B_PRId32, tool);
		fToolButtons[tool] = ToolbarButton(name.String(), kIconSelect + tool,
			kTips[tool], message, true);
		strip->GroupLayout()->AddView(fToolButtons[tool]);
		if (tool == kToolSelect || tool == kToolCounter)
			strip->GroupLayout()->AddView(new BSeparatorView(B_HORIZONTAL));
	}
	strip->GroupLayout()->AddView(new BSeparatorView(B_HORIZONTAL));
	BMessage* left = new BMessage(kMsgEditorRotate);
	left->AddBool("clockwise", false);
	strip->GroupLayout()->AddView(ToolbarButton("rotate left",
		kIconRotateLeft, "Rotate counterclockwise", left));
	BMessage* right = new BMessage(kMsgEditorRotate);
	right->AddBool("clockwise", true);
	strip->GroupLayout()->AddView(ToolbarButton("rotate right",
		kIconRotateRight, "Rotate clockwise", right));
	strip->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	return strip;
}


BView*
EditorWindow::_BuildStatusBar()
{
	fSizeView = new BStringView("size", "");
	fStatusView = new BStringView("status", "");
	fStatusView->SetExplicitMinSize(BSize(50, B_SIZE_UNSET));
	fStatusView->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fStatusView->SetTruncation(B_TRUNCATE_MIDDLE);

	BPopUpMenu* zoomMenu = new BPopUpMenu("100%");
	static const float kZooms[] = { 0, 0.25, 0.5, 1, 2, 4, 8 };
	for (float zoom : kZooms) {
		BString label;
		if (zoom == 0)
			label = "Fit window";
		else
			label.SetToFormat("%d%%", (int)(zoom * 100));
		BMessage* message = new BMessage(kMsgEditorZoom);
		message->AddFloat("zoom", zoom);
		zoomMenu->AddItem(new BMenuItem(label.String(), message));
	}
	fZoomField = new BMenuField("zoom", NULL, zoomMenu);
	fZoomField->SetExplicitMaxSize(fZoomField->PreferredSize());

	BGroupView* bar = new BGroupView("status bar", B_HORIZONTAL,
		B_USE_SMALL_SPACING);
	BLayoutBuilder::Group<>(bar)
		.SetInsets(B_USE_SMALL_SPACING, 1, B_USE_SMALL_SPACING, 1)
		.Add(fSizeView)
		.Add(new BSeparatorView(B_VERTICAL))
		.Add(fStatusView)
		.Add(fZoomField);
	BGroupView* wrapper = new BGroupView(B_VERTICAL, 0);
	BLayoutBuilder::Group<>(wrapper)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(bar);
	return wrapper;
}


// #pragma mark - opening


status_t
EditorWindow::OpenFile(const entry_ref& ref)
{
	BPath path(&ref);
	BFile file(&ref, B_READ_ONLY);
	status_t status = file.InitCheck();
	if (status != B_OK) {
		BString text;
		text.SetToFormat("PowerSnip couldn't open \"%s\": %s", ref.name,
			strerror(status));
		ShowError(text.String());
		return status;
	}

	// a .powersnip document?
	char magic[32] = {};
	file.ReadAt(0, magic, strlen(psnip::kDocumentMagic));
	if (strncmp(magic, psnip::kDocumentMagic,
			strlen(psnip::kDocumentMagic)) == 0) {
		off_t size = 0;
		file.GetSize(&size);
		std::string data;
		data.resize(size);
		if (file.ReadAt(0, &data[0], size) != size)
			status = B_IO_ERROR;
		BMessage info;
		info.AddString(kInfoSource, "file");
		info.AddString(kInfoTitle, ref.name);
		info.AddString(kInfoPath, path.Path());
		EditorWindow* window = new EditorWindow(info);
		std::string error;
		if (status != B_OK
			|| !psnip::ParseDocument(data, window->fDocument, &error)) {
			window->Lock();
			window->Quit();
			BString text;
			text.SetToFormat("PowerSnip couldn't open \"%s\". %s", ref.name,
				error.empty() ? strerror(status) : error.c_str());
			ShowError(text.String());
			return B_BAD_DATA;
		}
		window->fPath = path.Path();
		window->_Init();
		window->Show();
		return B_OK;
	}

	BBitmap* bitmap = BTranslationUtils::GetBitmap(&ref);
	if (bitmap == NULL) {
		BString text;
		text.SetToFormat("PowerSnip couldn't open \"%s\": it isn't an image "
			"PowerSnip can read.", ref.name);
		ShowError(text.String());
		return B_BAD_DATA;
	}
	BMessage info;
	info.AddString(kInfoSource, "file");
	info.AddString(kInfoTitle, ref.name);
	info.AddString(kInfoPath, path.Path());
	info.AddInt64(kInfoWhen, (int64)time(NULL));
	(new EditorWindow(bitmap, info))->Show();
	return B_OK;
}


void
EditorWindow::OpenClipboard()
{
	BBitmap* bitmap = BitmapFromClipboard();
	if (bitmap == NULL) {
		ShowError("There is no image on the clipboard.");
		return;
	}
	BMessage info;
	info.AddString(kInfoSource, "clipboard");
	info.AddInt64(kInfoWhen, (int64)time(NULL));
	(new EditorWindow(bitmap, info))->Show();
}


void
EditorWindow::_OpenPanel()
{
	if (fOpenPanel == NULL) {
		fOpenPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this), NULL,
			B_FILE_NODE, true);
		fOpenPanel->Window()->SetTitle("PowerSnip: Open");
	}
	if (!fPath.IsEmpty()) {
		BPath parent(fPath.String());
		if (parent.GetParent(&parent) == B_OK)
			fOpenPanel->SetPanelDirectory(parent.Path());
	}
	fOpenPanel->Show();
}


// #pragma mark - state


void
EditorWindow::_SetTool(int32 tool)
{
	if (tool < 0 || tool >= kToolCount)
		return;
	fCanvas->SetTool(tool);
	if (tool == kToolCrop) {
		EditorSettings& settings = EditorSettings::Default();
		settings.Lock();
		fCanvas->SetCropMode(settings.CropMode());
		settings.Unlock();
	}
	for (int32 i = 0; i < kToolCount; i++)
		fToolButtons[i]->SetValue(i == tool ? B_CONTROL_ON : B_CONTROL_OFF);
	_SelectionChanged();
}


void
EditorWindow::_DocumentChanged()
{
	fCanvas->DocumentChanged();
	fUndoButton->SetEnabled(fDocument.CanUndo());
	fRedoButton->SetEnabled(fDocument.CanRedo());
	BString undo = "Undo";
	if (fDocument.CanUndo()) {
		BString name = fDocument.UndoName().c_str();
		name.ToLower();
		undo << " " << name;
	}
	BString redo = "Redo";
	if (fDocument.CanRedo()) {
		BString name = fDocument.RedoName().c_str();
		name.ToLower();
		redo << " " << name;
	}
	fUndoItem->SetLabel(undo.String());
	fRedoItem->SetLabel(redo.String());
	fUndoItem->SetEnabled(fDocument.CanUndo());
	fRedoItem->SetEnabled(fDocument.CanRedo());
	_UpdateStatus();
	_SelectionChanged();
}


void
EditorWindow::_SelectionChanged()
{
	int32 tool = fCanvas->Tool();
	Element properties;
	bool show = false;
	const std::vector<int32_t>& selection = fDocument.Selection();
	if (!selection.empty() && tool != kToolCrop) {
		if (const Element* e = fDocument.FindElement(selection[0])) {
			properties = *e;
			show = true;
		}
	}
	if (!show && tool != kToolSelect && tool != kToolCrop) {
		EditorSettings& settings = EditorSettings::Default();
		settings.Lock();
		properties = settings.Template(tool);
		settings.Unlock();
		show = true;
	}
	EditorSettings& settings = EditorSettings::Default();
	settings.Lock();
	int32 cropMode = settings.CropMode();
	settings.Unlock();
	fPropertyBar->Update(tool, properties, show, cropMode,
		fCanvas->HasCropRect(), fDocument.CounterStart());
}


void
EditorWindow::_UpdateTitle()
{
	if (fPath.IsEmpty()) {
		SetTitle(kUntitledTitle);
		return;
	}
	BString title = LeafOf(fPath.String());
	title << " - " << kUntitledTitle;
	SetTitle(title.String());
}


void
EditorWindow::_UpdateStatus()
{
	BString size;
	size.SetToFormat("%d × %d", fDocument.Width(), fDocument.Height());
	fSizeView->SetText(size.String());

	BMenuItem* marked = NULL;
	BString label;
	label.SetToFormat("%d%%", (int)(fCanvas->Zoom() * 100 + 0.5));
	for (int32 i = 0; BMenuItem* item = fZoomField->Menu()->ItemAt(i); i++) {
		if (label == item->Label())
			marked = item;
	}
	if (marked != NULL)
		marked->SetMarked(true);
	else if (BMenuItem* item = fZoomField->Menu()->FindMarked())
		item->SetMarked(false);
	fZoomField->MenuItem()->SetLabel(label.String());
}


void
EditorWindow::_SetStatusMessage(const char* message)
{
	char time[16];
	time_t now = ::time(NULL);
	strftime(time, sizeof(time), "%H:%M:%S", localtime(&now));
	BString text;
	text << time << " - " << message;
	fStatusView->SetText(text.String());
}


// #pragma mark - editing


void
EditorWindow::_ApplyProperty(BMessage* message)
{
	int32 property;
	if (message->FindInt32("property", &property) != B_OK)
		return;
	int32 value = message->GetInt32("value", 0);
	uint32 color = message->GetUInt32("color", 0);
	const char* string = message->GetString("string", NULL);

	EditorSettings& settings = EditorSettings::Default();
	if (property == kPropCropMode) {
		settings.Lock();
		settings.SetCropMode(value);
		settings.Unlock();
		fCanvas->SetCropMode(value);
		_SelectionChanged();
		return;
	}
	psnip::DocumentState before = fDocument.Snapshot();
	if (property == kPropCounterStart) {
		fDocument.SetCounterStart(std::max<int32>(0, value));
		fDocument.Commit("Change start number", before, "prop counter");
		_DocumentChanged();
		return;
	}

	BString mergeKey;
	mergeKey << "prop " << property;
	settings.Lock();
	const std::vector<int32_t>& selection = fDocument.Selection();
	for (int32_t id : selection) {
		Element* e = fDocument.FindElement(id);
		if (e == NULL || !SetProperty(*e, property, value, color, string))
			continue;
		mergeKey << " " << id;
		// remembered for the next object of this kind, as Greenshot does
		int32 tool = ToolForElementType(e->type);
		Element remembered = settings.Template(tool);
		SetProperty(remembered, property, value, color, string);
		settings.SetTemplate(tool, remembered);
	}
	int32 tool = fCanvas->Tool();
	if (selection.empty() && ElementTypeForTool(tool) >= 0) {
		Element remembered = settings.Template(tool);
		SetProperty(remembered, property, value, color, string);
		settings.SetTemplate(tool, remembered);
	}
	settings.Unlock();
	fDocument.RenumberCounters();
	fDocument.Commit(PropertyName(property), before, mergeKey.String());
	_DocumentChanged();
}


void
EditorWindow::_Arrange(int32 how)
{
	const std::vector<int32_t>& selection = fDocument.Selection();
	if (selection.empty())
		return;
	psnip::DocumentState before = fDocument.Snapshot();
	static const char* const kNames[] = {
		"Bring to front", "Bring forward", "Send backward", "Send to back"
	};
	switch (how) {
		case 0:
			fDocument.BringToFront(selection);
			break;
		case 1:
			fDocument.BringForward(selection);
			break;
		case 2:
			fDocument.SendBackward(selection);
			break;
		default:
			fDocument.SendToBack(selection);
			how = 3;
			break;
	}
	fDocument.Commit(kNames[how], before);
	_DocumentChanged();
}


void
EditorWindow::_Copy(bool cut)
{
	const std::vector<int32_t>& selection = fDocument.Selection();
	if (selection.empty())
		return;
	std::string lines;
	// in z-order, so pasting keeps the stacking
	for (const Element& e : fDocument.Elements()) {
		if (fDocument.IsSelected(e.id))
			lines += psnip::SerializeElement(e) + "\n";
	}
	if (!ClipboardFits(lines.size())) {
		ShowError("The selection is too large for this system's clipboard.");
		return;
	}
	if (be_clipboard->Lock()) {
		be_clipboard->Clear();
		BMessage* clip = be_clipboard->Data();
		clip->AddData(kElementsClipboardType, B_MIME_TYPE, lines.data(),
			lines.size());
		be_clipboard->Commit();
		be_clipboard->Unlock();
	}
	if (cut)
		fCanvas->DeleteSelection();
}


void
EditorWindow::_Paste()
{
	std::string lines;
	bool hasImage = false;
	if (be_clipboard->Lock()) {
		BMessage* clip = be_clipboard->Data();
		const void* data;
		ssize_t size;
		if (clip != NULL && clip->FindData(kElementsClipboardType,
				B_MIME_TYPE, &data, &size) == B_OK)
			lines.assign((const char*)data, size);
		else if (clip != NULL)
			hasImage = clip->HasMessage("image/bitmap")
				|| clip->HasData("image/png", B_MIME_TYPE);
		be_clipboard->Unlock();
	}
	if (lines.empty()) {
		if (hasImage)
			OpenClipboard();
		return;
	}
	psnip::DocumentState before = fDocument.Snapshot();
	std::vector<int32_t> pasted;
	size_t pos = 0;
	while (pos < lines.size()) {
		size_t end = lines.find('\n', pos);
		if (end == std::string::npos)
			end = lines.size();
		Element e;
		if (psnip::ParseElement(lines.substr(pos, end - pos), e)) {
			e.MoveBy(10, 10);
			pasted.push_back(fDocument.AddElement(e));
		}
		pos = end + 1;
	}
	fDocument.SetSelection(pasted);
	fDocument.Commit("Paste", before);
	_DocumentChanged();
}


void
EditorWindow::_Duplicate()
{
	if (fDocument.Selection().empty())
		return;
	psnip::DocumentState before = fDocument.Snapshot();
	std::vector<Element> copies;
	for (const Element& e : fDocument.Elements()) {
		if (fDocument.IsSelected(e.id))
			copies.push_back(e);
	}
	std::vector<int32_t> added;
	for (Element& e : copies) {
		e.MoveBy(10, 10);
		added.push_back(fDocument.AddElement(e));
	}
	fDocument.SetSelection(added);
	fDocument.Commit("Duplicate", before);
	_DocumentChanged();
}


void
EditorWindow::_Effect(int32 effect)
{
	switch (effect) {
		case kEffectBorder:
		{
			EditorSettings& settings = EditorSettings::Default();
			settings.Lock();
			uint32 color = settings.Template(kToolRectangle).lineColor;
			settings.Unlock();
			fDocument.AddBorder(2, color | 0xff000000);
			break;
		}
		case kEffectDropShadow:
			fDocument.AddDropShadow(10, 5);
			break;
		case kEffectTornEdge:
			fDocument.TornEdge(12, 20, 15);
			break;
		case kEffectGrayscale:
			fDocument.Grayscale();
			break;
		case kEffectInvert:
			fDocument.Invert();
			break;
	}
	_DocumentChanged();
}


void
EditorWindow::_ShowResizeDialog()
{
	(new ResizeWindow(this, fDocument.Width(), fDocument.Height()))->Show();
}


// #pragma mark - saving


void
EditorWindow::_Save()
{
	if (fPath.IsEmpty()) {
		_SaveAs();
		return;
	}
	if (_SaveTo(fPath.String()) == B_OK && fQuitAfterSave)
		PostMessage(B_QUIT_REQUESTED);
}


void
EditorWindow::_SaveAs()
{
	if (fSavePanel == NULL) {
		fSavePanel = new BFilePanel(B_SAVE_PANEL, new BMessenger(this), NULL,
			B_FILE_NODE, false, new BMessage(kMsgEditorSavePanel));
		fSavePanel->Window()->SetTitle("PowerSnip: Save as");
	}
	psnip::Settings settings = CurrentSettings();
	if (!fPath.IsEmpty()) {
		BPath parent(fPath.String());
		if (parent.GetParent(&parent) == B_OK)
			fSavePanel->SetPanelDirectory(parent.Path());
		fSavePanel->SetSaveText(LeafOf(fPath.String()).String());
	} else {
		fSavePanel->SetPanelDirectory(OutputFolder(settings).Path());
		fSavePanel->SetSaveText(
			SuggestedFileName(fCaptureInfo, settings).String());
	}
	fSavePanel->Show();
}


status_t
EditorWindow::_SaveTo(const char* requestedPath)
{
	fCanvas->FinishTextEditing();
	BString path = requestedPath;
	BString extension = ExtensionOf(path.String());
	psnip::Settings settings = CurrentSettings();
	status_t status;

	if (extension == kDocumentExtension) {
		std::string data = psnip::SerializeDocument(fDocument);
		BFile file(path.String(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
		status = file.InitCheck();
		if (status == B_OK) {
			ssize_t written = file.Write(data.data(), data.size());
			if (written != (ssize_t)data.size())
				status = written < 0 ? written : B_IO_ERROR;
		}
		if (status == B_OK) {
			_InstallDocumentType();
			BNodeInfo info(&file);
			info.SetType(POWERSNIP_DOCUMENT_TYPE);
		}
	} else {
		int32 format = -1;
		if (extension == "png")
			format = psnip::kFormatPNG;
		else if (extension == "jpg" || extension == "jpeg")
			format = psnip::kFormatJPEG;
		else if (extension == "webp")
			format = psnip::kFormatWebP;
		else if (extension == "bmp")
			format = psnip::kFormatBMP;
		if (format < 0) {
			format = settings.format;
			path << "." << psnip::FormatExtension(format);
		}
		BBitmap* flat = Renderer::Flatten(fDocument);
		status = flat != NULL
			? SaveBitmap(flat, path.String(), format, settings.jpegQuality)
			: B_NO_MEMORY;
		delete flat;
	}

	if (status != B_OK) {
		BString text;
		text.SetToFormat("PowerSnip couldn't save \"%s\": %s",
			LeafOf(path.String()).String(), strerror(status));
		ShowError(text.String());
		return status;
	}
	fPath = path;
	fExported = true;
	fDocument.MarkSaved();
	fCaptureInfo.RemoveName(kInfoPath);
	fCaptureInfo.AddString(kInfoPath, fPath.String());
	_UpdateTitle();
	BString message;
	message << "Saved to: " << fPath;
	_SetStatusMessage(message.String());
	_DocumentChanged();
	return B_OK;
}


void
EditorWindow::_CopyImage()
{
	fCanvas->FinishTextEditing();
	BBitmap* flat = Renderer::Flatten(fDocument);
	status_t status = flat != NULL ? CopyBitmapToClipboard(flat) : B_NO_MEMORY;
	delete flat;
	if (status == B_OK) {
		fExported = true;
		_SetStatusMessage("Copied to the clipboard");
	} else if (status == B_BUFFER_OVERFLOW) {
		ShowError("The image is too large for this system's clipboard, "
			"which only holds small images. Save it instead.");
	} else
		ShowError("PowerSnip couldn't put the image on the clipboard.");
}


void
EditorWindow::_Print()
{
	fCanvas->FinishTextEditing();
	PrintJob* job = new PrintJob;
	job->bitmap = Renderer::Flatten(fDocument);
	job->name = fPath.IsEmpty() ? BString("PowerSnip screenshot")
		: LeafOf(fPath.String());
	if (job->bitmap == NULL) {
		delete job;
		return;
	}
	thread_id thread = spawn_thread(PrintThread, "print", B_NORMAL_PRIORITY,
		job);
	if (thread < B_OK || resume_thread(thread) != B_OK) {
		delete job->bitmap;
		delete job;
		return;
	}
	fExported = true;
	_SetStatusMessage("Sent to the printer");
}


void
EditorWindow::_SaveFrame()
{
	SaveWindowFrame(kWindowName, Frame());
	EditorSettings& settings = EditorSettings::Default();
	settings.Lock();
	settings.Save();
	settings.Unlock();
}


bool
EditorWindow::QuitRequested()
{
	fCanvas->FinishTextEditing();
	bool unsaved = fDocument.IsModified() || !fExported;
	if (unsaved) {
		BAlert* alert = new BAlert("Save changes",
			"Save the screenshot before closing the editor?",
			"Cancel", "Don't save", "Save", B_WIDTH_AS_USUAL,
			B_OFFSET_SPACING, B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		int32 choice = alert->Go();
		if (choice == 0)
			return false;
		if (choice == 2) {
			if (fPath.IsEmpty()) {
				fQuitAfterSave = true;
				_SaveAs();
				return false;
			}
			if (_SaveTo(fPath.String()) != B_OK)
				return false;
		}
	}
	_SaveFrame();
	return true;
}


void
EditorWindow::MenusBeginning()
{
	BMenuBar* bar = KeyMenuBar();
	if (bar == NULL)
		return;
	bool selection = !fDocument.Selection().empty();
	static const uint32 kNeedSelection[] = {
		kMsgEditorCut, kMsgEditorCopy, kMsgEditorDuplicate, kMsgEditorDelete,
		kMsgEditorSelectNone
	};
	for (uint32 what : kNeedSelection) {
		if (BMenuItem* item = bar->FindItem(what))
			item->SetEnabled(selection);
	}
	if (BMenuItem* item = bar->FindItem("Arrange"))
		item->SetEnabled(selection);
	if (BMenuItem* item = bar->FindItem(kMsgEditorSelectAll))
		item->SetEnabled(!fDocument.Elements().empty());
}


// #pragma mark - messages


void
EditorWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgEditorOpen:
			_OpenPanel();
			break;
		case kMsgEditorOpenClipboard:
			OpenClipboard();
			break;
		case B_REFS_RECEIVED:
		case B_SIMPLE_DATA:
		{
			entry_ref ref;
			for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
				OpenFile(ref);
			break;
		}
		case kMsgEditorSave:
			_Save();
			break;
		case kMsgEditorSaveAs:
			_SaveAs();
			break;
		case kMsgEditorSavePanel:
		{
			entry_ref directory;
			const char* name;
			if (message->FindRef("directory", &directory) != B_OK
				|| message->FindString("name", &name) != B_OK)
				break;
			BPath path(&directory);
			path.Append(name);
			if (_SaveTo(path.Path()) == B_OK && fQuitAfterSave)
				PostMessage(B_QUIT_REQUESTED);
			break;
		}
		case B_CANCEL:
			fQuitAfterSave = false;
			break;
		case kMsgEditorCopyImage:
			_CopyImage();
			break;
		case kMsgEditorPrint:
			_Print();
			break;

		case kMsgEditorUndo:
			fCanvas->FinishTextEditing();
			fDocument.Undo();
			_DocumentChanged();
			break;
		case kMsgEditorRedo:
			fCanvas->FinishTextEditing();
			fDocument.Redo();
			_DocumentChanged();
			break;
		case kMsgEditorCut:
			_Copy(true);
			break;
		case kMsgEditorCopy:
			_Copy(false);
			break;
		case kMsgEditorPaste:
			_Paste();
			break;
		case kMsgEditorDuplicate:
			_Duplicate();
			break;
		case kMsgEditorDelete:
			fCanvas->DeleteSelection();
			break;
		case kMsgEditorSelectAll:
			_SetTool(kToolSelect);
			fDocument.SelectAll();
			_SelectionChanged();
			fCanvas->Invalidate();
			break;
		case kMsgEditorSelectNone:
			fDocument.ClearSelection();
			_SelectionChanged();
			fCanvas->Invalidate();
			break;

		case kMsgEditorTool:
			_SetTool(message->GetInt32("tool", kToolSelect));
			break;
		case kMsgEditorToolDone:
			_SetTool(kToolSelect);
			break;
		case kMsgEditorArrange:
			_Arrange(message->GetInt32("how", 0));
			break;
		case kMsgEditorAutoCrop:
			if (!fDocument.AutoCrop(8))
				_SetStatusMessage("Nothing to crop");
			_DocumentChanged();
			break;
		case kMsgEditorResizeImage:
			_ShowResizeDialog();
			break;
		case kMsgEditorDoResize:
			fDocument.Resize(message->GetInt32("width", 0),
				message->GetInt32("height", 0));
			_DocumentChanged();
			break;
		case kMsgEditorRotate:
			fCanvas->FinishTextEditing();
			fDocument.Rotate(message->GetBool("clockwise", true));
			_DocumentChanged();
			break;
		case kMsgEditorFlip:
			fCanvas->FinishTextEditing();
			fDocument.Flip(message->GetBool("horizontal", true));
			_DocumentChanged();
			break;
		case kMsgEditorEffect:
			fCanvas->FinishTextEditing();
			_Effect(message->GetInt32("effect", 0));
			break;
		case kMsgEditorCropApply:
			fCanvas->ApplyCrop();
			break;
		case kMsgEditorCropCancel:
			fCanvas->CancelCrop();
			break;

		case kMsgEditorZoom:
		{
			float zoom = message->GetFloat("zoom", 1);
			if (zoom <= 0) {
				zoom = fCanvas->FitZoom();
				if (message->GetBool("shrink only", false) && zoom >= 1)
					zoom = 1;
			}
			fCanvas->SetZoom(zoom);
			_UpdateStatus();
			break;
		}
		case kMsgEditorZoomIn:
		case kMsgEditorZoomOut:
		{
			static const float kSteps[] = { 0.05, 0.1, 0.25, 0.33, 0.5, 0.67,
				1, 1.5, 2, 3, 4, 6, 8, 12, 16 };
			float zoom = fCanvas->Zoom();
			float next = zoom;
			if (message->what == kMsgEditorZoomIn) {
				for (float step : kSteps) {
					if (step > zoom + 0.001f) {
						next = step;
						break;
					}
				}
			} else {
				for (int i = sizeof(kSteps) / sizeof(kSteps[0]) - 1; i >= 0;
						i--) {
					if (kSteps[i] < zoom - 0.001f) {
						next = kSteps[i];
						break;
					}
				}
			}
			fCanvas->SetZoom(next);
			_UpdateStatus();
			break;
		}
		case kMsgEditorZoomChanged:
			_UpdateStatus();
			break;

		case kMsgEditorHelp:
			be_app->PostMessage(kMsgShowHelp);
			break;

		case kMsgEditorProperty:
			_ApplyProperty(message);
			break;
		case kMsgEditorDocumentChanged:
			_DocumentChanged();
			break;
		case kMsgEditorSelectionChanged:
			_SelectionChanged();
			break;

		default:
			BWindow::MessageReceived(message);
	}
}
