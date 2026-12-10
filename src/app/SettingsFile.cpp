/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "SettingsFile.h"

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Rect.h>
#include <String.h>

#include "Protocol.h"

using namespace psnip;


static status_t
FolderPath(BPath* path, bool create)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, path, create);
	if (status != B_OK)
		return status;
	path->Append(kSettingsFolder);
	if (create)
		create_directory(path->Path(), 0755);
	return B_OK;
}


status_t
SettingsPath(BPath* path, bool create)
{
	status_t status = FolderPath(path, create);
	if (status == B_OK)
		status = path->Append(kSettingsFile);
	return status;
}


static status_t
ReadMessage(const char* leaf, BMessage& message)
{
	BPath path;
	status_t status = FolderPath(&path, false);
	if (status != B_OK)
		return status;
	path.Append(leaf);
	BFile file(path.Path(), B_READ_ONLY);
	status = file.InitCheck();
	if (status == B_OK)
		status = message.Unflatten(&file);
	return status;
}


static status_t
WriteMessage(const char* leaf, const BMessage& message)
{
	BPath path;
	status_t status = FolderPath(&path, true);
	if (status != B_OK)
		return status;
	path.Append(leaf);
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = file.InitCheck();
	if (status == B_OK)
		status = message.Flatten(&file);
	return status;
}


void
SettingsToMessage(const Settings& s, BMessage& m)
{
	m.MakeEmpty();
	m.AddString(kKeyOutputFolder, s.outputFolder.c_str());
	m.AddString(kKeyFileNamePattern, s.fileNamePattern.c_str());
	m.AddInt32(kKeyFormat, s.format);
	m.AddInt32(kKeyJpegQuality, s.jpegQuality);
	m.AddBool(kKeyCaptureMousePointer, s.captureMousePointer);
	m.AddBool(kKeyPlaySound, s.playSound);
	m.AddBool(kKeyShowMagnifier, s.showMagnifier);
	m.AddBool(kKeyIncludeWindowBorder, s.includeWindowBorder);
	m.AddInt32(kKeyDelayMs, s.delayMs);
	m.AddBool(kKeyUsePrintKey, s.usePrintKey);
	m.AddInt32(kKeyAfterCapture, s.afterCapture);
	m.AddInt32(kKeyCounter, s.counter);
	if (s.lastRegion.IsValid()) {
		m.AddRect(kKeyLastRegion, BRect(s.lastRegion.left, s.lastRegion.top,
			s.lastRegion.right, s.lastRegion.bottom));
	}
	m.AddString(kKeyLastCaptureFolder, s.lastCaptureFolder.c_str());
}


void
SettingsFromMessage(const BMessage& m, Settings& s)
{
	const char* text;
	if (m.FindString(kKeyOutputFolder, &text) == B_OK)
		s.outputFolder = text;
	if (m.FindString(kKeyFileNamePattern, &text) == B_OK)
		s.fileNamePattern = text;
	if (m.FindString(kKeyLastCaptureFolder, &text) == B_OK)
		s.lastCaptureFolder = text;
	m.FindInt32(kKeyFormat, &s.format);
	m.FindInt32(kKeyJpegQuality, &s.jpegQuality);
	m.FindBool(kKeyCaptureMousePointer, &s.captureMousePointer);
	m.FindBool(kKeyPlaySound, &s.playSound);
	m.FindBool(kKeyShowMagnifier, &s.showMagnifier);
	m.FindBool(kKeyIncludeWindowBorder, &s.includeWindowBorder);
	m.FindInt32(kKeyDelayMs, &s.delayMs);
	m.FindBool(kKeyUsePrintKey, &s.usePrintKey);
	m.FindInt32(kKeyAfterCapture, &s.afterCapture);
	m.FindInt32(kKeyCounter, &s.counter);
	BRect r;
	if (m.FindRect(kKeyLastRegion, &r) == B_OK && r.IsValid()) {
		s.lastRegion = IntRect((int32)r.left, (int32)r.top, (int32)r.right,
			(int32)r.bottom);
	}
	s.Validate();
}


status_t
LoadSettings(Settings& settings)
{
	BMessage message;
	status_t status = ReadMessage(kSettingsFile, message);
	if (status == B_OK)
		SettingsFromMessage(message, settings);
	return status;
}


status_t
SaveSettings(const Settings& settings)
{
	BMessage message;
	SettingsToMessage(settings, message);
	return WriteMessage(kSettingsFile, message);
}


bool
ApplySetting(const BMessage& message, Settings& s)
{
	const char* name;
	if (message.FindString(kFieldName, &name) != B_OK)
		return false;
	BString key(name);
	bool flag;
	int32 number;
	bool isBool = message.FindBool(kFieldValue, &flag) == B_OK;
	bool isInt = message.FindInt32(kFieldValue, &number) == B_OK;
	if (isBool && key == kKeyCaptureMousePointer)
		s.captureMousePointer = flag;
	else if (isBool && key == kKeyPlaySound)
		s.playSound = flag;
	else if (isBool && key == kKeyShowMagnifier)
		s.showMagnifier = flag;
	else if (isBool && key == kKeyIncludeWindowBorder)
		s.includeWindowBorder = flag;
	else if (isBool && key == kKeyUsePrintKey)
		s.usePrintKey = flag;
	else if (isInt && key == kKeyAfterCapture)
		s.afterCapture = number;
	else if (isInt && key == kKeyFormat)
		s.format = number;
	else if (isInt && key == kKeyDelayMs)
		s.delayMs = number;
	else
		return false;
	s.Validate();
	return true;
}


BRect
LoadWindowFrame(const char* name, BRect fallback)
{
	BMessage frames;
	BRect frame;
	if (ReadMessage("windows", frames) == B_OK
		&& frames.FindRect(name, &frame) == B_OK && frame.IsValid())
		return frame;
	return fallback;
}


void
SaveWindowFrame(const char* name, BRect frame)
{
	BMessage frames;
	ReadMessage("windows", frames);
	frames.RemoveName(name);
	frames.AddRect(name, frame);
	WriteMessage("windows", frames);
}
