/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_SETTINGS_FILE_H
#define POWERSNIP_SETTINGS_FILE_H

// psnip::Settings <-> B_USER_SETTINGS_DIRECTORY/PowerSnip/settings, a
// flattened BMessage with the psnip::kKey* fields.

#include <Message.h>
#include <Path.h>

#include "Settings.h"


status_t SettingsPath(BPath* path, bool create = true);

status_t LoadSettings(psnip::Settings& settings);
status_t SaveSettings(const psnip::Settings& settings);

void SettingsToMessage(const psnip::Settings& settings, BMessage& message);
void SettingsFromMessage(const BMessage& message, psnip::Settings& settings);

// Applies a kMsgSetSetting message (kFieldName, kFieldValue). Returns false
// for an unknown name or wrong type.
bool ApplySetting(const BMessage& message, psnip::Settings& settings);

// Window frames are remembered in their own file, by window name.
BRect LoadWindowFrame(const char* name, BRect fallback);
void SaveWindowFrame(const char* name, BRect frame);

#endif	// POWERSNIP_SETTINGS_FILE_H
