#pragma once 


class ICommand
{
public:
	virtual ~ICommand() = default;
	virtual void excecute() = 0;
	virtual void unexcecute() = 0;
};