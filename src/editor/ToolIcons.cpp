/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "ToolIcons.h"

#include <AffineTransform.h>
#include <Bitmap.h>
#include <Font.h>
#include <Shape.h>
#include <View.h>

#include <string.h>


namespace {

const rgb_color kInk = { 48, 48, 52, 255 };
const rgb_color kBlue = { 38, 104, 196, 255 };
const rgb_color kLightBlue = { 196, 218, 248, 255 };
const rgb_color kRed = { 214, 44, 36, 255 };
const rgb_color kWhite = { 255, 255, 255, 255 };
const rgb_color kPaper = { 250, 250, 246, 255 };
const rgb_color kGray = { 150, 150, 156, 255 };
const rgb_color kLightGray = { 214, 214, 218, 255 };
const rgb_color kYellow = { 255, 222, 0, 170 };
const rgb_color kGreen = { 70, 160, 70, 255 };
const rgb_color kBrown = { 178, 126, 70, 255 };


void
Box(BView* v, BRect r, rgb_color fill, rgb_color line, float pen = 1)
{
	v->SetHighColor(fill);
	v->FillRect(r);
	v->SetPenSize(pen);
	v->SetHighColor(line);
	v->StrokeRect(r);
}


void
Triangle(BView* v, BPoint a, BPoint b, BPoint c, rgb_color color)
{
	BPoint points[3] = { a, b, c };
	v->SetHighColor(color);
	v->FillPolygon(points, 3);
}


void
Magnifier(BView* v, bool plus)
{
	v->SetPenSize(1.5);
	v->SetHighColor(kWhite);
	v->FillEllipse(BRect(1.5, 1.5, 10.5, 10.5));
	v->SetHighColor(kInk);
	v->StrokeEllipse(BRect(1.5, 1.5, 10.5, 10.5));
	v->SetPenSize(2.5);
	v->StrokeLine(BPoint(10, 10), BPoint(14, 14));
	v->SetPenSize(1.5);
	v->SetHighColor(kBlue);
	v->StrokeLine(BPoint(4, 6), BPoint(8, 6));
	if (plus)
		v->StrokeLine(BPoint(6, 4), BPoint(6, 8));
}


void
CurvedArrow(BView* v)
{
	// an arc over the top, its head at the left end pointing down
	v->SetPenSize(2);
	v->SetHighColor(kBlue);
	v->StrokeArc(BRect(3, 4, 13, 14), 0, 160);
	Triangle(v, BPoint(0.5, 8), BPoint(6.5, 8), BPoint(3.5, 12.5), kBlue);
}


void
RotateArrow(BView* v)
{
	// a picture and an arrow turning counterclockwise
	Box(v, BRect(5.5, 5.5, 10.5, 10.5), kLightBlue, kInk);
	v->SetPenSize(1.5);
	v->SetHighColor(kBlue);
	v->StrokeArc(BRect(1.5, 1.5, 14.5, 14.5), 20, 230);
	Triangle(v, BPoint(9, 11.5), BPoint(9, 16), BPoint(12.5, 13.5), kBlue);
}


void
DrawIcon(BView* v, int32 icon)
{
	v->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	switch (icon) {
		case kIconSelect:
		{
			BPoint arrow[7] = { BPoint(4, 1), BPoint(4, 13), BPoint(7, 10),
				BPoint(9.5, 15), BPoint(11.5, 14), BPoint(9, 9),
				BPoint(13, 9) };
			v->SetHighColor(kWhite);
			v->FillPolygon(arrow, 7);
			v->SetHighColor(kInk);
			v->SetPenSize(1);
			v->StrokePolygon(arrow, 7);
			break;
		}
		case kIconRectangle:
			Box(v, BRect(1.5, 3.5, 14.5, 12.5), kLightBlue, kBlue, 1.5);
			break;
		case kIconEllipse:
			v->SetHighColor(kLightBlue);
			v->FillEllipse(BRect(1.5, 3, 14.5, 13));
			v->SetPenSize(1.5);
			v->SetHighColor(kBlue);
			v->StrokeEllipse(BRect(1.5, 3, 14.5, 13));
			break;
		case kIconLine:
			v->SetPenSize(2);
			v->SetHighColor(kBlue);
			v->StrokeLine(BPoint(2, 14), BPoint(14, 2));
			break;
		case kIconArrow:
			v->SetPenSize(2);
			v->SetHighColor(kBlue);
			v->StrokeLine(BPoint(2, 14), BPoint(10.5, 5.5));
			Triangle(v, BPoint(15, 1), BPoint(7, 4), BPoint(12, 9), kBlue);
			break;
		case kIconFreehand:
		{
			BShape shape;
			shape.MoveTo(BPoint(1.5, 11));
			BPoint c1[3] = { BPoint(3, 3), BPoint(6, 3), BPoint(7.5, 8) };
			shape.BezierTo(c1);
			BPoint c2[3] = { BPoint(9, 13), BPoint(12, 13), BPoint(14.5, 4) };
			shape.BezierTo(c2);
			v->SetPenSize(2);
			v->SetHighColor(kBlue);
			v->MovePenTo(B_ORIGIN);
			v->StrokeShape(&shape);
			break;
		}
		case kIconText:
			v->SetHighColor(kInk);
			v->FillRect(BRect(2, 2, 14, 4));
			v->FillRect(BRect(7, 4, 9, 14));
			v->FillRect(BRect(5, 13, 11, 14));
			break;
		case kIconBubble:
		{
			BPoint tail[3] = { BPoint(4, 10), BPoint(3, 15), BPoint(9, 10) };
			v->SetHighColor(kWhite);
			v->FillRoundRect(BRect(1.5, 1.5, 14.5, 10.5), 3, 3);
			v->FillPolygon(tail, 3);
			v->SetPenSize(1);
			v->SetHighColor(kInk);
			v->StrokeRoundRect(BRect(1.5, 1.5, 14.5, 10.5), 3, 3);
			v->StrokeLine(tail[0], tail[1]);
			v->StrokeLine(tail[1], tail[2]);
			v->SetHighColor(kWhite);
			v->StrokeLine(BPoint(4.5, 10.5), BPoint(8.5, 10.5));
			v->SetHighColor(kGray);
			v->FillRect(BRect(4, 4, 12, 4.5));
			v->FillRect(BRect(4, 7, 10, 7.5));
			break;
		}
		case kIconCounter:
		{
			v->SetHighColor(kRed);
			v->FillEllipse(BRect(1, 1, 15, 15));
			BFont font(be_bold_font);
			font.SetSize(10);
			v->SetFont(&font);
			v->SetHighColor(kWhite);
			v->SetDrawingMode(B_OP_ALPHA);
			float width = font.StringWidth("1");
			v->DrawString("1", BPoint(8 - width / 2, 11.5));
			break;
		}
		case kIconHighlight:
			v->SetHighColor(kInk);
			v->FillRect(BRect(2, 3, 14, 4));
			v->FillRect(BRect(2, 7.5, 14, 8.5));
			v->FillRect(BRect(2, 12, 10, 13));
			v->SetHighColor(kYellow);
			v->FillRect(BRect(1, 5.5, 15, 10.5));
			break;
		case kIconObfuscate:
			for (int y = 0; y < 4; y++) {
				for (int x = 0; x < 4; x++) {
					uint8 level = ((x * 5 + y * 3) % 4) * 40 + 70;
					rgb_color c = { level, level, (uint8)(level + 20), 255 };
					v->SetHighColor(c);
					v->FillRect(BRect(x * 4, y * 4, x * 4 + 3.9, y * 4 + 3.9));
				}
			}
			break;
		case kIconCrop:
			v->SetPenSize(2);
			v->SetHighColor(kInk);
			v->StrokeLine(BPoint(4, 1), BPoint(4, 12));
			v->StrokeLine(BPoint(4, 12), BPoint(15, 12));
			v->SetHighColor(kBlue);
			v->StrokeLine(BPoint(1, 4), BPoint(12, 4));
			v->StrokeLine(BPoint(12, 4), BPoint(12, 15));
			break;

		case kIconSave:
			v->SetHighColor(kBlue);
			v->FillRoundRect(BRect(1.5, 1.5, 14.5, 14.5), 2, 2);
			v->SetHighColor(kWhite);
			v->FillRect(BRect(4, 1.5, 12, 7));
			v->SetHighColor(kInk);
			v->FillRect(BRect(5, 10, 11, 14.5));
			v->SetHighColor(kLightGray);
			v->FillRect(BRect(9, 11, 10, 13.5));
			break;
		case kIconCopyImage:
			Box(v, BRect(2.5, 2.5, 13.5, 15.5), kBrown, kInk);
			v->SetHighColor(kInk);
			v->FillRoundRect(BRect(5.5, 0.5, 10.5, 4), 1, 1);
			Box(v, BRect(4.5, 5.5, 11.5, 13.5), kLightBlue, kInk);
			Triangle(v, BPoint(5, 13), BPoint(8, 8), BPoint(11, 13), kGreen);
			break;
		case kIconPrint:
			Box(v, BRect(3.5, 0.5, 12.5, 6.5), kPaper, kInk);
			Box(v, BRect(0.5, 5.5, 15.5, 12.5), kLightGray, kInk);
			Box(v, BRect(3.5, 9.5, 12.5, 15.5), kPaper, kInk);
			v->SetHighColor(kGreen);
			v->FillRect(BRect(12, 7, 13.5, 8));
			break;
		case kIconCut:
			v->SetPenSize(1.5);
			v->SetHighColor(kInk);
			v->StrokeLine(BPoint(5, 10), BPoint(11, 1));
			v->StrokeLine(BPoint(11, 10), BPoint(5, 1));
			v->SetHighColor(kRed);
			v->StrokeEllipse(BRect(1.5, 9.5, 6.5, 14.5));
			v->StrokeEllipse(BRect(9.5, 9.5, 14.5, 14.5));
			break;
		case kIconCopy:
			Box(v, BRect(1.5, 0.5, 10.5, 11.5), kPaper, kInk);
			Box(v, BRect(5.5, 4.5, 14.5, 15.5), kPaper, kInk);
			v->SetHighColor(kGray);
			v->FillRect(BRect(7.5, 7.5, 12.5, 8));
			v->FillRect(BRect(7.5, 10.5, 12.5, 11));
			break;
		case kIconPaste:
			Box(v, BRect(1.5, 2.5, 11.5, 15.5), kBrown, kInk);
			v->SetHighColor(kInk);
			v->FillRoundRect(BRect(4, 0.5, 9, 4), 1, 1);
			Box(v, BRect(6.5, 6.5, 14.5, 15.5), kPaper, kInk);
			break;
		case kIconUndo:
		case kIconRedo:
			CurvedArrow(v);
			break;
		case kIconDelete:
			v->SetPenSize(2.5);
			v->SetHighColor(kRed);
			v->StrokeLine(BPoint(3, 3), BPoint(13, 13));
			v->StrokeLine(BPoint(13, 3), BPoint(3, 13));
			break;
		case kIconToFront:
			Box(v, BRect(1.5, 1.5, 9.5, 9.5), kPaper, kGray);
			Box(v, BRect(6.5, 6.5, 14.5, 14.5), kLightBlue, kBlue, 1.5);
			break;
		case kIconToBack:
			Box(v, BRect(1.5, 1.5, 9.5, 9.5), kLightBlue, kBlue, 1.5);
			Box(v, BRect(6.5, 6.5, 14.5, 14.5), kPaper, kGray);
			break;
		case kIconRotateLeft:
		case kIconRotateRight:
			RotateArrow(v);
			break;
		case kIconZoomIn:
		case kIconZoomOut:
			Magnifier(v, icon == kIconZoomIn);
			break;
	}
}

}	// namespace


BBitmap*
CreateIcon(int32 icon, float size)
{
	BRect bounds(0, 0, size - 1, size - 1);
	BBitmap canvas(bounds, B_BITMAP_ACCEPTS_VIEWS, B_RGBA32);
	if (canvas.InitCheck() != B_OK)
		return NULL;
	memset(canvas.Bits(), 0, canvas.BitsLength());
	BView* view = new BView(bounds, "icon", B_FOLLOW_NONE, 0);
	canvas.AddChild(view);
	if (canvas.Lock()) {
		float scale = size / 16;
		bool mirror = icon == kIconRedo || icon == kIconRotateRight;
		view->SetTransform(BAffineTransform(mirror ? -scale : scale, 0, 0,
			scale, mirror ? size : 0, 0));
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		DrawIcon(view, icon);
		view->Sync();
		canvas.Unlock();
	}
	BBitmap* icon32 = new BBitmap(bounds, B_RGBA32);
	memcpy(icon32->Bits(), canvas.Bits(),
		std::min(icon32->BitsLength(), canvas.BitsLength()));
	return icon32;
}
