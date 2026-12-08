#pragma once 


class ICommand
{
public:
	virtual ~ICommand() = default;
	virtual void execute() = 0;
	virtual void unexecute() = 0;
};