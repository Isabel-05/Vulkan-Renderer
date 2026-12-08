#pragma once
#include "Scene.h"
#include "ViewportState.h"
#include "CommandHistory.h"
#include <imgui.h>

namespace UIPanels
{
	//setup
	void setStyle();
	void setupDockspace(ImGuiID dockspace_id);

	//UI Window Creation
	void newFrame(ViewportState& viewport, Scene& scene, CommandHistory& commands);
	void drawMenubar(Scene& scene, CommandHistory& commands);
	void createViewport(ViewportState& viewport, Scene& scene);
	void createPropertiesPanel(Scene& scene);
	void createObjectList(Scene& scene, CommandHistory& commands);

	//input
	void handleKey(int key, int scancode, int action, int mods);
	void handleMousePos(float x, float y);
	void handleMouseButton(int button, bool pressed);
	bool getWantKeyCapture();
	void charPressed(uint32_t key);
}