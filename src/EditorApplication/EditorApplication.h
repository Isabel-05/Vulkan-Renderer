#pragma once
#include "Camera.h"
#include "Scene.h" 
#include "CommandHistory.h"
#include "MoveCommand.h"
#include "PickState.h"
#include "ViewportState.h"
#include "GrabOperator.h"


class EditorApp
{
public:
	void init();

	void update(float deltaTime);

	void onKey(int key, int scancode, int action, int mods);
	void onMouseMove(double xpos, double ypos, float xoffset, float yoffset);
	void onMousePressed(int button, int action, int mods);
	void onMouseWheel(double xoffset, double yoffset);

	PickState pick{ 100, 100 };
	ViewportState viewport{};

	Scene scene{};
	Camera camera{};

private:
	//Tools // Editing Operations
	CommandHistory commandHistory{};
	std::unique_ptr<IOperator> activeOp = nullptr;
};