#include "UIPanels.h"
#include <tinyfiledialogs.h>
#include <GLFW/glfw3.h>
#include <stdexcept>
#include "imgui_internal.h"
#include <iostream>
#include "CreateDeleteCommands.h"

namespace
{
	const std::string baseObjectModelPath = std::string(ASSET_DIR) + "models/BlenderCube.obj";

	static bool ToggleSwitch(const char* id, bool* v)
	{
		ImVec2 p = ImGui::GetCursorScreenPos();
		ImDrawList* drawList = ImGui::GetWindowDrawList();

		float height = ImGui::GetFrameHeight();
		float width = height * 1.8f;
		float radius = height * 0.5f;

		ImGui::InvisibleButton(id, ImVec2(width, height));

		bool changed = false;
		if (ImGui::IsItemClicked())
		{
			*v = !*v;
			changed = true;
		}

		float t = *v ? 1.0f : 0.0f;

		ImU32 bgCol = ImGui::GetColorU32(*v ? ImVec4(0.42f, 0.42f, 0.9f, 1.0f) : ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
		drawList->AddRectFilled(p, ImVec2(p.x + width, p.y + height), bgCol, radius);

		float knobX = p.x + radius + t * (width - height);
		drawList->AddCircleFilled(ImVec2(knobX, p.y + radius), radius - 2.0f, IM_COL32(230, 230, 230, 255));

		return changed;
	}
}

namespace UIPanels
{
	void setStyle()
	{
		ImVec4 black = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
		ImVec4 lightPurple = ImVec4(0.42f, 0.42f, 0.9f, 1.0f);
		ImVec4 darkPurple = ImVec4(0.3f, 0.2f, 0.57f, 1.0f);


		ImGui::StyleColorsClassic();
		ImGuiStyle& style = ImGui::GetStyle();

		style.FontSizeBase = 16.0f;
		style.Colors[ImGuiCol_WindowBg] = black;
		style.Colors[ImGuiCol_TitleBg] = black;
		style.Colors[ImGuiCol_MenuBarBg] = black;
		style.Colors[ImGuiCol_Header] = lightPurple;
		style.Colors[ImGuiCol_HeaderHovered] = darkPurple;

		style.FrameRounding = 4.0f;
		style.WindowRounding = 0.0f;
		style.ItemSpacing = ImVec2(6, 4);
	}

	void newFrame(ViewportState& viewport, Scene& scene, CommandHistory& commands)
	{
		ImGui::NewFrame();

		drawMenubar(scene, commands);

		ImGuiID dockspace_id = ImGui::GetID("My Dockspace");
		ImGuiViewport* viewportpointer = ImGui::GetMainViewport();
		ImGui::DockSpaceOverViewport(dockspace_id, viewportpointer, ImGuiDockNodeFlags_PassthruCentralNode);

		setupDockspace(dockspace_id);

		//////////////////////
		//VIEWPORT (3D SCENE)

		createViewport(viewport, scene);

		createObjectList(scene, commands);

		createPropertiesPanel(scene);


		ImGui::EndFrame();
		ImGui::Render();

		ImGuiIO& io = ImGui::GetIO();
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
			GLFWwindow* backup_current_context = glfwGetCurrentContext();
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
			glfwMakeContextCurrent(backup_current_context);
		}
	}

	void drawMenubar(Scene& scene, CommandHistory& commands)
	{
		if (ImGui::BeginMainMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				if (ImGui::MenuItem("Import")) {
					const char* filterPatterns[] = { "*.obj" };
					const char* path = tinyfd_openFileDialog(
						"Import OBJ",               // title
						"",                          // default path/file
						1,                           // number of filter patterns
						filterPatterns,
						"Wavefront OBJ (*.obj)",     // filter description
						0                            // allow multiple selects
					);

					if (path) {
						try {
							DMesh dmesh;
							dmesh.init(scene.getNextObjectId(), path);
							CreateObjectCommand cmd = CreateObjectCommand(scene, dmesh);
							cmd.execute();
							commands.addCommand(std::make_unique<CreateObjectCommand>(cmd));
						}
						catch (const std::runtime_error& e)
						{
							tinyfd_messageBox("Import failed", e.what(), "ok", "error", 1);
						}
					}
				}
				if (ImGui::MenuItem("Export as OBJ", "Ctrl+S")) {
					// Handle Quit
				}
				ImGui::EndMenu();
			}
			ImGui::EndMainMenuBar();
		}
	}

	void createViewport(ViewportState& viewport, Scene& scene)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 4.0f));

		ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_MenuBar);

		if (ImGui::BeginMenuBar())
		{

			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.16f, 0.16f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.26f, 0.26f, 0.26f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.32f, 0.32f, 0.32f, 1.0f));

			std::shared_ptr<DMesh> selObj = scene.getSelectedObj();
			EditorType type = (selObj && selObj->type == EditorType::Edit) ? EditorType::Edit : EditorType::Object;
			const char* modeLabel = (type == EditorType::Edit) ? "Edit Mode v" : "Object Mode v";

			bool clicked = ImGui::Button(modeLabel);
			ImVec2 btnMin = ImGui::GetItemRectMin();
			ImVec2 btnMax = ImGui::GetItemRectMax();

			if (clicked)
				ImGui::OpenPopup("ModePopup");

			ImGui::SetNextWindowPos(ImVec2(btnMin.x, btnMax.y));
			ImGui::SetNextWindowSize(ImVec2(btnMax.x - btnMin.x, 0));

			

			if (ImGui::BeginPopup("ModePopup"))
			{
				if (ImGui::Selectable("Object Mode", type == EditorType::Object))
				{
					if (selObj) {
						selObj->type = EditorType::Object;
					}
				}
				if (ImGui::Selectable("Edit Mode", type == EditorType::Edit))
				{
					if (selObj){
						selObj->type = EditorType::Edit;
					}
				}
				ImGui::EndPopup();
			}

			ImGui::PopStyleColor(3);
			ImGui::PopStyleVar(); // FrameRounding only now

			ImGui::EndMenuBar();
		}


		//set variables and center image within the available region
		ImVec2 contavail = ImGui::GetContentRegionAvail();
		viewport.width = contavail.x;
		viewport.height = contavail.y;

		ImVec2 screenPos = ImGui::GetCursorScreenPos();
		viewport.screenPosX = screenPos.x;
		viewport.screenPosY = screenPos.y;

		if (viewport.textureHandle) {
			ImGui::Image(reinterpret_cast<ImTextureID>(viewport.textureHandle), contavail);
		}
		viewport.isHovered = ImGui::IsItemHovered();

		ImGui::End();

		ImGui::PopStyleVar();
	}

	void createObjectList(Scene& scene, CommandHistory& commands)
	{
		ImGui::Begin("Objects");

		if (ImGui::Button("+"))
		{
			ImGui::OpenPopup("AddObjectPopup");
		}

		if (ImGui::BeginPopup("AddObjectPopup"))
		{
			if (ImGui::Selectable("Cube"))
			{
				uint32_t newId = scene.getNextObjectId();

				DMesh dmesh;
				dmesh.init(newId, baseObjectModelPath);
				CreateObjectCommand cmd = CreateObjectCommand(scene, dmesh);
				cmd.execute();
				commands.addCommand(std::make_unique<CreateObjectCommand>(cmd));
			}
			ImGui::EndPopup();
		}

		ImGui::SameLine();

		if (ImGui::Button("-"))
		{
			DeleteObjectCommand cmd = DeleteObjectCommand(scene, *scene.getSelectedObj());
			cmd.execute();
			commands.addCommand(std::make_unique<DeleteObjectCommand>(cmd));
		}

		ImGui::Separator();

		/////////////
		//OBJECT LIST

		for (auto& obj : scene.objList)
		{
			bool isSelected = (obj->id == scene.getSelectedObjId());

			std::string label = "Object " + std::to_string(obj->id);

			ImGui::PushID(obj->id);
			if (ImGui::Selectable(label.c_str(), isSelected))
			{
				scene.setSelectedObjId(obj->id);
			}
			ImGui::PopID();
		}


		ImGui::End();
	}

	void createPropertiesPanel(Scene& scene)
	{
		ImGui::Begin("Properties");

		std::shared_ptr<DMesh> selected = scene.getSelectedObj();

		if (selected)
		{
			//sharpFaces is per-face, but for this simple toggle we treat
			//the whole object as one unit and just look at the first face
			bool smooth = !selected->sharpFaces.empty() && selected->sharpFaces[0] == 0;

			ImGui::Text("Smooth Shading");
			ImGui::SameLine();

			if (ToggleSwitch("##ShadingToggle", &smooth))
			{
				std::fill(selected->sharpFaces.begin(), selected->sharpFaces.end(), smooth ? 0 : 1);
				selected->markShadingDirty();
			}
		}

		ImGui::End();
	}

	void setupDockspace(ImGuiID dockspace_id)
	{
		static bool built = false;
		if (!built)
		{
			built = true;

			ImGui::DockBuilderRemoveNode(dockspace_id);
			ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
			ImGui::DockBuilderSetNodeSize(dockspace_id, ImGui::GetMainViewport()->Size);

			ImGuiID dock_main = dockspace_id;

			ImGuiID dock_right = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.20f, nullptr, &dock_main);

			// Now split the left column top/bottom for the stacked pair
			ImGuiID dock_right_top, dock_right_bottom;
			dock_right_top = ImGui::DockBuilderSplitNode(dock_right, ImGuiDir_Up, 0.5f, nullptr, &dock_right_bottom);

			ImGui::DockBuilderDockWindow("Objects", dock_right_top);
			ImGui::DockBuilderDockWindow("Properties", dock_right_bottom);
			ImGui::DockBuilderDockWindow("Viewport", dock_main);

			ImGui::DockBuilderFinish(dockspace_id);
		}
	}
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