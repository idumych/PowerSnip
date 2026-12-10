/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "FileNamePattern.h"

#include <cstdio>


namespace psnip {


const char* const kDefaultFileNamePattern
	= "${YYYY}-${MM}-${DD} ${hh}_${mm}_${ss}";


static std::string
Digits(int value, int width)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%0*d", width, value);
	return buffer;
}


static bool
Lookup(const std::string& name, const PatternContext& c, std::string& out)
{
	const std::tm& t = c.time;
	if (name == "YYYY")
		out = Digits(t.tm_year + 1900, 4);
	else if (name == "YY")
		out = Digits((t.tm_year + 1900) % 100, 2);
	else if (name == "MM")
		out = Digits(t.tm_mon + 1, 2);
	else if (name == "DD")
		out = Digits(t.tm_mday, 2);
	else if (name == "hh")
		out = Digits(t.tm_hour, 2);
	else if (name == "mm")
		out = Digits(t.tm_min, 2);
	else if (name == "ss")
		out = Digits(t.tm_sec, 2);
	else if (name == "title")
		out = c.title;
	else if (name == "source")
		out = c.source;
	else if (name == "user")
		out = c.user;
	else if (name == "hostname")
		out = c.hostname;
	else if (name == "NUM")
		out = Digits(c.counter, 6);
	else
		return false;
	return true;
}


std::string
ExpandPattern(const std::string& pattern, const PatternContext& context)
{
	std::string result;
	size_t i = 0;
	while (i < pattern.size()) {
		if (pattern.compare(i, 3, "$${") == 0) {
			result += "${";
			i += 3;
			continue;
		}
		if (pattern.compare(i, 2, "${") == 0) {
			size_t end = pattern.find('}', i + 2);
			if (end != std::string::npos) {
				std::string value;
				if (Lookup(pattern.substr(i + 2, end - i - 2), context, value)) {
					result += value;
					i = end + 1;
					continue;
				}
			}
		}
		result += pattern[i++];
	}
	return result;
}


std::string
SanitizeFileName(const std::string& name)
{
	std::string out;
	for (unsigned char ch : name)
		out += (ch == '/' || ch < 0x20 || ch == 0x7f) ? '_' : (char)ch;
	size_t first = out.find_first_not_of(" .");
	if (first == std::string::npos)
		return "capture";
	size_t last = out.find_last_not_of(" .");
	out = out.substr(first, last - first + 1);
	// BFS allows 255 bytes per name; leave room for " (99).jpeg".
	if (out.size() > 240) {
		out.resize(240);
		// don't cut a UTF-8 sequence in half
		while (!out.empty() && ((unsigned char)out.back() & 0xc0) == 0x80)
			out.pop_back();
		if (!out.empty() && ((unsigned char)out.back() & 0x80) != 0)
			out.pop_back();
	}
	return out;
}


std::string
MakeFileName(const std::string& pattern, const PatternContext& context)
{
	return SanitizeFileName(ExpandPattern(pattern, context));
}


std::string
UniqueFileName(const std::string& name, const std::string& ext,
	const std::function<bool(const std::string&)>& exists)
{
	std::string suffix = ext.empty() ? "" : "." + ext;
	std::string candidate = name + suffix;
	for (int n = 2; exists(candidate) && n < 10000; n++)
		candidate = name + " (" + std::to_string(n) + ")" + suffix;
	return candidate;
}


}	// namespace psnip
