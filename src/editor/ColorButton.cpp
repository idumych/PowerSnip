/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "ColorButton.h"

#include <Button.h>
#include <CheckBox.h>
#include <ColorControl.h>
#include <ControlLook.h>
#include <LayoutBuilder.h>
#include <Messenger.h>
#include <Window.h>

#include <algorithm>


namespace {

enum {
	kMsgColorPicked		= 'CBpk',	// "color": colour window -> button
	kMsgPaletteColor	= 'CBpl',
	kMsgControlColor	= 'CBcc',
	kMsgTransparent		= 'CBtr',
	kMsgOK				= 'CBok'
};

const uint32 kPalette[] = {
	0xff000000, 0xff404040, 0xff808080, 0xffc0c0c0, 0xffffffff,
	0xffe0201c, 0xfff07818, 0xffffde00, 0xff40a838, 0xff18a8c0,
	0xff2060d8, 0xff8040c0, 0xffe040a0, 0xff802010, 0xff106020,
	0xff102878
};
const int kPaletteCount = sizeof(kPalette) / sizeof(kPalette[0]);


rgb_color
ToRGB(uint32 c)
{
	rgb_color color = { (uint8)(c >> 16), (uint8)(c >> 8), (uint8)c,
		(uint8)(c >> 24) };
	return color;
}


uint32
FromRGB(rgb_color c, uint8 alpha = 255)
{
	return ((uint32)alpha << 24) | ((uint32)c.red << 16)
		| ((uint32)c.green << 8) | c.blue;
}


void
DrawSwatch(BView* view, BRect rect, uint32 color)
{
	// a checkerboard shows through transparent colours
	view->PushState();
	view->SetHighColor(255, 255, 255);
	view->FillRect(rect);
	view->SetHighColor(200, 200, 200);
	for (float y = rect.top; y < rect.bottom; y += 4) {
		for (float x = rect.left + (((int)((y - rect.top) / 4)) % 2) * 4;
				x < rect.right; x += 8) {
			view->FillRect(BRect(x, y, std::min(x + 3, rect.right),
				std::min(y + 3, rect.bottom)));
		}
	}
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(ToRGB(color));
	view->FillRect(rect);
	view->SetDrawingMode(B_OP_COPY);
	view->SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR),
		B_DARKEN_3_TINT));
	view->StrokeRect(rect);
	view->PopState();
}


class PaletteView : public BView {
public:
	PaletteView(BMessenger target)
		:
		BView("palette", B_WILL_DRAW),
		fTarget(target)
	{
		float size = be_control_look->ComposeIconSize(16).Width() + 4;
		fCell = size;
		SetExplicitSize(BSize(fCell * 8 - 1, fCell * 2 - 1));
	}

	void Draw(BRect) override
	{
		for (int i = 0; i < kPaletteCount; i++)
			DrawSwatch(this, _Cell(i).InsetByCopy(1, 1), kPalette[i]);
	}

	void MouseDown(BPoint where) override
	{
		for (int i = 0; i < kPaletteCount; i++) {
			if (_Cell(i).Contains(where)) {
				BMessage message(kMsgPaletteColor);
				message.AddUInt32("color", kPalette[i]);
				fTarget.SendMessage(&message);
				return;
			}
		}
	}

private:
	BRect _Cell(int i) const
	{
		float x = (i % 8) * fCell;
		float y = (i / 8) * fCell;
		return BRect(x, y, x + fCell - 1, y + fCell - 1);
	}

	BMessenger	fTarget;
	float		fCell;
};


class ColorWindow : public BWindow {
public:
	ColorWindow(BPoint where, BMessenger button, uint32 color,
		bool allowTransparent)
		:
		BWindow(BRect(where, where + BPoint(10, 10)), "Color",
			B_FLOATING_WINDOW_LOOK, B_FLOATING_APP_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
				| B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
		fButton(button),
		fTransparent(NULL)
	{
		fControl = new BColorControl(B_ORIGIN, B_CELLS_32x8, 6, "control",
			new BMessage(kMsgControlColor));
		fControl->SetValue(ToRGB(color | 0xff000000));
		if (allowTransparent) {
			fTransparent = new BCheckBox("transparent", "Transparent",
				new BMessage(kMsgTransparent));
			fTransparent->SetValue((color >> 24) == 0);
		}
		BButton* ok = new BButton("ok", "OK", new BMessage(kMsgOK));
		BButton* cancel = new BButton("cancel", "Cancel",
			new BMessage(B_QUIT_REQUESTED));

		BLayoutBuilder::Group<>(this, B_VERTICAL)
			.SetInsets(B_USE_WINDOW_SPACING)
			.Add(new PaletteView(BMessenger(this)))
			.Add(fControl)
			.AddGroup(B_HORIZONTAL)
				.Add(fTransparent != NULL ? (BView*)fTransparent
					: (BView*)new BView("spacer", 0))
				.AddGlue()
				.Add(cancel)
				.Add(ok)
			.End();
		ok->MakeDefault(true);
	}

	void MessageReceived(BMessage* message) override
	{
		switch (message->what) {
			case kMsgPaletteColor:
			{
				uint32 color;
				if (message->FindUInt32("color", &color) == B_OK)
					_Pick(color);
				break;
			}
			case kMsgControlColor:
				if (fTransparent != NULL)
					fTransparent->SetValue(B_CONTROL_OFF);
				break;
			case kMsgOK:
			{
				bool transparent = fTransparent != NULL
					&& fTransparent->Value() == B_CONTROL_ON;
				uint32 color = FromRGB(fControl->ValueAsColor(),
					transparent ? 0 : 255);
				_Pick(color);
				break;
			}
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	void _Pick(uint32 color)
	{
		BMessage message(kMsgColorPicked);
		message.AddUInt32("color", color);
		fButton.SendMessage(&message);
		Quit();
	}

	BMessenger		fButton;
	BColorControl*	fControl;
	BCheckBox*		fTransparent;
};

}	// namespace


ColorButton::ColorButton(const char* name, const char* label,
	BMessage* message, bool allowTransparent)
	:
	BControl(name, label, message, B_WILL_DRAW | B_NAVIGABLE),
	fColor(0xff000000),
	fAllowTransparent(allowTransparent)
{
}


void
ColorButton::SetColor(uint32 color)
{
	if (color == fColor)
		return;
	fColor = color;
	Invalidate();
}


BRect
ColorButton::_SwatchRect() const
{
	BRect bounds = Bounds();
	font_height height;
	GetFontHeight(&height);
	float size = ceilf(height.ascent + height.descent) + 2;
	float x = Label() != NULL && Label()[0] != '\0'
		? StringWidth(Label()) + be_control_look->DefaultLabelSpacing() : 0;
	float top = floorf((bounds.Height() - size) / 2);
	return BRect(x, top, x + size * 1.6f, top + size);
}


void
ColorButton::Draw(BRect updateRect)
{
	SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	if (Label() != NULL && Label()[0] != '\0') {
		font_height height;
		GetFontHeight(&height);
		SetHighUIColor(IsEnabled() ? B_PANEL_TEXT_COLOR : B_PANEL_TEXT_COLOR);
		DrawString(Label(), BPoint(0, floorf((Bounds().Height()
			+ height.ascent - height.descent) / 2)));
	}
	BRect swatch = _SwatchRect();
	DrawSwatch(this, swatch, fColor);
	if (IsFocus()) {
		SetHighUIColor(B_KEYBOARD_NAVIGATION_COLOR);
		StrokeRect(swatch.InsetByCopy(-2, -2));
	}
}


void
ColorButton::MouseDown(BPoint where)
{
	if (!IsEnabled())
		return;
	BPoint screen = ConvertToScreen(_SwatchRect().LeftBottom());
	(new ColorWindow(screen + BPoint(0, 4), BMessenger(this), fColor,
		fAllowTransparent))->Show();
}


void
ColorButton::KeyDown(const char* bytes, int32 numBytes)
{
	if (numBytes == 1 && (bytes[0] == B_SPACE || bytes[0] == B_ENTER)) {
		MouseDown(B_ORIGIN);
		return;
	}
	BControl::KeyDown(bytes, numBytes);
}


void
ColorButton::MessageReceived(BMessage* message)
{
	if (message->what == kMsgColorPicked) {
		uint32 color;
		if (message->FindUInt32("color", &color) == B_OK) {
			SetColor(color);
			Invoke();
		}
		return;
	}
	BControl::MessageReceived(message);
}


status_t
ColorButton::Invoke(BMessage* message)
{
	BMessage copy(message != NULL ? *message
		: Message() != NULL ? *Message() : BMessage());
	copy.RemoveName("color");
	copy.AddUInt32("color", fColor);
	return BControl::Invoke(&copy);
}


void
ColorButton::GetPreferredSize(float* width, float* height)
{
	BRect swatch = _SwatchRect();
	if (width != NULL)
		*width = swatch.right + 2;
	if (height != NULL) {
		font_height fh;
		GetFontHeight(&fh);
		*height = ceilf(fh.ascent + fh.descent) + 8;
	}
}


BSize
ColorButton::MinSize()
{
	float width, height;
	GetPreferredSize(&width, &height);
	return BSize(width, height);
}


BSize
ColorButton::MaxSize()
{
	return MinSize();
}


BSize
ColorButton::PreferredSize()
{
	return MinSize();
}
