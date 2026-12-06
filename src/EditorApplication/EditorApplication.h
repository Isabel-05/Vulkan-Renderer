#pragma once
#include "Camera.h"
#include "Scene.h" 
#include "CommandHistory.h"
#include "MoveCommand.h"
#include "PickState.h"
#include "ViewportState.h"


class EditorApp
{
public:
	void init();

	void update();

	void onKey(int key, int scancode, int action, int mods);
	void onMouseMove(double xpos, double ypos, float xoffset, float yoffset);
	void onMousePressed(int button, int action, int mods);
	void onMouseWheel(double xoffset, double yoffset);

	PickState pick;
	ViewportState* viewport = nullptr;
	Scene scene;
	Camera camera;

private:
	//Tools // Editing Operations
	CommandHistory commandHistory;
	GrabState grabState;
};