/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_DOCUMENT_FILE_H
#define POWERSNIP_DOCUMENT_FILE_H


#include <string>

#include "EditorDocument.h"


namespace psnip {


/*!	The editable PowerSnip document (.powersnip):

		PowerSnip document 1\n
		image <width> <height> <byte count>\n
		<the pixels, run-length encoded (see Serializer.cpp)>\n
		counter-start <n>\n
		elements <count>\n
		<one line per element: type=… key=value …>\n
		end\n

	Text values are percent-encoded, so every element stays on one line.
	Unknown keys are ignored, so later versions can add properties.
*/
std::string	SerializeDocument(const EditorDocument& document);
bool		ParseDocument(const std::string& data, EditorDocument& document,
				std::string* error = NULL);

//!	One element as a line of the format (no newline), and back. Used for
//	objects on the clipboard and the editor's tool settings too.
std::string	SerializeElement(const Element& element);
bool		ParseElement(const std::string& line, Element& element);

extern const char* kDocumentMagic;


}	// namespace psnip


#endif	// POWERSNIP_DOCUMENT_FILE_H
