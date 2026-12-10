/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "PropertyBar.h"

#include <Button.h>
#include <CheckBox.h>
#include <ControlLook.h>
#include <Font.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <TextControl.h>

#include <stdlib.h>

#include <algorithm>

#include "ColorButton.h"
#include "EditorDefs.h"


namespace {

enum {
	kMsgNumber		= 'PBnm',
	kMsgCheck		= 'PBck',
	kMsgMenu		= 'PBmn',
	kMsgColor		= 'PBcl'
};

const char* const kArrowHeadNames[] = {
	"None", "At start", "At end", "Both ends"
};
const char* const kAlignmentNames[] = { "Left", "Center", "Right" };
const char* const kHighlightNames[] = {
	"Text marker", "Highlight area", "Grayscale outside", "Magnify"
};
const char* const kObfuscateNames[] = { "Pixelate", "Blur" };
const char* const kCropNames[] = {
	"Crop", "Remove horizontal strip", "Remove vertical strip"
};

}	// namespace


PropertyBar::PropertyBar()
	:
	BGroupView("properties", B_HORIZONTAL, B_USE_SMALL_SPACING),
	fKind(-1)
{
	GroupLayout()->SetInsets(B_USE_SMALL_SPACING, 2, B_USE_SMALL_SPACING, 2);
	// the same height for every tool, so the canvas doesn't jump
	BTextControl text("text", "Size", "0", NULL);
	BMenuField menu("menu", "Mode", new BPopUpMenu("Pixelate"));
	float height = std::max(text.PreferredSize().height,
		menu.PreferredSize().height) + 4;
	// narrow windows clip the bar rather than being forced wider
	SetExplicitMinSize(BSize(200, height));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, height));
	_Clear();
}


void
PropertyBar::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	if (!fTarget.IsValid())
		fTarget = BMessenger(Window());
}


void
PropertyBar::_Clear()
{
	while (BView* child = ChildAt(0)) {
		child->RemoveSelf();
		delete child;
	}
	BLayout* layout = GetLayout();
	while (layout->CountItems() > 0)
		delete layout->RemoveItem((int32)0);
	fLineWidth = NULL;
	fLineColor = NULL;
	fFillColor = NULL;
	fShadow = NULL;
	fArrowHeads = NULL;
	fFont = NULL;
	fFontSize = NULL;
	fBold = NULL;
	fItalic = NULL;
	fAlignment = NULL;
	fMode = NULL;
	fPixelSize = NULL;
	fBlurRadius = NULL;
	fBrightness = NULL;
	fMagnification = NULL;
	fCounterStart = NULL;
	fCropMode = NULL;
	fCropApply = NULL;
	fCropCancel = NULL;
	fHint = NULL;
}


BTextControl*
PropertyBar::_AddNumber(const char* label, int32 property)
{
	BMessage* message = new BMessage(kMsgNumber);
	message->AddInt32("property", property);
	BTextControl* control = new BTextControl(label, label, "", message);
	BMessage* modified = new BMessage(kMsgNumber);
	modified->AddInt32("property", property);
	control->SetModificationMessage(modified);
	for (uint32 c = 1; c < 256; c++) {
		if (c < '0' || c > '9')
			control->TextView()->DisallowChar(c);
	}
	control->TextView()->SetMaxBytes(4);
	float width = control->StringWidth(label)
		+ control->StringWidth("00000") + be_control_look->DefaultLabelSpacing()
		+ 16;
	control->SetExplicitMaxSize(BSize(width, B_SIZE_UNSET));
	control->SetTarget(this);
	AddChild(control);
	return control;
}


BMenuField*
PropertyBar::_AddMenu(const char* label, int32 property,
	const char* const* items, int32 count)
{
	BPopUpMenu* menu = new BPopUpMenu("menu");
	for (int32 i = 0; i < count; i++) {
		BMessage* message = new BMessage(kMsgMenu);
		message->AddInt32("property", property);
		message->AddInt32("value", i);
		BMenuItem* item = new BMenuItem(items[i], message);
		item->SetTarget(this);
		menu->AddItem(item);
	}
	BMenuField* field = new BMenuField(label, label, menu);
	float widest = 0;
	for (int32 i = 0; i < count; i++)
		widest = std::max(widest, field->StringWidth(items[i]));
	field->SetExplicitMaxSize(BSize(field->StringWidth(label) + widest
		+ be_control_look->DefaultLabelSpacing() + 40, B_SIZE_UNSET));
	AddChild(field);
	return field;
}


void
PropertyBar::_Build(int32 kind, int32 type, int32 mode)
{
	_Clear();
	fKind = kind;

	auto addColor = [&](const char* label, int32 property, bool transparent) {
		BMessage* message = new BMessage(kMsgColor);
		message->AddInt32("property", property);
		ColorButton* button = new ColorButton(label, label, message,
			transparent);
		button->SetTarget(this);
		AddChild(button);
		return button;
	};
	auto addCheck = [&](const char* label, int32 property) {
		BMessage* message = new BMessage(kMsgCheck);
		message->AddInt32("property", property);
		BCheckBox* box = new BCheckBox(label, label, message);
		box->SetTarget(this);
		AddChild(box);
		return box;
	};

	if (kind == 0) {
		fHint = new BStringView("hint",
			"Click an object to select it, or choose a tool on the left.");
		AddChild(fHint);
		GetLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		return;
	}
	if (kind == 1) {
		fCropMode = _AddMenu("Mode", kPropCropMode, kCropNames, 3);
		fCropApply = new BButton("crop", "Crop",
			new BMessage(kMsgEditorCropApply));
		fCropCancel = new BButton("cancel", "Cancel",
			new BMessage(kMsgEditorCropCancel));
		fCropApply->SetTarget(fTarget);
		fCropCancel->SetTarget(fTarget);
		AddChild(fCropApply);
		AddChild(fCropCancel);
		fHint = new BStringView("hint", "");
		AddChild(fHint);
		GetLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		return;
	}

	switch (type) {
		case psnip::kRectangle:
		case psnip::kEllipse:
			fLineWidth = _AddNumber("Line thickness", kPropLineWidth);
			fLineColor = addColor("Line color", kPropLineColor, true);
			fFillColor = addColor("Fill color", kPropFillColor, true);
			fShadow = addCheck("Shadow", kPropShadow);
			break;
		case psnip::kLine:
		case psnip::kArrow:
			fLineWidth = _AddNumber("Line thickness", kPropLineWidth);
			fLineColor = addColor("Line color", kPropLineColor, false);
			fArrowHeads = _AddMenu("Arrowheads", kPropArrowHeads,
				kArrowHeadNames, 4);
			fShadow = addCheck("Shadow", kPropShadow);
			break;
		case psnip::kFreehand:
			fLineWidth = _AddNumber("Line thickness", kPropLineWidth);
			fLineColor = addColor("Line color", kPropLineColor, false);
			fShadow = addCheck("Shadow", kPropShadow);
			break;
		case psnip::kText:
		case psnip::kSpeechBubble:
		{
			BPopUpMenu* menu = new BPopUpMenu("font");
			int32 count = count_font_families();
			for (int32 i = 0; i < count; i++) {
				font_family family;
				uint32 flags;
				if (get_font_family(i, &family, &flags) != B_OK)
					continue;
				BMessage* message = new BMessage(kMsgMenu);
				message->AddInt32("property", kPropFontFamily);
				message->AddString("string", family);
				BMenuItem* item = new BMenuItem(family, message);
				item->SetTarget(this);
				menu->AddItem(item);
			}
			fFont = new BMenuField("Font", "Font", menu);
			AddChild(fFont);
			fFontSize = _AddNumber("Size", kPropFontSize);
			fBold = addCheck("Bold", kPropBold);
			fItalic = addCheck("Italic", kPropItalic);
			fAlignment = _AddMenu("Alignment", kPropAlignment,
				kAlignmentNames, 3);
			fLineColor = addColor("Text color", kPropLineColor, false);
			fFillColor = addColor("Fill color", kPropFillColor, true);
			fLineWidth = _AddNumber("Border", kPropLineWidth);
			fShadow = addCheck("Shadow", kPropShadow);
			break;
		}
		case psnip::kCounter:
			fLineColor = addColor("Number color", kPropLineColor, false);
			fFillColor = addColor("Fill color", kPropFillColor, false);
			fShadow = addCheck("Shadow", kPropShadow);
			fCounterStart = _AddNumber("Start at", kPropCounterStart);
			break;
		case psnip::kHighlight:
			fMode = _AddMenu("Mode", kPropHighlightMode, kHighlightNames, 4);
			if (mode == psnip::kHighlightText)
				fFillColor = addColor("Highlight color", kPropFillColor, false);
			else if (mode == psnip::kHighlightArea) {
				fBlurRadius = _AddNumber("Blur radius", kPropBlurRadius);
				fBrightness = _AddNumber("Brightness", kPropBrightness);
			}
			else if (mode == psnip::kHighlightMagnify)
				fMagnification = _AddNumber("Magnification",
					kPropMagnification);
			break;
		case psnip::kObfuscate:
			fMode = _AddMenu("Mode", kPropObfuscateMode, kObfuscateNames, 2);
			if (mode == psnip::kObfuscateBlur)
				fBlurRadius = _AddNumber("Blur radius", kPropBlurRadius);
			else
				fPixelSize = _AddNumber("Pixel size", kPropPixelSize);
			break;
	}
	GetLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
}


void
PropertyBar::_SetNumber(BTextControl* control, int32 value)
{
	if (control == NULL)
		return;
	// don't fight the user while they type
	if (control->TextView()->IsFocus()) {
		if (atoi(control->Text()) == value || control->Text()[0] == '\0')
			return;
	}
	BString text;
	text << value;
	if (text != control->Text())
		control->SetText(text.String());
}


void
PropertyBar::_MarkMenu(BMenuField* field, int32 index)
{
	if (field == NULL)
		return;
	BMenuItem* item = field->Menu()->ItemAt(index);
	if (item != NULL && !item->IsMarked())
		item->SetMarked(true);
}


void
PropertyBar::Update(int32 tool, const psnip::Element& e, bool showElement,
	int32 cropMode, bool cropPending, int32 counterStart)
{
	int32 kind;
	if (tool == kToolCrop)
		kind = 1;
	else if (!showElement)
		kind = 0;
	else
		kind = 1000 + e.type * 10 + (e.IsFilter() ? e.mode : 0);
	if (kind != fKind)
		_Build(kind, e.type, e.mode);

	if (kind == 1) {
		_MarkMenu(fCropMode, cropMode);
		fCropApply->SetEnabled(cropPending && cropMode == kCropRectangle);
		fCropCancel->SetEnabled(cropPending && cropMode == kCropRectangle);
		fHint->SetText(cropMode == kCropRectangle
			? "Drag a rectangle, adjust it, then press Enter."
			: cropMode == kCropRemoveHorizontal
				? "Drag across the rows to cut out."
				: "Drag across the columns to cut out.");
		return;
	}
	if (kind == 0)
		return;

	_SetNumber(fLineWidth, (int32)e.lineWidth);
	if (fLineColor != NULL)
		fLineColor->SetColor(e.lineColor);
	if (fFillColor != NULL)
		fFillColor->SetColor(e.fillColor);
	if (fShadow != NULL)
		fShadow->SetValue(e.shadow);
	_MarkMenu(fArrowHeads, e.arrowHeads);
	if (fFont != NULL) {
		BFont font(be_plain_font);
		font_family family;
		font_style style;
		font.GetFamilyAndStyle(&family, &style);
		const char* name = e.fontFamily.empty() ? family
			: e.fontFamily.c_str();
		BMenuItem* item = fFont->Menu()->FindItem(name);
		if (item != NULL && !item->IsMarked())
			item->SetMarked(true);
	}
	_SetNumber(fFontSize, (int32)e.fontSize);
	if (fBold != NULL)
		fBold->SetValue(e.bold);
	if (fItalic != NULL)
		fItalic->SetValue(e.italic);
	_MarkMenu(fAlignment, e.alignment);
	_MarkMenu(fMode, e.mode);
	_SetNumber(fPixelSize, e.pixelSize);
	_SetNumber(fBlurRadius, e.blurRadius);
	_SetNumber(fBrightness, e.brightness);
	_SetNumber(fMagnification, e.magnification);
	_SetNumber(fCounterStart, counterStart);
}


void
PropertyBar::_Send(int32 property, int32 value)
{
	BMessage message(kMsgEditorProperty);
	message.AddInt32("property", property);
	message.AddInt32("value", value);
	fTarget.SendMessage(&message);
}


void
PropertyBar::MessageReceived(BMessage* message)
{
	int32 property;
	if (message->FindInt32("property", &property) != B_OK) {
		BGroupView::MessageReceived(message);
		return;
	}
	switch (message->what) {
		case kMsgNumber:
		{
			BTextControl* control = NULL;
			if (message->FindPointer("source", (void**)&control) != B_OK
				|| control == NULL || control->Text()[0] == '\0')
				break;
			_Send(property, atoi(control->Text()));
			break;
		}
		case kMsgCheck:
		{
			BCheckBox* box = NULL;
			if (message->FindPointer("source", (void**)&box) == B_OK
				&& box != NULL)
				_Send(property, box->Value() == B_CONTROL_ON);
			break;
		}
		case kMsgMenu:
		{
			const char* string;
			if (message->FindString("string", &string) == B_OK) {
				BMessage forward(kMsgEditorProperty);
				forward.AddInt32("property", property);
				forward.AddString("string", string);
				fTarget.SendMessage(&forward);
				break;
			}
			int32 value;
			if (message->FindInt32("value", &value) == B_OK)
				_Send(property, value);
			break;
		}
		case kMsgColor:
		{
			uint32 color;
			if (message->FindUInt32("color", &color) == B_OK) {
				BMessage forward(kMsgEditorProperty);
				forward.AddInt32("property", property);
				forward.AddUInt32("color", color);
				fTarget.SendMessage(&forward);
			}
			break;
		}
		default:
			BGroupView::MessageReceived(message);
	}
}
