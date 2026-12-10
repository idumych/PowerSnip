/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_TOOL_ICONS_H
#define POWERSNIP_TOOL_ICONS_H

// PowerSnip's own toolbar icons, drawn in code on a 16x16 grid and scaled
// to the requested size. Simple flat shapes in Haiku's toolbar style.

#include <SupportDefs.h>

class BBitmap;


enum IconId {
	// tools, in EditorTool order
	kIconSelect = 0,
	kIconRectangle,
	kIconEllipse,
	kIconLine,
	kIconArrow,
	kIconFreehand,
	kIconText,
	kIconBubble,
	kIconCounter,
	kIconHighlight,
	kIconObfuscate,
	kIconCrop,
	// commands
	kIconSave,
	kIconCopyImage,
	kIconPrint,
	kIconCut,
	kIconCopy,
	kIconPaste,
	kIconUndo,
	kIconRedo,
	kIconDelete,
	kIconToFront,
	kIconToBack,
	kIconRotateLeft,
	kIconRotateRight,
	kIconZoomIn,
	kIconZoomOut,
	kIconCount
};


//! A new B_RGBA32 bitmap of \a size x \a size pixels; the caller owns it.
BBitmap* CreateIcon(int32 icon, float size);

#endif	// POWERSNIP_TOOL_ICONS_H
