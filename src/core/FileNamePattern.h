/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_FILE_NAME_PATTERN_H
#define POWERSNIP_FILE_NAME_PATTERN_H

// File names from a pattern, in the style of Greenshot's
// "${YYYY}-${MM}-${DD} ${hh}_${mm}_${ss}". Portable: no BeAPI headers.
//
// Variables:
//   ${YYYY} ${YY} ${MM} ${DD}   date (4/2-digit year, month, day)
//   ${hh} ${mm} ${ss}          time, 24 hours
//   ${title}                   window title (empty for region/screen)
//   ${source}                  region, window, screen, clipboard or file
//   ${user} ${hostname}        user and computer name
//   ${NUM}                     a counter, six digits (000001)
//   $${                        a literal "${"
// An unknown variable is kept as typed, so a typo shows in the file name.

#include <ctime>
#include <functional>
#include <string>


namespace psnip {


extern const char* const kDefaultFileNamePattern;


struct PatternContext {
	std::tm time = {};
	std::string title;
	std::string source;
	std::string user;
	std::string hostname;
	int counter = 1;
};


// Expands the pattern; the result is not yet a safe file name.
std::string ExpandPattern(const std::string& pattern,
	const PatternContext& context);

// Makes one path component of a text: '/' and control characters become
// '_', leading/trailing spaces and dots go, and an empty result becomes
// "capture". Keeps UTF-8 as it is.
std::string SanitizeFileName(const std::string& name);

// ExpandPattern + SanitizeFileName.
std::string MakeFileName(const std::string& pattern,
	const PatternContext& context);

// "name.ext", or "name (2).ext", "name (3).ext" … if exists() says the
// earlier ones are taken.
std::string UniqueFileName(const std::string& name, const std::string& ext,
	const std::function<bool(const std::string&)>& exists);


}	// namespace psnip

#endif	// POWERSNIP_FILE_NAME_PATTERN_H
