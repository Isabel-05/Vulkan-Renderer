#include "UIPanels.h"
#include <imgui.h>

namespace UIPanels
{
	void handleKey(int key, int scancode, int action, int mods)
	{
		//TODO
	}

	void handleMousePos(float x, float y)
	{
		ImGuiIO& io = ImGui::GetIO();
		// Modern event API for mouse position
		io.AddMousePosEvent(x, y);
	}

	void handleMouseButton(int button, bool pressed)
	{
		ImGuiIO& io = ImGui::GetIO();
		// Modern event API for mouse buttons (0: Left, 1: Right, 2: Middle)
		io.AddMouseButtonEvent(button, pressed);
	}

	bool getWantKeyCapture()
	{
		return ImGui::GetIO().WantCaptureKeyboard;
	}

	void charPressed(uint32_t key)
	{
		ImGuiIO& io = ImGui::GetIO();
		io.AddInputCharacter(key);
	}
}