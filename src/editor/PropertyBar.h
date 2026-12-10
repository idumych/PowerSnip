/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_PROPERTY_BAR_H
#define POWERSNIP_PROPERTY_BAR_H

// The bar under the toolbar with the properties of the current tool or the
// selected object (line thickness, colours, shadow, font, mode, …), as in
// Greenshot. It sends kMsgEditorProperty to its target with "property" and
// "value" (int32), "color" (uint32) or "string".

#include <GroupView.h>
#include <Messenger.h>

#include "Element.h"

class BButton;
class BCheckBox;
class BMenuField;
class BStringView;
class BTextControl;
class ColorButton;


class PropertyBar : public BGroupView {
public:
								PropertyBar();

			void				SetTarget(BMessenger target)
									{ fTarget = target; }

			//!	Shows the properties for \a tool (an EditorTool) taken from
			//	\a properties. \a showElement is false for the select tool
			//	with nothing selected.
			void				Update(int32 tool,
									const psnip::Element& properties,
									bool showElement, int32 cropMode,
									bool cropPending, int32 counterStart);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Build(int32 kind, int32 type, int32 mode);
			void				_Clear();
			void				_Send(int32 property, int32 value);
			BTextControl*		_AddNumber(const char* label,
									int32 property);
			BMenuField*			_AddMenu(const char* label, int32 property,
									const char* const* items, int32 count);
			void				_SetNumber(BTextControl* control,
									int32 value);
			void				_MarkMenu(BMenuField* field, int32 index);

			BMessenger			fTarget;
			int32				fKind;			// what is built now

			BTextControl*		fLineWidth;
			ColorButton*		fLineColor;
			ColorButton*		fFillColor;
			BCheckBox*			fShadow;
			BMenuField*			fArrowHeads;
			BMenuField*			fFont;
			BTextControl*		fFontSize;
			BCheckBox*			fBold;
			BCheckBox*			fItalic;
			BMenuField*			fAlignment;
			BMenuField*			fMode;
			BTextControl*		fPixelSize;
			BTextControl*		fBlurRadius;
			BTextControl*		fBrightness;
			BTextControl*		fMagnification;
			BTextControl*		fCounterStart;
			BMenuField*			fCropMode;
			BButton*			fCropApply;
			BButton*			fCropCancel;
			BStringView*		fHint;
};

#endif	// POWERSNIP_PROPERTY_BAR_H
