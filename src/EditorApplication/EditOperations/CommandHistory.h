#pragma once
#include <vector>
#include <memory>
#include "ICommand.h"

constexpr unsigned int MAX_COMMANDS = 15;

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