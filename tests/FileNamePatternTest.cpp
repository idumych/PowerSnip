/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "FileNamePattern.h"
#include "Test.h"

#include <set>

using namespace psnip;


static PatternContext
Context()
{
	PatternContext c;
	c.time.tm_year = 2026 - 1900;
	c.time.tm_mon = 11;
	c.time.tm_mday = 9;
	c.time.tm_hour = 7;
	c.time.tm_min = 5;
	c.time.tm_sec = 3;
	c.title = "Terminal";
	c.source = "window";
	c.user = "user";
	c.hostname = "shredder";
	c.counter = 42;
	return c;
}


TEST(default_pattern)
{
	CHECK_EQ(ExpandPattern(kDefaultFileNamePattern, Context()),
		std::string("2026-12-09 07_05_03"));
}


TEST(all_variables)
{
	CHECK_EQ(ExpandPattern("${YY}${title}-${source}-${user}@${hostname}-${NUM}",
		Context()), std::string("26Terminal-window-user@shredder-000042"));
}


TEST(unknown_and_literal)
{
	CHECK_EQ(ExpandPattern("${nope} $${YYYY} ${YYYY", Context()),
		std::string("${nope} ${YYYY} ${YYYY"));
	CHECK_EQ(ExpandPattern("", Context()), std::string(""));
}


TEST(sanitize)
{
	CHECK_EQ(SanitizeFileName("a/b\tc"), std::string("a_b_c"));
	CHECK_EQ(SanitizeFileName("  ..x.. "), std::string("x"));
	CHECK_EQ(SanitizeFileName(" . "), std::string("capture"));
	CHECK_EQ(SanitizeFileName("Grüße"), std::string("Grüße"));
	CHECK_EQ(MakeFileName("${title}", PatternContext()), std::string("capture"));
	std::string longName(300, 'x');
	CHECK_EQ(SanitizeFileName(longName).size(), (size_t)240);
	std::string longUtf8;
	for (int i = 0; i < 130; i++)
		longUtf8 += "ü";
	std::string cut = SanitizeFileName(longUtf8);
	CHECK(cut.size() <= 240 && cut.size() % 2 == 0);
}


TEST(unique_file_name)
{
	std::set<std::string> taken = {"a.png", "a (2).png"};
	auto exists = [&](const std::string& n) { return taken.count(n) > 0; };
	CHECK_EQ(UniqueFileName("a", "png", exists), std::string("a (3).png"));
	CHECK_EQ(UniqueFileName("b", "png", exists), std::string("b.png"));
	CHECK_EQ(UniqueFileName("c", "", exists), std::string("c"));
}
