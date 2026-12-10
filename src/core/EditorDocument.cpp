/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "EditorDocument.h"

#include <algorithm>


namespace psnip {


static bool
SameState(const DocumentState& a, const DocumentState& b)
{
	return a.image == b.image && a.elements == b.elements
		&& a.nextId == b.nextId && a.counterStart == b.counterStart;
}


StateCommand::StateCommand(EditorDocument* document, const std::string& name,
	const DocumentState& before, const DocumentState& after,
	const std::string& mergeKey)
	:
	fDocument(document),
	fName(name),
	fMergeKey(mergeKey),
	fBefore(before),
	fAfter(after)
{
}


void
StateCommand::Do()
{
	fDocument->Restore(fAfter);
}


void
StateCommand::Undo()
{
	fDocument->Restore(fBefore);
}


bool
StateCommand::MergeWith(const UndoCommand& next)
{
	const StateCommand* other = dynamic_cast<const StateCommand*>(&next);
	if (other == NULL || fMergeKey.empty() || other->fMergeKey != fMergeKey)
		return false;
	fAfter = other->fAfter;
	return true;
}


// #pragma mark - EditorDocument


EditorDocument::EditorDocument()
	:
	fUndo(200)
{
	fState.image = std::make_shared<PixelImage>();
}


void
EditorDocument::SetImage(const PixelImage& image)
{
	fState = DocumentState();
	fState.image = std::make_shared<PixelImage>(image);
	fSelection.clear();
	ClearHistory();
}


void
EditorDocument::ReplaceImage(const PixelImage& image,
	const std::function<Point(const Point&)>& map)
{
	fState.image = std::make_shared<PixelImage>(image);
	if (map) {
		for (Element& element : fState.elements)
			element.Transform(map);
	}
}


Element*
EditorDocument::FindElement(int32_t id)
{
	int index = IndexOf(id);
	return index < 0 ? NULL : &fState.elements[index];
}


const Element*
EditorDocument::FindElement(int32_t id) const
{
	int index = IndexOf(id);
	return index < 0 ? NULL : &fState.elements[index];
}


int
EditorDocument::IndexOf(int32_t id) const
{
	for (size_t i = 0; i < fState.elements.size(); i++) {
		if (fState.elements[i].id == id)
			return (int)i;
	}
	return -1;
}


int32_t
EditorDocument::AddElement(const Element& element)
{
	Element added = element;
	added.id = fState.nextId++;
	added.Normalize();
	fState.elements.push_back(added);
	RenumberCounters();
	return added.id;
}


void
EditorDocument::ReplaceElement(const Element& element)
{
	Element* existing = FindElement(element.id);
	if (existing == NULL)
		return;
	*existing = element;
	RenumberCounters();
}


void
EditorDocument::RemoveElements(const std::vector<int32_t>& ids)
{
	std::vector<Element>& elements = fState.elements;
	elements.erase(std::remove_if(elements.begin(), elements.end(),
		[&](const Element& e) {
			return std::find(ids.begin(), ids.end(), e.id) != ids.end();
		}), elements.end());
	RenumberCounters();
	_PruneSelection();
}


int32_t
EditorDocument::HitTest(const Point& where, float tolerance) const
{
	for (size_t i = fState.elements.size(); i-- > 0;) {
		if (fState.elements[i].HitTest(where, tolerance))
			return fState.elements[i].id;
	}
	return -1;
}


std::vector<int32_t>
EditorDocument::ElementsIn(const Rect& area) const
{
	std::vector<int32_t> ids;
	for (const Element& element : fState.elements) {
		Rect bounds = element.Bounds();
		if (area.Contains(Point(bounds.left, bounds.top))
			&& area.Contains(Point(bounds.right, bounds.bottom)))
			ids.push_back(element.id);
	}
	return ids;
}


static bool
Contains(const std::vector<int32_t>& ids, int32_t id)
{
	return std::find(ids.begin(), ids.end(), id) != ids.end();
}


void
EditorDocument::BringToFront(const std::vector<int32_t>& ids)
{
	std::stable_partition(fState.elements.begin(), fState.elements.end(),
		[&](const Element& e) { return !Contains(ids, e.id); });
}


void
EditorDocument::SendToBack(const std::vector<int32_t>& ids)
{
	std::stable_partition(fState.elements.begin(), fState.elements.end(),
		[&](const Element& e) { return Contains(ids, e.id); });
}


void
EditorDocument::BringForward(const std::vector<int32_t>& ids)
{
	std::vector<Element>& elements = fState.elements;
	for (size_t i = elements.size() - 1; i-- > 0;) {
		if (Contains(ids, elements[i].id) && !Contains(ids, elements[i + 1].id))
			std::swap(elements[i], elements[i + 1]);
	}
}


void
EditorDocument::SendBackward(const std::vector<int32_t>& ids)
{
	std::vector<Element>& elements = fState.elements;
	for (size_t i = 1; i < elements.size(); i++) {
		if (Contains(ids, elements[i].id) && !Contains(ids, elements[i - 1].id))
			std::swap(elements[i], elements[i - 1]);
	}
}


void
EditorDocument::RenumberCounters()
{
	std::vector<Element*> counters;
	for (Element& element : fState.elements) {
		if (element.type == kCounter)
			counters.push_back(&element);
	}
	std::sort(counters.begin(), counters.end(),
		[](const Element* a, const Element* b) { return a->id < b->id; });
	for (size_t i = 0; i < counters.size(); i++)
		counters[i]->number = fState.counterStart + (int)i;
}


void
EditorDocument::SetCounterStart(int start)
{
	fState.counterStart = start;
	RenumberCounters();
}


// #pragma mark - selection


bool
EditorDocument::IsSelected(int32_t id) const
{
	return Contains(fSelection, id);
}


void
EditorDocument::Select(int32_t id, bool extend)
{
	if (!extend)
		fSelection.clear();
	if (IndexOf(id) >= 0 && !IsSelected(id))
		fSelection.push_back(id);
}


void
EditorDocument::Deselect(int32_t id)
{
	fSelection.erase(std::remove(fSelection.begin(), fSelection.end(), id),
		fSelection.end());
}


void
EditorDocument::SetSelection(const std::vector<int32_t>& ids)
{
	fSelection = ids;
	_PruneSelection();
}


void
EditorDocument::SelectAll()
{
	fSelection.clear();
	for (const Element& element : fState.elements)
		fSelection.push_back(element.id);
}


void
EditorDocument::_PruneSelection()
{
	fSelection.erase(std::remove_if(fSelection.begin(), fSelection.end(),
		[&](int32_t id) { return IndexOf(id) < 0; }), fSelection.end());
}


// #pragma mark - undo


void
EditorDocument::Restore(const DocumentState& state)
{
	fState = state;
	_PruneSelection();
}


bool
EditorDocument::Commit(const std::string& name, const DocumentState& before,
	const std::string& mergeKey)
{
	if (SameState(before, fState))
		return false;
	fUndo.Push(std::unique_ptr<UndoCommand>(
		new StateCommand(this, name, before, fState, mergeKey)));
	return true;
}


// #pragma mark - image operations


bool
EditorDocument::Crop(const Rect& area)
{
	int x = std::max(0, (int)std::floor(area.left));
	int y = std::max(0, (int)std::floor(area.top));
	int right = std::min(Width(), (int)std::ceil(area.right));
	int bottom = std::min(Height(), (int)std::ceil(area.bottom));
	if (right - x < 1 || bottom - y < 1)
		return false;
	if (x == 0 && y == 0 && right == Width() && bottom == Height())
		return false;
	DocumentState before = Snapshot();
	ReplaceImage(CropImage(GetImage(), x, y, right - x, bottom - y),
		[=](const Point& p) { return Point(p.x - x, p.y - y); });
	Commit("Crop", before);
	return true;
}


bool
EditorDocument::RemoveStrip(bool horizontal, int from, int to)
{
	if (from > to)
		std::swap(from, to);
	PixelImage result = psnip::RemoveStrip(GetImage(), horizontal, from, to);
	if (result.Width() == Width() && result.Height() == Height())
		return false;
	int cut = horizontal ? Height() - result.Height()
		: Width() - result.Width();
	from = std::max(0, from);
	float start = from;
	float stop = from + cut;
	auto collapse = [=](float v) {
		if (v >= stop)
			return v - cut;
		if (v > start)
			return start;
		return v;
	};
	DocumentState before = Snapshot();
	ReplaceImage(result, [=](const Point& p) {
		return horizontal ? Point(p.x, collapse(p.y))
			: Point(collapse(p.x), p.y);
	});
	Commit(horizontal ? "Remove horizontal strip" : "Remove vertical strip",
		before);
	return true;
}


void
EditorDocument::Rotate(bool clockwise)
{
	float w = Width();
	float h = Height();
	DocumentState before = Snapshot();
	ReplaceImage(RotateImage(GetImage(), clockwise), [=](const Point& p) {
		return clockwise ? Point(h - p.y, p.x) : Point(p.y, w - p.x);
	});
	Commit(clockwise ? "Rotate clockwise" : "Rotate counterclockwise",
		before);
}


void
EditorDocument::Flip(bool horizontal)
{
	float w = Width();
	float h = Height();
	DocumentState before = Snapshot();
	ReplaceImage(FlipImage(GetImage(), horizontal), [=](const Point& p) {
		return horizontal ? Point(w - p.x, p.y) : Point(p.x, h - p.y);
	});
	Commit(horizontal ? "Flip horizontally" : "Flip vertically", before);
}


bool
EditorDocument::Resize(int width, int height)
{
	if (width < 1 || height < 1 || (width == Width() && height == Height())
		|| GetImage().IsEmpty())
		return false;
	float sx = (float)width / Width();
	float sy = (float)height / Height();
	DocumentState before = Snapshot();
	ReplaceImage(ResizeImage(GetImage(), width, height),
		[=](const Point& p) { return Point(p.x * sx, p.y * sy); });
	Commit("Resize", before);
	return true;
}


void
EditorDocument::AddBorder(int width, uint32_t color)
{
	DocumentState before = Snapshot();
	ReplaceImage(psnip::AddBorder(GetImage(), width, color),
		[=](const Point& p) { return Point(p.x + width, p.y + width); });
	Commit("Add border", before);
}


void
EditorDocument::AddDropShadow(int size, int offset)
{
	int margin = 0;
	PixelImage result = psnip::AddDropShadow(GetImage(), size, offset, &margin);
	DocumentState before = Snapshot();
	ReplaceImage(result,
		[=](const Point& p) { return Point(p.x + margin, p.y + margin); });
	Commit("Add drop shadow", before);
}


void
EditorDocument::TornEdge(int toothHeight, int toothWidth, int sides)
{
	DocumentState before = Snapshot();
	ReplaceImage(psnip::TornEdge(GetImage(), toothHeight, toothWidth, sides,
		(uint32_t)(Width() * 31 + Height())));
	Commit("Torn edge", before);
}


void
EditorDocument::Grayscale()
{
	PixelImage result = GetImage();
	psnip::Grayscale(result.Buffer());
	DocumentState before = Snapshot();
	ReplaceImage(result);
	Commit("Grayscale", before);
}


void
EditorDocument::Invert()
{
	PixelImage result = GetImage();
	psnip::Invert(result.Buffer());
	DocumentState before = Snapshot();
	ReplaceImage(result);
	Commit("Invert", before);
}


bool
EditorDocument::AutoCrop(int tolerance)
{
	int left, top, right, bottom;
	if (!AutoCropBounds(GetImage(), tolerance, &left, &top, &right, &bottom))
		return false;
	return Crop(Rect(left, top, right + 1, bottom + 1));
}


}	// namespace psnip
