/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "EditorSettings.h"

#include <File.h>
#include <Message.h>
#include <Path.h>
#include <String.h>

#include "DocumentFile.h"
#include "SettingsFile.h"


using psnip::Element;


static const uint32 kRed = 0xffe0201c;
static const uint32 kWhite = 0xffffffff;
static const uint32 kTransparent = 0x00ffffff;


EditorSettings&
EditorSettings::Default()
{
	static EditorSettings sSettings;
	return sSettings;
}


EditorSettings::EditorSettings()
	:
	fLock("editor settings"),
	fCropMode(kCropRectangle)
{
	for (int32 tool = 0; tool < kToolCount; tool++) {
		Element& e = fTemplates[tool];
		int32 type = ElementTypeForTool(tool);
		e.type = (psnip::ElementType)(type >= 0 ? type : psnip::kRectangle);
		e.lineColor = kRed;
		e.fillColor = kTransparent;
		e.lineWidth = 2;
		e.shadow = true;
		switch (tool) {
			case kToolLine:
				e.arrowHeads = 0;
				break;
			case kToolFreehand:
				e.lineWidth = 3;
				break;
			case kToolText:
				e.lineWidth = 0;
				e.shadow = false;
				e.fontSize = 16;
				break;
			case kToolBubble:
				e.fillColor = kWhite;
				e.fontSize = 14;
				break;
			case kToolCounter:
				e.fillColor = kRed;
				e.lineColor = kWhite;
				e.bold = true;
				break;
			case kToolHighlight:
				e.fillColor = 0xffffff00;
				e.lineWidth = 0;
				e.shadow = false;
				e.mode = psnip::kHighlightText;
				// Greenshot's area highlight defaults
				e.blurRadius = 2;
				e.brightness = 85;
				break;
			case kToolObfuscate:
				e.lineWidth = 0;
				e.shadow = false;
				e.mode = psnip::kObfuscatePixelate;
				break;
		}
	}
	Load();
}


Element
EditorSettings::Template(int32 tool) const
{
	if (tool < 0 || tool >= kToolCount)
		tool = kToolRectangle;
	return fTemplates[tool];
}


void
EditorSettings::SetTemplate(int32 tool, const Element& element)
{
	if (tool < 0 || tool >= kToolCount)
		return;
	Element e = element;
	// keep only the properties
	e.id = 0;
	e.start = e.end = e.tail = psnip::Point();
	e.points.clear();
	e.text.clear();
	e.number = 0;
	int32 type = ElementTypeForTool(tool);
	if (type >= 0)
		e.type = (psnip::ElementType)type;
	fTemplates[tool] = e;
}


static status_t
EditorSettingsPath(BPath& path)
{
	status_t status = SettingsPath(&path, true);
	if (status != B_OK)
		return status;
	status = path.GetParent(&path);
	if (status != B_OK)
		return status;
	return path.Append("editor");
}


status_t
EditorSettings::Load()
{
	BPath path;
	status_t status = EditorSettingsPath(path);
	if (status != B_OK)
		return status;
	BFile file(path.Path(), B_READ_ONLY);
	BMessage message;
	status = message.Unflatten(&file);
	if (status != B_OK)
		return status;
	for (int32 tool = 0; tool < kToolCount; tool++) {
		BString key;
		key.SetToFormat("tool %" B_PRId32, tool);
		const char* line;
		Element e;
		if (message.FindString(key.String(), &line) == B_OK
			&& psnip::ParseElement(line, e))
			SetTemplate(tool, e);
	}
	int32 mode;
	if (message.FindInt32("crop mode", &mode) == B_OK
		&& mode >= kCropRectangle && mode <= kCropRemoveVertical)
		fCropMode = mode;
	return B_OK;
}


status_t
EditorSettings::Save() const
{
	BMessage message('PSed');
	for (int32 tool = 0; tool < kToolCount; tool++) {
		BString key;
		key.SetToFormat("tool %" B_PRId32, tool);
		Element e = fTemplates[tool];
		e.id = 1;
		message.AddString(key.String(), psnip::SerializeElement(e).c_str());
	}
	message.AddInt32("crop mode", fCropMode);

	BPath path;
	status_t status = EditorSettingsPath(path);
	if (status != B_OK)
		return status;
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = file.InitCheck();
	if (status != B_OK)
		return status;
	return message.Flatten(&file);
}


int32
ElementTypeForTool(int32 tool)
{
	switch (tool) {
		case kToolRectangle:	return psnip::kRectangle;
		case kToolEllipse:		return psnip::kEllipse;
		case kToolLine:			return psnip::kLine;
		case kToolArrow:		return psnip::kArrow;
		case kToolFreehand:		return psnip::kFreehand;
		case kToolText:			return psnip::kText;
		case kToolBubble:		return psnip::kSpeechBubble;
		case kToolCounter:		return psnip::kCounter;
		case kToolHighlight:	return psnip::kHighlight;
		case kToolObfuscate:	return psnip::kObfuscate;
	}
	return -1;
}


int32
ToolForElementType(int32 type)
{
	for (int32 tool = 0; tool < kToolCount; tool++) {
		if (ElementTypeForTool(tool) == type)
			return tool;
	}
	return kToolSelect;
}
