#include "EditorApplication.h"
#include "UIPanels.h"
#include <imgui.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include "Key.h"

float dt = 0.0f;

void EditorApp::init()
{
	pick.x = 100;
	pick.y = 100;

	camera = Camera();

	UIPanels::setStyle();

	//Start Cube
	DMesh dmesh;
	dmesh.init(1, std::string(ASSET_DIR) + "models/BlenderCube.obj");
	scene.addObj(dmesh);
	scene.setSelectedObjId(0);
}

void EditorApp::update(float deltaTime)
{
	dt = deltaTime;

	camera.update();

	if (activeOp) {
		activeOp->update(scene, camera, glm::vec2(pick.x, pick.y), deltaTime);
	}

	UIPanels::newFrame(viewport, scene, commandHistory);
}

void EditorApp::onKey(int key, int scancode, int action, int mods)
{
	//action = 1 means press 0 means release
	//std::cout << scancode << std::endl;

	if (ScancodeToKey(scancode) == Key::Shift && action == 1) {
		camera.shiftPressed = true;
	}
	else if (ScancodeToKey(scancode) == Key::Shift && action == 0) {
		camera.shiftPressed = false;
	}

	if (ScancodeToKey(scancode) == Key::Grab && action == 1)
	{
		if (scene.getSelectedObj() != 0) {
			activeOp = std::make_unique<GrabOperator>();
			activeOp->begin(scene, camera, glm::vec2(pick.x, pick.y));
		}
	}

	if (ScancodeToKey(scancode) == Key::Tab && action == 1) {
		std::shared_ptr<DMesh> obj = scene.getSelectedObj();
		if (obj && obj->type == EditorType::Object) {
			obj->type = EditorType::Edit;
		}
		else if (obj && obj->type == EditorType::Edit) {
			obj->type = EditorType::Object;
		}
	}

	if (ScancodeToKey(scancode) == Key::Undo && action == 1) {
		commandHistory.undo();
	}
	if (ScancodeToKey(scancode) == Key::Redo && action == 1) {
		commandHistory.redo();
	}

	UIPanels::handleKey(key, scancode, action, mods);
}

void EditorApp::onMouseMove(double xpos, double ypos, float xoffset, float yoffset)
{
	//todo: input scale
	camera.processMouseMovement(xoffset, yoffset, dt);
	float scaledX = static_cast<float>(xpos);
	float scaledY = static_cast<float>(ypos);
	UIPanels::handleMousePos(scaledX, scaledY);
	if (!pick.wasClicked)
	{
		pick.x = scaledX;
		pick.y = scaledY;
	}
}

void EditorApp::onMousePressed(int button, int action, int mods)
{
	if (activeOp) {
		commandHistory.addCommand(activeOp->confirm(scene));
		activeOp = nullptr;
	}

	//NOT ON VIEWPORT-> PASS INPUT TO GUI
	if (!viewport.isHovered)
	{
		UIPanels::handleMouseButton(button, action);
		// if the mouse leaves the viewport while the mouse is pressed release the camera
		if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_RELEASE) {
			camera.mousePressed = false;
		}
		return;
	}

	//PICKING OBJECT/VERTEX
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		pick.wasClicked = true;

		//convert from glfw global input to viewport/image coordinates
		float localX = ((float)pick.x - viewport.screenPosX);
		float localY = ((float)pick.y - viewport.screenPosY);

		//make sure inputs are in bounds of the viewport
		float maxX = (float)viewport.width - 1.0f;
		float maxY = (float)viewport.height - 1.0f;
		pick.x = static_cast<uint32_t>(glm::clamp(localX, 0.0f, maxX));
		pick.y = static_cast<uint32_t>(glm::clamp(localY, 0.0f, maxY));
	}

	//MIDDLE MOUSE-> CAMERA
	if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_PRESS){ camera.mousePressed = true; }
	else if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_RELEASE){ camera.mousePressed = false; }

	//if mouse leaves window while ui is being pressed set to released
	UIPanels::handleMouseButton(button, action);
}

void EditorApp::onMouseWheel(double xoffset, double yoffset)
{
	if (ImGui::GetIO().WantCaptureMouse && !viewport.isHovered)
	{
		// Pass mouse wheel input to ImGui for UI interaction
		ImGuiIO& io = ImGui::GetIO();
		io.AddMouseWheelEvent(static_cast<float>(xoffset), static_cast<float>(yoffset));
		return;
	}

	camera.processMouseScroll(static_cast<float>(yoffset));
}


