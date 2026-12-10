/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_CANVAS_VIEW_H
#define POWERSNIP_CANVAS_VIEW_H

// The editor's drawing surface: shows the rendered document at the zoom
// factor, and turns mouse and keyboard input into document changes for the
// current tool (draw, select, move, resize, crop, edit text in place).

#include <View.h>

#include "EditorDocument.h"

class BBitmap;
class BTextView;


class CanvasView : public BView {
public:
								CanvasView(psnip::EditorDocument* document);
	virtual						~CanvasView();

			void				SetTool(int32 tool);
			int32				Tool() const { return fTool; }

			void				SetZoom(float zoom);
			float				Zoom() const { return fZoom; }
			float				FitZoom() const;

			//!	Re-render after a change of the document.
			void				DocumentChanged();

			void				SetCropMode(int32 mode);
			bool				HasCropRect() const { return fHasCrop; }
			void				ApplyCrop();
			void				CancelCrop();

			bool				IsEditingText() const
									{ return fTextEditor != NULL; }
			void				BeginTextEditing(int32 id);
			void				FinishTextEditing();

			void				Nudge(float dx, float dy);
			void				DeleteSelection();

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);
	virtual	void				MessageReceived(BMessage* message);

private:
	enum DragMode {
		kDragNone,
		kDragCreate,
		kDragMove,
		kDragHandle,
		kDragRubberBand,
		kDragCrop,
		kDragCropHandle,
		kDragCropMove,
		kDragStrip
	};

			psnip::Point		_ToDocument(BPoint where) const;
			BPoint				_ToView(const psnip::Point& point) const;
			BRect				_ToView(const psnip::Rect& rect) const;
			psnip::Point		_Clamp(const psnip::Point& point) const;
			void				_UpdateScrollBars();
			void				_Render();
			void				_DrawHandle(BPoint center);
			void				_DrawOverlays();
			void				_UpdateCursor(BPoint where);
			void				_Notify(uint32 what);
			void				_Commit(const char* name,
									const char* mergeKey = "");
			psnip::Element		_CropElement() const;

			psnip::EditorDocument* fDocument;
			BBitmap*			fRendered;
			bool				fDirty;
			float				fZoom;
			int32				fTool;
			int32				fCropMode;

			DragMode			fDrag;
			psnip::DocumentState fBefore;
			psnip::Point		fDragStart;
			psnip::Point		fLast;
			psnip::Element		fOriginal;
			int32				fDragId;
			int					fHandle;
			psnip::Rect			fRubberBand;

			bool				fHasCrop;
			psnip::Rect			fCrop;

			BTextView*			fTextEditor;
			int32				fEditingId;
			psnip::DocumentState fEditBefore;
};

#endif	// POWERSNIP_CANVAS_VIEW_H
