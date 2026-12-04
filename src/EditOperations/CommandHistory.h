#pragma once
#include <vector>
#include <memory>
#include "ICommand.h"

class CommandHistory
{
public:
	void addCommand(std::unique_ptr<ICommand> inCommand);
	void undo();
	void redo();

private:
	std::vector<std::unique_ptr<ICommand>> undoStack;
	std::vector<std::unique_ptr<ICommand>> redoStack;
};