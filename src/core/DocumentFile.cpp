/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */


#include "DocumentFile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>


namespace psnip {


const char* kDocumentMagic = "PowerSnip document 1\n";

static const char* kTypeNames[kElementTypeCount] = {
	"rectangle", "ellipse", "line", "arrow", "freehand", "text", "bubble",
	"counter", "highlight", "obfuscate"
};


// #pragma mark - pixels


/*	Run-length encoding: a varint header h, then either one pixel repeated
	(h >> 1) times (h & 1) or (h >> 1) literal pixels. Pixels are 4 bytes,
	little-endian 0xAARRGGBB. Screenshots shrink to a fraction this way.
*/
static void
PutVarint(std::string& out, uint32_t value)
{
	while (value >= 0x80) {
		out += (char)(value | 0x80);
		value >>= 7;
	}
	out += (char)value;
}


static bool
GetVarint(const std::string& in, size_t& pos, size_t end, uint32_t& value)
{
	value = 0;
	for (int shift = 0; shift < 35; shift += 7) {
		if (pos >= end)
			return false;
		uint8_t byte = (uint8_t)in[pos++];
		value |= (uint32_t)(byte & 0x7f) << shift;
		if ((byte & 0x80) == 0)
			return true;
	}
	return false;
}


static void
PutPixel(std::string& out, uint32_t pixel)
{
	for (int i = 0; i < 4; i++)
		out += (char)((pixel >> (8 * i)) & 0xff);
}


static uint32_t
GetPixel(const std::string& in, size_t pos)
{
	uint32_t pixel = 0;
	for (int i = 0; i < 4; i++)
		pixel |= (uint32_t)(uint8_t)in[pos + i] << (8 * i);
	return pixel;
}


static std::string
EncodePixels(const PixelImage& image)
{
	std::string out;
	const uint32_t* pixels = image.Bits();
	size_t count = (size_t)image.Width() * image.Height();
	size_t i = 0;
	size_t literalStart = 0;
	auto flushLiterals = [&](size_t until) {
		while (literalStart < until) {
			size_t n = std::min(until - literalStart, (size_t)0xffff);
			PutVarint(out, (uint32_t)(n << 1));
			for (size_t k = 0; k < n; k++)
				PutPixel(out, pixels[literalStart + k]);
			literalStart += n;
		}
	};
	while (i < count) {
		size_t run = 1;
		while (i + run < count && pixels[i + run] == pixels[i]
			&& run < 0x3fffffff)
			run++;
		if (run >= 3) {
			flushLiterals(i);
			PutVarint(out, (uint32_t)((run << 1) | 1));
			PutPixel(out, pixels[i]);
			i += run;
			literalStart = i;
		} else
			i += run;
	}
	flushLiterals(count);
	return out;
}


static bool
DecodePixels(const std::string& in, size_t pos, size_t end, PixelImage& image)
{
	uint32_t* pixels = image.Bits();
	size_t count = (size_t)image.Width() * image.Height();
	size_t i = 0;
	while (i < count) {
		uint32_t header;
		if (!GetVarint(in, pos, end, header))
			return false;
		size_t n = header >> 1;
		if (n == 0 || i + n > count)
			return false;
		if (header & 1) {
			if (pos + 4 > end)
				return false;
			uint32_t pixel = GetPixel(in, pos);
			pos += 4;
			for (size_t k = 0; k < n; k++)
				pixels[i++] = pixel;
		} else {
			if (pos + 4 * n > end)
				return false;
			for (size_t k = 0; k < n; k++, pos += 4)
				pixels[i++] = GetPixel(in, pos);
		}
	}
	return pos == end;
}


// #pragma mark - text values


static std::string
Escape(const std::string& text)
{
	std::string out;
	for (unsigned char c : text) {
		if (c <= ' ' || c == '%' || c == '=' || c == 127) {
			char buffer[4];
			snprintf(buffer, sizeof(buffer), "%%%02X", c);
			out += buffer;
		} else
			out += (char)c;
	}
	return out;
}


static std::string
Unescape(const std::string& text)
{
	std::string out;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '%' && i + 2 < text.size()) {
			out += (char)strtol(text.substr(i + 1, 2).c_str(), NULL, 16);
			i += 2;
		} else
			out += text[i];
	}
	return out;
}


static std::string
Number(double value)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%.9g", value);
	return buffer;
}


static std::string
Hex(uint32_t value)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%08x", value);
	return buffer;
}


// #pragma mark - elements


static std::string
ElementLine(const Element& e)
{
	std::string line = "type=" + std::string(kTypeNames[e.type]);
	auto add = [&](const char* key, const std::string& value) {
		line += ' ';
		line += key;
		line += '=';
		line += value;
	};
	add("id", Number(e.id));
	add("x1", Number(e.start.x));
	add("y1", Number(e.start.y));
	add("x2", Number(e.end.x));
	add("y2", Number(e.end.y));
	add("tx", Number(e.tail.x));
	add("ty", Number(e.tail.y));
	if (e.type == kFreehand) {
		std::string points;
		for (const Point& p : e.points) {
			if (!points.empty())
				points += ';';
			points += Number(p.x) + "," + Number(p.y);
		}
		add("points", points);
	}
	add("width", Number(e.lineWidth));
	add("line", Hex(e.lineColor));
	add("fill", Hex(e.fillColor));
	add("shadow", e.shadow ? "1" : "0");
	if (e.type == kArrow || e.type == kLine)
		add("heads", Number(e.arrowHeads));
	if (e.HasText() || e.type == kCounter) {
		add("text", Escape(e.text));
		add("font", Escape(e.fontFamily));
		add("size", Number(e.fontSize));
		add("bold", e.bold ? "1" : "0");
		add("italic", e.italic ? "1" : "0");
		add("align", Number(e.alignment));
	}
	if (e.IsFilter()) {
		add("mode", Number(e.mode));
		add("pixel", Number(e.pixelSize));
		add("blur", Number(e.blurRadius));
		add("brightness", Number(e.brightness));
		add("magnify", Number(e.magnification));
	}
	return line;
}


static bool
ParseElement(const std::string& line, Element& e)
{
	std::map<std::string, std::string> values;
	size_t pos = 0;
	while (pos < line.size()) {
		size_t end = line.find(' ', pos);
		if (end == std::string::npos)
			end = line.size();
		std::string pair = line.substr(pos, end - pos);
		size_t equals = pair.find('=');
		if (equals != std::string::npos)
			values[pair.substr(0, equals)] = pair.substr(equals + 1);
		pos = end + 1;
	}
	int type = -1;
	for (int i = 0; i < kElementTypeCount; i++) {
		if (values["type"] == kTypeNames[i])
			type = i;
	}
	if (type < 0)
		return false;
	e = Element();
	e.type = (ElementType)type;
	auto number = [&](const char* key, double fallback) {
		auto found = values.find(key);
		return found == values.end() ? fallback
			: strtod(found->second.c_str(), NULL);
	};
	auto color = [&](const char* key, uint32_t fallback) {
		auto found = values.find(key);
		return found == values.end() ? fallback
			: (uint32_t)strtoul(found->second.c_str(), NULL, 16);
	};
	e.id = (int32_t)number("id", 0);
	e.start = Point(number("x1", 0), number("y1", 0));
	e.end = Point(number("x2", 0), number("y2", 0));
	e.tail = Point(number("tx", 0), number("ty", 0));
	if (values.count("points") && !values["points"].empty()) {
		const std::string& list = values["points"];
		size_t p = 0;
		while (p < list.size()) {
			size_t next = list.find(';', p);
			if (next == std::string::npos)
				next = list.size();
			std::string pair = list.substr(p, next - p);
			size_t comma = pair.find(',');
			if (comma == std::string::npos)
				return false;
			e.points.push_back(Point(strtod(pair.c_str(), NULL),
				strtod(pair.c_str() + comma + 1, NULL)));
			p = next + 1;
		}
	}
	e.lineWidth = number("width", e.lineWidth);
	e.lineColor = color("line", e.lineColor);
	e.fillColor = color("fill", e.fillColor);
	e.shadow = number("shadow", e.shadow) != 0;
	e.arrowHeads = (int)number("heads", e.arrowHeads);
	e.text = Unescape(values["text"]);
	e.fontFamily = Unescape(values["font"]);
	e.fontSize = number("size", e.fontSize);
	e.bold = number("bold", 0) != 0;
	e.italic = number("italic", 0) != 0;
	e.alignment = (int)number("align", e.alignment);
	e.mode = (int)number("mode", e.mode);
	e.pixelSize = (int)number("pixel", e.pixelSize);
	e.blurRadius = (int)number("blur", e.blurRadius);
	e.brightness = (int)number("brightness", e.brightness);
	e.magnification = (int)number("magnify", e.magnification);
	return e.id > 0;
}


// #pragma mark - documents


std::string
SerializeDocument(const EditorDocument& document)
{
	const PixelImage& image = document.GetImage();
	std::string pixels = EncodePixels(image);
	std::string out = kDocumentMagic;
	out += "image " + Number(image.Width()) + " " + Number(image.Height())
		+ " " + Number(pixels.size()) + "\n";
	out += pixels;
	out += "\ncounter-start " + Number(document.CounterStart()) + "\n";
	out += "elements " + Number(document.Elements().size()) + "\n";
	for (const Element& element : document.Elements())
		out += ElementLine(element) + "\n";
	out += "end\n";
	return out;
}


static bool
ReadLine(const std::string& data, size_t& pos, std::string& line)
{
	size_t end = data.find('\n', pos);
	if (end == std::string::npos)
		return false;
	line = data.substr(pos, end - pos);
	pos = end + 1;
	return true;
}


bool
ParseDocument(const std::string& data, EditorDocument& document,
	std::string* error)
{
	auto fail = [&](const char* message) {
		if (error != NULL)
			*error = message;
		return false;
	};
	size_t magicLength = strlen(kDocumentMagic);
	if (data.compare(0, magicLength, kDocumentMagic) != 0)
		return fail("This is not a PowerSnip document.");
	size_t pos = magicLength;
	std::string line;
	int width, height;
	unsigned long byteCount;
	if (!ReadLine(data, pos, line)
		|| sscanf(line.c_str(), "image %d %d %lu", &width, &height,
			&byteCount) != 3
		|| width <= 0 || height <= 0 || width > 65536 || height > 65536
		|| pos + byteCount > data.size())
		return fail("The image in the document is damaged.");
	PixelImage image(width, height);
	if (!DecodePixels(data, pos, pos + byteCount, image))
		return fail("The image in the document is damaged.");
	pos += byteCount;
	if (pos >= data.size() || data[pos] != '\n')
		return fail("The document is damaged.");
	pos++;

	int counterStart = 1;
	if (!ReadLine(data, pos, line)
		|| sscanf(line.c_str(), "counter-start %d", &counterStart) != 1)
		return fail("The document is damaged.");
	unsigned long count;
	if (!ReadLine(data, pos, line)
		|| sscanf(line.c_str(), "elements %lu", &count) != 1)
		return fail("The document is damaged.");
	std::vector<Element> elements;
	int32_t maxId = 0;
	for (unsigned long i = 0; i < count; i++) {
		Element element;
		if (!ReadLine(data, pos, line) || !ParseElement(line, element))
			return fail("An object in the document is damaged.");
		maxId = std::max(maxId, element.id);
		elements.push_back(element);
	}
	if (!ReadLine(data, pos, line) || line != "end")
		return fail("The document is incomplete.");

	DocumentState state;
	state.image = std::make_shared<PixelImage>(image);
	state.elements = elements;
	state.nextId = maxId + 1;
	state.counterStart = counterStart;
	document.SetImage(image);
	document.Restore(state);
	document.RenumberCounters();
	return true;
}


}	// namespace psnip
