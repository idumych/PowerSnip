/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

//	Host tests for the editor's document model (make test).


#include <string.h>

#include "DocumentFile.h"
#include "EditorDocument.h"
#include "Test.h"


using namespace psnip;


static Element
MakeElement(ElementType type, float x1, float y1, float x2, float y2)
{
	Element e;
	e.type = type;
	e.start = Point(x1, y1);
	e.end = Point(x2, y2);
	e.tail = Point(x2 + 30, y2 + 30);
	if (type == kFreehand) {
		e.points.push_back(Point(x1, y1));
		e.points.push_back(Point((x1 + x2) / 2, y2));
		e.points.push_back(Point(x2, y1));
	}
	return e;
}


static PixelImage
Pattern(int w, int h)
{
	PixelImage image(w, h);
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
			image.SetPixel(x, y, MakeColor(x * 7 & 0xff, y * 5 & 0xff,
				(x ^ y) & 0xff));
	return image;
}


TEST(EditorHitTesting)
{
	Element rect = MakeElement(kRectangle, 10, 10, 50, 40);
	rect.lineWidth = 2;
	CHECK(rect.HitTest(Point(10, 25), 2));		// on the left edge
	CHECK(rect.HitTest(Point(30, 40.5f), 2));	// near the bottom edge
	CHECK(!rect.HitTest(Point(30, 25), 2));		// hollow inside
	rect.fillColor = 0xff00ff00;
	CHECK(rect.HitTest(Point(30, 25), 2));		// filled inside
	CHECK(!rect.HitTest(Point(60, 25), 2));

	Element ellipse = MakeElement(kEllipse, 0, 0, 100, 50);
	CHECK(ellipse.HitTest(Point(50, 0), 2));		// top of the outline
	CHECK(ellipse.HitTest(Point(100, 25), 2));
	CHECK(!ellipse.HitTest(Point(50, 25), 2));	// hollow centre
	CHECK(!ellipse.HitTest(Point(2, 2), 2));		// corner of the bounds

	Element line = MakeElement(kLine, 0, 0, 100, 100);
	CHECK(line.HitTest(Point(50, 51), 2));
	CHECK(!line.HitTest(Point(50, 60), 2));
	CHECK(!line.HitTest(Point(110, 110), 2));		// past the end

	Element freehand = MakeElement(kFreehand, 0, 0, 100, 100);
	CHECK(freehand.HitTest(Point(25, 50), 2));
	CHECK(!freehand.HitTest(Point(50, 20), 2));

	Element counter = MakeElement(kCounter, 0, 0, 30, 30);
	CHECK(counter.HitTest(Point(15, 15), 2));		// counters are solid
	CHECK(!counter.HitTest(Point(1, 1), 0));

	Element bubble = MakeElement(kSpeechBubble, 0, 0, 100, 50);
	bubble.tail = Point(150, 120);
	CHECK(bubble.HitTest(Point(50, 25), 2));
	CHECK(bubble.HitTest(Point(100, 73), 3));		// on the tail
	CHECK(!bubble.HitTest(Point(20, 100), 2));

	EditorDocument doc;
	doc.SetImage(PixelImage(200, 200));
	int32_t back = doc.AddElement(MakeElement(kObfuscate, 0, 0, 100, 100));
	int32_t front = doc.AddElement(MakeElement(kText, 50, 50, 150, 150));
	CHECK(doc.HitTest(Point(75, 75), 2) == front);	// topmost wins
	CHECK(doc.HitTest(Point(25, 25), 2) == back);
	CHECK(doc.HitTest(Point(190, 10), 2) == -1);
	doc.SendToBack(std::vector<int32_t>(1, front));
	CHECK(doc.HitTest(Point(75, 75), 2) == back);
	doc.BringForward(std::vector<int32_t>(1, front));
	CHECK(doc.HitTest(Point(75, 75), 2) == front);

	std::vector<int32_t> inside = doc.ElementsIn(Rect(-1, -1, 101, 101));
	CHECK(inside.size() == 1 && inside[0] == back);
}


TEST(EditorHandles)
{
	Element rect = MakeElement(kRectangle, 10, 10, 50, 40);
	CHECK(rect.HandleCount() == 8);
	CHECK(rect.HandleAt(Point(50, 40), 3) == kHandleBottomRight);
	CHECK(rect.HandleAt(Point(30, 10), 3) == kHandleTop);
	Element resized;
	resized.DragHandle(rect, kHandleBottomRight, Point(70, 80));
	CHECK(resized.start == Point(10, 10) && resized.end == Point(70, 80));
	// dragging past the opposite edge flips and stays normalized
	resized.DragHandle(rect, kHandleLeft, Point(60, 25));
	CHECK(resized.start == Point(50, 10) && resized.end == Point(60, 40));

	Element freehand = MakeElement(kFreehand, 0, 0, 100, 100);
	Element scaled;
	scaled.DragHandle(freehand, kHandleBottomRight, Point(50, 50));
	CHECK(scaled.points[1] == Point(25, 50));

	Element arrow = MakeElement(kArrow, 0, 0, 100, 0);
	CHECK(arrow.HandleCount() == 2);
	Element moved;
	moved.DragHandle(arrow, kHandleEnd, Point(100, 100));
	CHECK(moved.start == Point(0, 0) && moved.end == Point(100, 100));

	Element bubble = MakeElement(kSpeechBubble, 0, 0, 100, 50);
	CHECK(bubble.HandleCount() == 9);
	CHECK(bubble.HandleAt(bubble.tail, 2) == kHandleTail);

	Point left, right;
	ArrowHead(Point(100, 0), Point(0, 0), 2, left, right);
	CHECK(left.x < 100 && right.x < 100 && left.y == -right.y);
}


TEST(EditorUndoRedo)
{
	EditorDocument doc;
	doc.SetImage(PixelImage(100, 100));
	CHECK(!doc.CanUndo() && !doc.IsModified());

	DocumentState before = doc.Snapshot();
	int32_t id = doc.AddElement(MakeElement(kRectangle, 1, 1, 20, 20));
	CHECK(doc.Commit("Add rectangle", before));
	CHECK(doc.CanUndo() && doc.UndoName() == "Add rectangle");
	CHECK(doc.IsModified());

	before = doc.Snapshot();
	doc.FindElement(id)->MoveBy(10, 5);
	doc.Commit("Move", before);
	CHECK(doc.FindElement(id)->start == Point(11, 6));

	// nothing changed: no step
	before = doc.Snapshot();
	CHECK(!doc.Commit("Nothing", before));
	CHECK(doc.HistorySize() == 2);

	doc.Undo();
	CHECK(doc.FindElement(id)->start == Point(1, 1));
	CHECK(doc.RedoName() == "Move");
	doc.Undo();
	CHECK(doc.FindElement(id) == NULL && !doc.IsModified());
	doc.Redo();
	doc.Redo();
	CHECK(doc.FindElement(id)->start == Point(11, 6));
	CHECK(!doc.CanRedo());

	// a new step after an undo drops the redo branch
	doc.Undo();
	before = doc.Snapshot();
	doc.Select(id);
	doc.RemoveElements(doc.Selection());
	doc.Commit("Delete", before);
	CHECK(!doc.CanRedo() && doc.Elements().empty());
	CHECK(doc.Selection().empty());
	doc.Undo();
	CHECK(doc.FindElement(id) != NULL);

	// saved state
	doc.MarkSaved();
	CHECK(!doc.IsModified());
	doc.Undo();
	CHECK(doc.IsModified());
	doc.Redo();
	CHECK(!doc.IsModified());

	// image operations are steps too, and share pixels otherwise
	doc.Crop(Rect(10, 10, 60, 50));
	CHECK(doc.Width() == 50 && doc.Height() == 40);
	CHECK(doc.FindElement(id)->start == Point(-9, -9));
	doc.Undo();
	CHECK(doc.Width() == 100 && doc.FindElement(id)->start == Point(1, 1));
	doc.Redo();
	CHECK(doc.Width() == 50);

	// steps with the same merge key fold into one (arrow-key nudges)
	doc.MarkSaved();
	size_t steps = doc.HistorySize();
	for (int i = 0; i < 3; i++) {
		before = doc.Snapshot();
		doc.FindElement(id)->MoveBy(1, 0);
		doc.Commit("Move", before, "nudge");
	}
	CHECK(doc.HistorySize() == steps + 1);
	doc.Undo();
	CHECK(doc.FindElement(id)->start == Point(-9, -9));
	CHECK(!doc.IsModified());
}


TEST(EditorCounters)
{
	EditorDocument doc;
	doc.SetImage(PixelImage(300, 100));
	std::vector<int32_t> ids;
	for (int i = 0; i < 4; i++) {
		ids.push_back(doc.AddElement(
			MakeElement(kCounter, i * 40, 10, i * 40 + 30, 40)));
	}
	doc.AddElement(MakeElement(kRectangle, 0, 0, 10, 10));
	for (int i = 0; i < 4; i++)
		CHECK(doc.FindElement(ids[i])->number == i + 1);

	DocumentState before = doc.Snapshot();
	doc.RemoveElements(std::vector<int32_t>(1, ids[1]));
	doc.Commit("Delete", before);
	CHECK(doc.FindElement(ids[0])->number == 1);
	CHECK(doc.FindElement(ids[2])->number == 2);
	CHECK(doc.FindElement(ids[3])->number == 3);

	// z-order doesn't change numbering
	doc.SendToBack(std::vector<int32_t>(1, ids[3]));
	CHECK(doc.FindElement(ids[3])->number == 3);

	doc.Undo();
	CHECK(doc.FindElement(ids[1])->number == 2);
	CHECK(doc.FindElement(ids[3])->number == 4);

	doc.SetCounterStart(5);
	CHECK(doc.FindElement(ids[0])->number == 5);
	CHECK(doc.FindElement(ids[3])->number == 8);
}


TEST(EditorSerialization)
{
	EditorDocument doc;
	PixelImage image = Pattern(64, 48);
	// a flat area, to exercise runs
	for (int y = 30; y < 48; y++)
		for (int x = 0; x < 64; x++)
			image.SetPixel(x, y, 0xff123456);
	doc.SetImage(image);
	Element text = MakeElement(kText, 5, 5, 60, 30);
	text.text = "Hello = 100%\nsecond line \xc3\xa9";
	text.fontFamily = "Noto Sans";
	text.bold = true;
	text.alignment = kAlignCenter;
	doc.AddElement(text);
	doc.AddElement(MakeElement(kFreehand, 1.5f, 2.25f, 30, 40));
	Element bubble = MakeElement(kSpeechBubble, 10, 10, 40, 30);
	doc.AddElement(bubble);
	Element blur = MakeElement(kObfuscate, 0, 0, 20, 20);
	blur.mode = kObfuscateBlur;
	blur.blurRadius = 7;
	doc.AddElement(blur);
	Element arrow = MakeElement(kArrow, 0, 0, 30, 30);
	arrow.arrowHeads = kArrowHeadStart | kArrowHeadEnd;
	arrow.lineColor = 0x80112233;
	doc.AddElement(arrow);
	doc.AddElement(MakeElement(kCounter, 40, 0, 60, 20));
	doc.SetCounterStart(3);

	std::string data = SerializeDocument(doc);
	CHECK(data.size() < 64 * 48 * 4);

	EditorDocument copy;
	std::string error;
	CHECK(ParseDocument(data, copy, &error));
	CHECK(copy.GetImage() == doc.GetImage());
	CHECK(copy.Elements() == doc.Elements());
	CHECK(copy.CounterStart() == 3);
	CHECK(copy.NextId() == doc.NextId());
	CHECK(!copy.IsModified() && !copy.CanUndo());
	CHECK(SerializeDocument(copy) == data);

	// damage is reported, not crashed on
	EditorDocument broken;
	CHECK(!ParseDocument("hello", broken, &error));
	CHECK(!ParseDocument(data.substr(0, data.size() / 2), broken, &error));
	std::string corrupt = data;
	corrupt[strlen(kDocumentMagic) + 20] ^= 0x55;
	ParseDocument(corrupt, broken, &error);	// must not crash
}


TEST(EditorImageOperations)
{
	PixelImage image = Pattern(40, 30);
	PixelImage rotated = RotateImage(image, true);
	CHECK(rotated.Width() == 30 && rotated.Height() == 40);
	CHECK(rotated.Pixel(29, 0) == image.Pixel(0, 0));
	CHECK(RotateImage(rotated, false) == image);
	CHECK(FlipImage(FlipImage(image, true), true) == image);

	PixelImage strip = RemoveStrip(image, true, 10, 20);
	CHECK(strip.Height() == 20 && strip.Pixel(3, 10) == image.Pixel(3, 20));
	strip = RemoveStrip(image, false, 5, 15);
	CHECK(strip.Width() == 30 && strip.Pixel(5, 3) == image.Pixel(15, 3));

	PixelImage border = AddBorder(image, 3, 0xff000000);
	CHECK(border.Width() == 46 && border.Pixel(0, 0) == 0xff000000
		&& border.Pixel(3, 3) == image.Pixel(0, 0));

	// pixelate changes only the inside of its area
	PixelImage pixelated = image;
	Pixelate(pixelated.Buffer(), Rect(10, 10, 20, 20), 5);
	bool outsideSame = true;
	bool insideChanged = false;
	for (int y = 0; y < 30; y++) {
		for (int x = 0; x < 40; x++) {
			bool inside = x >= 10 && x < 20 && y >= 10 && y < 20;
			if (!inside && pixelated.Pixel(x, y) != image.Pixel(x, y))
				outsideSame = false;
			if (inside && pixelated.Pixel(x, y) != image.Pixel(x, y))
				insideChanged = true;
		}
	}
	CHECK(outsideSame && insideChanged);
	CHECK(pixelated.Pixel(10, 10) == pixelated.Pixel(14, 14));

	// blur of a flat area stays flat, and an edge gets soft
	PixelImage flat(20, 20, 0xff808080);
	BoxBlur(flat.Buffer(), Rect(0, 0, 20, 20), 3);
	CHECK(flat.Pixel(10, 10) == 0xff808080);
	PixelImage edge(20, 1, 0xff000000);
	for (int x = 10; x < 20; x++)
		edge.SetPixel(x, 0, 0xffffffff);
	BoxBlur(edge.Buffer(), Rect(0, 0, 20, 1), 2);
	CHECK(ChannelR(edge.Pixel(9, 0)) > 0 && ChannelR(edge.Pixel(10, 0)) < 255);
	CHECK(ChannelR(edge.Pixel(0, 0)) == 0);

	PixelImage marked(4, 4, 0xffffffff);
	HighlightMultiply(marked.Buffer(), Rect(0, 0, 2, 4), 0xffffff00);
	CHECK(marked.Pixel(0, 0) == 0xffffff00 && marked.Pixel(3, 0) == 0xffffffff);

	PixelImage dimmed(4, 4, 0xffc8c8c8);
	DimOutside(dimmed.Buffer(), Rect(1, 1, 3, 3), 50);
	CHECK(dimmed.Pixel(0, 0) == 0xff646464 && dimmed.Pixel(1, 1) == 0xffc8c8c8);

	PixelImage spot = Pattern(20, 20);
	PixelImage original = spot;
	HighlightArea(spot.Buffer(), Rect(5, 5, 10, 10), 50, 2);
	CHECK(spot.Pixel(7, 7) == original.Pixel(7, 7));
	CHECK(spot.Pixel(15, 15) != original.Pixel(15, 15));

	PixelImage colour(4, 4, 0xffff0000);
	GrayscaleOutside(colour.Buffer(), Rect(1, 1, 3, 3));
	CHECK(colour.Pixel(1, 1) == 0xffff0000);
	CHECK(ChannelR(colour.Pixel(0, 0)) == ChannelG(colour.Pixel(0, 0)));

	PixelImage magnified = Pattern(20, 20);
	Magnify(magnified.Buffer(), Rect(0, 0, 20, 20), 2);
	CHECK(magnified.Pixel(10, 10) == Pattern(20, 20).Pixel(10, 10));
	CHECK(magnified.Pixel(0, 0) == Pattern(20, 20).Pixel(5, 5));

	PixelImage framed(30, 20, 0xffffffff);
	framed.SetPixel(7, 4, 0xff000000);
	framed.SetPixel(20, 15, 0xff000000);
	int l, t, r, b;
	CHECK(AutoCropBounds(framed, 0, &l, &t, &r, &b));
	CHECK(l == 7 && t == 4 && r == 20 && b == 15);
	CHECK(!AutoCropBounds(PixelImage(5, 5), 0, &l, &t, &r, &b));

	PixelImage resized = ResizeImage(image, 80, 60);
	CHECK(resized.Width() == 80 && resized.Height() == 60);
	CHECK(ResizeImage(PixelImage(10, 10, 0xff445566), 3, 3).Pixel(1, 1)
		== 0xff445566);

	PixelImage torn = TornEdge(PixelImage(50, 50), 6, 8, 4);
	bool anyTransparent = false;
	for (int x = 0; x < 50; x++)
		if (ChannelA(torn.Pixel(x, 49)) == 0)
			anyTransparent = true;
	CHECK(anyTransparent && ChannelA(torn.Pixel(25, 0)) == 255);

	int margin;
	PixelImage shadowed = AddDropShadow(PixelImage(10, 10, 0xffff0000), 4, 2, &margin);
	CHECK(shadowed.Width() == 20 && margin == 4);
	CHECK(shadowed.Pixel(4, 4) == 0xffff0000);
	CHECK(ChannelA(shadowed.Pixel(16, 16)) > 0);
	CHECK(ChannelA(shadowed.Pixel(0, 0)) == 0);

	// document-level: elements follow the image
	EditorDocument doc;
	doc.SetImage(PixelImage(100, 50));
	int32_t id = doc.AddElement(MakeElement(kRectangle, 10, 5, 20, 15));
	doc.Rotate(true);
	CHECK(doc.Width() == 50 && doc.Height() == 100);
	const Element* e = doc.FindElement(id);
	CHECK(e->start == Point(35, 10) && e->end == Point(45, 20));
	doc.Undo();
	doc.RemoveStrip(false, 0, 5);
	CHECK(doc.FindElement(id)->start == Point(5, 5));
	doc.Undo();
	doc.Resize(200, 100);
	CHECK(doc.FindElement(id)->end == Point(40, 30));
}


TEST(EditorWrapAndBubble)
{
	auto measure = [](const std::string& s) { return (float)s.size() * 10; };
	std::vector<std::string> lines = WrapText("one two three", 75, measure);
	CHECK(lines.size() == 2 && lines[0] == "one two" && lines[1] == "three");
	lines = WrapText("abcdefghij", 35, measure);
	CHECK(lines.size() == 4 && lines[0] == "abc" && lines[3] == "j");
	lines = WrapText("a\n\nb", 100, measure);
	CHECK(lines.size() == 3 && lines[1].empty());

	std::vector<Point> outline = BubbleOutline(Rect(0, 0, 100, 50),
		Point(50, 100), 8);
	bool hasTail = false;
	for (const Point& p : outline)
		if (p == Point(50, 100))
			hasTail = true;
	CHECK(hasTail);
	outline = BubbleOutline(Rect(0, 0, 100, 50), Point(50, 25), 8);
	for (const Point& p : outline)
		CHECK(p.y >= -0.01f && p.y <= 50.01f);
}
