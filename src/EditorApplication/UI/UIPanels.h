#pragma once
#include "Scene.h"

namespace UIPanels
{
	//panel commands


	//input
	void handleKey(int key, int scancode, int action, int mods);
	void handleMousePos(float x, float y);
	void handleMouseButton(int button, bool pressed);
	bool getWantKeyCapture();
	void charPressed(uint32_t key);
}