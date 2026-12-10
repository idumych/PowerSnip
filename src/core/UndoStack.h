/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_UNDO_STACK_H
#define POWERSNIP_UNDO_STACK_H

// Undo/redo for the editor, as a stack of commands. Portable: no BeAPI
// headers. A command does its change in Do() and reverts it in Undo();
// Push() runs Do() and takes ownership.

#include <cstddef>
#include <memory>
#include <string>
#include <vector>


namespace psnip {


class UndoCommand {
public:
	virtual ~UndoCommand() = default;

	virtual void Do() = 0;
	virtual void Undo() = 0;
	// For the menu: "Undo <Name()>", e.g. "Undo move".
	virtual std::string Name() const = 0;
	// Folds a following command into this one (e.g. several nudges of the
	// same object into one undo step): change this command to include
	// next's effect and return true, or return false to keep them apart.
	// next has already been done when this is called.
	virtual bool MergeWith(const UndoCommand& next) { (void)next; return false; }
};


class UndoStack {
public:
	explicit UndoStack(size_t limit = 100);

	// Runs command->Do(), then stores it (or merges it into the last one).
	// Drops everything that could be redone.
	void Push(std::unique_ptr<UndoCommand> command);

	bool CanUndo() const { return fIndex > 0; }
	bool CanRedo() const { return fIndex < fCommands.size(); }
	bool Undo();
	bool Redo();
	std::string UndoName() const;	// "" when nothing to undo
	std::string RedoName() const;

	void Clear();
	size_t Count() const { return fCommands.size(); }
	// Oldest commands are dropped beyond this; 0 = no limit.
	void SetLimit(size_t limit);

	// "Saved" state for the title bar's modified mark.
	void MarkClean() { fCleanIndex = (long)fIndex; }
	bool IsClean() const { return fCleanIndex == (long)fIndex; }

private:
	void _Trim();

	std::vector<std::unique_ptr<UndoCommand>> fCommands;
	size_t fIndex = 0;		// commands [0, fIndex) are done
	size_t fLimit;
	long fCleanIndex = 0;	// -1 when the clean state can't be reached
};


}	// namespace psnip

#endif	// POWERSNIP_UNDO_STACK_H
