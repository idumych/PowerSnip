/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_EDITOR_SETTINGS_H
#define POWERSNIP_EDITOR_SETTINGS_H

// The editor's remembered tool settings: one template element per tool,
// stored in B_USER_SETTINGS_DIRECTORY/PowerSnip/editor as a flattened
// BMessage. Shared by all editor windows (lock with Lock()/Unlock()).

#include <Locker.h>

#include "EditorDefs.h"
#include "Element.h"


class EditorSettings {
public:
	static	EditorSettings&		Default();

			bool				Lock() { return fLock.Lock(); }
			void				Unlock() { fLock.Unlock(); }

			//! The element a new object of \a tool starts from.
			psnip::Element		Template(int32 tool) const;
			void				SetTemplate(int32 tool,
									const psnip::Element& element);

			int32				CropMode() const { return fCropMode; }
			void				SetCropMode(int32 mode) { fCropMode = mode; }

			status_t			Load();
			status_t			Save() const;

private:
								EditorSettings();

			BLocker				fLock;
			psnip::Element		fTemplates[kToolCount];
			int32				fCropMode;
};


//! The element type a drawing tool makes, or -1 (select, crop).
int32 ElementTypeForTool(int32 tool);
//! The tool that makes elements of \a type.
int32 ToolForElementType(int32 type);

#endif	// POWERSNIP_EDITOR_SETTINGS_H
