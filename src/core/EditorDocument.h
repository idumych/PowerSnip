/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_EDITOR_DOCUMENT_H
#define POWERSNIP_EDITOR_DOCUMENT_H


#include <memory>
#include <string>
#include <vector>

#include "Element.h"
#include "PixelImage.h"
#include "UndoStack.h"


namespace psnip {


class EditorDocument;


//!	Everything undo restores. The image is shared between states until an
//	image operation replaces it, so element edits cost no pixel copies.
struct DocumentState {
	std::shared_ptr<const PixelImage> image;
	std::vector<Element>	elements;
	int32_t					nextId = 1;
	int						counterStart = 1;
};


//!	An undo step that swaps two whole document states. Steps with the same
//	non-empty merge key in a row (arrow-key nudges, typing a value) fold
//	into one.
class StateCommand : public UndoCommand {
public:
							StateCommand(EditorDocument* document,
								const std::string& name,
								const DocumentState& before,
								const DocumentState& after,
								const std::string& mergeKey);

	virtual	void			Do();
	virtual	void			Undo();
	virtual	std::string		Name() const { return fName; }
	virtual	bool			MergeWith(const UndoCommand& next);

private:
			EditorDocument*	fDocument;
			std::string		fName;
			std::string		fMergeKey;
			DocumentState	fBefore;
			DocumentState	fAfter;
};


class EditorDocument {
public:
							EditorDocument();

	// the base image
			void			SetImage(const PixelImage& image);
			const PixelImage&	GetImage() const { return *fState.image; }
			int				Width() const { return fState.image->Width(); }
			int				Height() const
								{ return fState.image->Height(); }
			//!	Replaces the image and maps every element's geometry with
			//	\a map (identity when empty). Not undoable by itself.
			void			ReplaceImage(const PixelImage& image,
								const std::function<Point(const Point&)>&
									map = nullptr);

	// elements, back to front
			const std::vector<Element>& Elements() const
								{ return fState.elements; }
			Element*		FindElement(int32_t id);
			const Element*	FindElement(int32_t id) const;
			int				IndexOf(int32_t id) const;
			int32_t			AddElement(const Element& element);
			void			ReplaceElement(const Element& element);
			void			RemoveElements(const std::vector<int32_t>& ids);
			int32_t			NextId() const { return fState.nextId; }

			int32_t			HitTest(const Point& where,
								float tolerance) const;
			std::vector<int32_t> ElementsIn(const Rect& area) const;

			void			BringToFront(const std::vector<int32_t>& ids);
			void			SendToBack(const std::vector<int32_t>& ids);
			void			BringForward(const std::vector<int32_t>& ids);
			void			SendBackward(const std::vector<int32_t>& ids);

			//!	Counters are numbered in the order they were added (by id),
			//	so deleting one renumbers the rest.
			void			RenumberCounters();
			int				CounterStart() const
								{ return fState.counterStart; }
			void			SetCounterStart(int start);

	// selection (not part of the undo state)
			const std::vector<int32_t>& Selection() const
								{ return fSelection; }
			bool			IsSelected(int32_t id) const;
			void			Select(int32_t id, bool extend = false);
			void			Deselect(int32_t id);
			void			SetSelection(const std::vector<int32_t>& ids);
			void			SelectAll();
			void			ClearSelection() { fSelection.clear(); }

	// undo
			DocumentState	Snapshot() const { return fState; }
			void			Restore(const DocumentState& state);
			//!	Records the change from \a before to the current state as
			//	one undoable step. Does nothing if nothing changed.
			bool			Commit(const std::string& name,
								const DocumentState& before,
								const std::string& mergeKey = "");
			bool			CanUndo() const { return fUndo.CanUndo(); }
			bool			CanRedo() const { return fUndo.CanRedo(); }
			std::string		UndoName() const { return fUndo.UndoName(); }
			std::string		RedoName() const { return fUndo.RedoName(); }
			void			Undo() { fUndo.Undo(); }
			void			Redo() { fUndo.Redo(); }
			void			ClearHistory() { fUndo.Clear(); }
			size_t			HistorySize() const { return fUndo.Count(); }

			bool			IsModified() const { return !fUndo.IsClean(); }
			void			MarkSaved() { fUndo.MarkClean(); }

	// image operations: each one is a single undoable step
			bool			Crop(const Rect& area);
			bool			RemoveStrip(bool horizontal, int from, int to);
			void			Rotate(bool clockwise);
			void			Flip(bool horizontal);
			bool			Resize(int width, int height);
			void			AddBorder(int width, uint32_t color);
			void			AddDropShadow(int size, int offset);
			void			TornEdge(int toothHeight, int toothWidth,
								int sides);
			void			Grayscale();
			void			Invert();
			bool			AutoCrop(int tolerance);

private:
			void			_PruneSelection();

			DocumentState	fState;
			std::vector<int32_t> fSelection;

			UndoStack		fUndo;
};


}	// namespace psnip


#endif	// POWERSNIP_EDITOR_DOCUMENT_H
