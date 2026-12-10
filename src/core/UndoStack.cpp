/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "UndoStack.h"


namespace psnip {


UndoStack::UndoStack(size_t limit)
	:
	fLimit(limit)
{
}


void
UndoStack::Push(std::unique_ptr<UndoCommand> command)
{
	if (!command)
		return;
	command->Do();
	if (fIndex < fCommands.size()) {
		fCommands.resize(fIndex);
		if (fCleanIndex > (long)fIndex)
			fCleanIndex = -1;
	}
	// Merge only into a command that isn't the saved state, so "modified"
	// stays right.
	if (fIndex > 0 && fCleanIndex != (long)fIndex
		&& fCommands[fIndex - 1]->MergeWith(*command))
		return;
	fCommands.push_back(std::move(command));
	fIndex = fCommands.size();
	_Trim();
}


bool
UndoStack::Undo()
{
	if (!CanUndo())
		return false;
	fCommands[--fIndex]->Undo();
	return true;
}


bool
UndoStack::Redo()
{
	if (!CanRedo())
		return false;
	fCommands[fIndex++]->Do();
	return true;
}


std::string
UndoStack::UndoName() const
{
	return CanUndo() ? fCommands[fIndex - 1]->Name() : std::string();
}


std::string
UndoStack::RedoName() const
{
	return CanRedo() ? fCommands[fIndex]->Name() : std::string();
}


void
UndoStack::Clear()
{
	fCommands.clear();
	fIndex = 0;
	fCleanIndex = 0;
}


void
UndoStack::SetLimit(size_t limit)
{
	fLimit = limit;
	_Trim();
}


void
UndoStack::_Trim()
{
	if (fLimit == 0 || fCommands.size() <= fLimit)
		return;
	size_t drop = fCommands.size() - fLimit;
	fCommands.erase(fCommands.begin(), fCommands.begin() + drop);
	fIndex -= drop;
	if (fCleanIndex >= 0)
		fCleanIndex = fCleanIndex >= (long)drop ? fCleanIndex - (long)drop : -1;
}


}	// namespace psnip
