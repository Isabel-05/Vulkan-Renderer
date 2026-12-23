#include "CommandHistory.h"

void CommandHistory::addCommand(std::unique_ptr<ICommand> inCommand)
{
	if (undoStack.size() >= MAX_COMMANDS) {
		undoStack.pop_front();
	}
	undoStack.push_back(std::move(inCommand));
	redoStack.clear();
}

void CommandHistory::undo()
{
	if (undoStack.empty()) { return; }

	undoStack.back()->unexecute();
	
	redoStack.push_back(std::move(undoStack.back()));
	undoStack.pop_back();
}

void CommandHistory::redo()
{
	if (redoStack.empty()) { return; }

	redoStack.back()->execute();

	undoStack.push_back(std::move(redoStack.back()));
	redoStack.pop_back();
}
