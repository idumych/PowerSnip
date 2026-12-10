/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_COLOR_BUTTON_H
#define POWERSNIP_COLOR_BUTTON_H

// A colour swatch for the property bar. Clicking it opens a small colour
// window (a palette, a BColorControl and, where allowed, "Transparent");
// choosing a colour updates the swatch and sends the control's message
// with "color" (uint32 0xAARRGGBB) to its target.

#include <Control.h>


class ColorButton : public BControl {
public:
								ColorButton(const char* name,
									const char* label, BMessage* message,
									bool allowTransparent);

			uint32				Color() const { return fColor; }
			void				SetColor(uint32 color);

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				GetPreferredSize(float* width, float* height);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();
	virtual	status_t			Invoke(BMessage* message = NULL);

private:
			BRect				_SwatchRect() const;

			uint32				fColor;
			bool				fAllowTransparent;
};

#endif	// POWERSNIP_COLOR_BUTTON_H
