/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_EDITOR_DEFS_H
#define POWERSNIP_EDITOR_DEFS_H

// Message codes and tools of the image editor (src/editor/).

#include <SupportDefs.h>


#define POWERSNIP_DOCUMENT_TYPE "application/x-vnd.idumych-PowerSnip-document"
static const char* const kDocumentExtension = "powersnip";
// Objects on the clipboard: the element lines of the .powersnip format
static const char* const kElementsClipboardType
	= "application/x-vnd.idumych-PowerSnip-elements";


enum EditorTool {
	kToolSelect = 0,
	kToolRectangle,
	kToolEllipse,
	kToolLine,
	kToolArrow,
	kToolFreehand,
	kToolText,
	kToolBubble,
	kToolCounter,
	kToolHighlight,
	kToolObfuscate,
	kToolCrop,
	kToolCount
};


enum {
	// File
	kMsgEditorOpen			= 'EDop',
	kMsgEditorOpenClipboard	= 'EDoc',
	kMsgEditorSave			= 'EDsv',
	kMsgEditorSaveAs		= 'EDsa',
	kMsgEditorSavePanel		= 'EDsp',	// save panel reply
	kMsgEditorCopyImage		= 'EDci',
	kMsgEditorPrint			= 'EDpr',

	// Edit
	kMsgEditorUndo			= 'EDun',
	kMsgEditorRedo			= 'EDre',
	kMsgEditorCut			= 'EDct',
	kMsgEditorCopy			= 'EDcp',
	kMsgEditorPaste			= 'EDps',
	kMsgEditorDuplicate		= 'EDdu',
	kMsgEditorDelete		= 'EDdl',
	kMsgEditorSelectAll		= 'EDal',
	kMsgEditorSelectNone	= 'EDsn',

	// Object
	kMsgEditorTool			= 'EDtl',	// "tool" int32
	kMsgEditorArrange		= 'EDar',	// "how" int32: 0 front, 1 forward,
										// 2 backward, 3 back
	kMsgEditorAutoCrop		= 'EDac',
	kMsgEditorResizeImage	= 'EDri',	// opens the dialog
	kMsgEditorDoResize		= 'EDdr',	// "width", "height" int32
	kMsgEditorRotate		= 'EDrt',	// "clockwise" bool
	kMsgEditorFlip			= 'EDfl',	// "horizontal" bool
	kMsgEditorEffect		= 'EDef',	// "effect" int32 (below)
	kMsgEditorCropApply		= 'EDca',
	kMsgEditorCropCancel	= 'EDcc',

	// View
	kMsgEditorZoom			= 'EDzm',	// "zoom" float, 0 = fit
	kMsgEditorZoomIn		= 'EDzi',
	kMsgEditorZoomOut		= 'EDzo',

	// Help
	kMsgEditorHelp			= 'EDhp',

	// Property bar -> window: a property of the tool/selection changed.
	// "property" int32 (below) and "value" int32 / "color" uint32 /
	// "string" string
	kMsgEditorProperty		= 'EDpp',

	// Canvas -> window
	kMsgEditorDocumentChanged = 'EDch',	// re-render, update menus
	kMsgEditorSelectionChanged = 'EDsc',
	kMsgEditorZoomChanged	= 'EDzc',
	kMsgEditorToolDone		= 'EDtd',	// back to the select tool
};


enum EditorEffect {
	kEffectBorder = 0,
	kEffectDropShadow,
	kEffectTornEdge,
	kEffectGrayscale,
	kEffectInvert
};


enum EditorProperty {
	kPropLineWidth = 0,
	kPropLineColor,
	kPropFillColor,
	kPropShadow,
	kPropArrowHeads,
	kPropFontFamily,
	kPropFontSize,
	kPropBold,
	kPropItalic,
	kPropAlignment,
	kPropHighlightMode,
	kPropObfuscateMode,
	kPropPixelSize,
	kPropBlurRadius,
	kPropBrightness,
	kPropMagnification,
	kPropCropMode,
	kPropCounterStart
};


enum CropMode {
	kCropRectangle = 0,
	kCropRemoveHorizontal,
	kCropRemoveVertical
};


#endif	// POWERSNIP_EDITOR_DEFS_H
