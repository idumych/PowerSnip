/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "UndoStack.h"
#include "Test.h"

using namespace psnip;


namespace {

// Adds a number to a counter; nudges of the same kind merge.
class AddCommand : public UndoCommand {
public:
	AddCommand(int& target, int amount, bool mergeable = false)
		: fTarget(target), fAmount(amount), fMergeable(mergeable) {}
	void Do() override { fTarget += fAmount; }
	void Undo() override { fTarget -= fAmount; }
	std::string Name() const override { return "add"; }
	bool MergeWith(const UndoCommand& next) override
	{
		const AddCommand* other = dynamic_cast<const AddCommand*>(&next);
		if (!fMergeable || other == nullptr || !other->fMergeable)
			return false;
		fAmount += other->fAmount;
		return true;
	}

private:
	int& fTarget;
	int fAmount;
	bool fMergeable;
};

}


TEST(undo_redo)
{
	int value = 0;
	UndoStack stack;
	CHECK(!stack.CanUndo());
	CHECK_EQ(stack.UndoName(), std::string(""));
	stack.Push(std::make_unique<AddCommand>(value, 1));
	stack.Push(std::make_unique<AddCommand>(value, 10));
	CHECK_EQ(value, 11);
	CHECK(stack.Undo());
	CHECK_EQ(value, 1);
	CHECK(stack.CanRedo());
	CHECK_EQ(stack.RedoName(), std::string("add"));
	CHECK(stack.Redo());
	CHECK_EQ(value, 11);
	CHECK(!stack.Redo());
	// a new command drops the redo branch
	stack.Undo();
	stack.Push(std::make_unique<AddCommand>(value, 100));
	CHECK_EQ(value, 101);
	CHECK(!stack.CanRedo());
	CHECK_EQ(stack.Count(), (size_t)2);
}


TEST(undo_limit)
{
	int value = 0;
	UndoStack stack(3);
	for (int i = 0; i < 5; i++)
		stack.Push(std::make_unique<AddCommand>(value, 1));
	CHECK_EQ(stack.Count(), (size_t)3);
	while (stack.Undo()) {}
	CHECK_EQ(value, 2);
}


TEST(undo_merge)
{
	int value = 0;
	UndoStack stack;
	stack.Push(std::make_unique<AddCommand>(value, 1, true));
	stack.Push(std::make_unique<AddCommand>(value, 1, true));
	stack.Push(std::make_unique<AddCommand>(value, 1, true));
	CHECK_EQ(value, 3);
	CHECK_EQ(stack.Count(), (size_t)1);
	stack.Undo();
	CHECK_EQ(value, 0);
}


TEST(undo_clean_state)
{
	int value = 0;
	UndoStack stack;
	CHECK(stack.IsClean());
	stack.Push(std::make_unique<AddCommand>(value, 1, true));
	CHECK(!stack.IsClean());
	stack.MarkClean();
	CHECK(stack.IsClean());
	// doesn't merge into the saved state
	stack.Push(std::make_unique<AddCommand>(value, 1, true));
	CHECK_EQ(stack.Count(), (size_t)2);
	CHECK(!stack.IsClean());
	stack.Undo();
	CHECK(stack.IsClean());
	// the saved state can't come back once its branch is gone
	stack.Undo();
	stack.Push(std::make_unique<AddCommand>(value, 5));
	CHECK(!stack.IsClean());
	stack.Undo();
	CHECK(!stack.IsClean());
}
