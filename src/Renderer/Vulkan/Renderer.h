#pragma once
#include "Camera.h"
#include "Scene.h" 
#include "ImGuiRenderer.h"
#include "DMesh.h"

#include "SurfacePass.h"
#include "GridPass.h"
#include "OutlinePass.h"
#include "IdRenderpass.h"

#include "CommandHistory.h"
#include "MoveCommand.h"


struct PickState { bool wasClicked; uint32_t x; uint32_t y; };

class VulkanRenderer
{
public:

	VulkanRenderer() = default;
	~VulkanRenderer() = default;

	int init(GLFWwindow* newWindow);
	void cleanup();

	void drawFrame();

	//Callbacks
	void onResize();
	void onKey(int key, int scancode, int action, int mods);
	void onMouseMove(double xpos, double ypos, float xoffset, float yoffset);
	void onMousePressed(int button, int action, int mods);
	void onMouseWheel(double xoffset, double yoffset);

private:
	std::unique_ptr<ImGuiRenderer> guiRenderer;
	VkExtent2D viewportExtent = { 100, 100 };

	//Vulkan Plumbing
	VulkanContext context;
	Swapchain swapChain;
	CommandPool commandPool;
	FrameData frameData;

	//RenderPasses
	ShaderResources shaderResources;
	SurfacePass surfacePass;
	GridPass gridPass;
	IdRenderpass idPass;
	OutlinePass outlinePass;

	std::vector<RenderObject> renderObjects;

	//Scene Data
	Scene scene;
	Camera camera;

	//Tools // Editing Operations
	CommandHistory commandHistory;
	GrabState grabState;
	
	void createRenderpassResources();
	void cleanupRenderpassResources();

	void update();
	void recordAllCommands(VkCommandBuffer& cmdBuffer, uint32_t imageIndex);

	void updateObjects();
	void resizeViewportResources();
	void updateUniformBuffer(uint32_t currentImage, glm::mat4 viewMatrix, glm::mat4 projectionMatrix);

	//selection
	void updateSelection(uint32_t id);
	uint32_t pickId(uint32_t currentFrame, uint32_t pixelX, uint32_t pixelY);

	//helper functions
	bool checkViewportResize();
	void toColorAt(VkCommandBuffer& cmdBuffer, VkImage& image);
	void toShaderRead(VkCommandBuffer& cmdBuffer, VkImage& image);


	//tracking variables
	PickState pick;
	uint32_t currentFrame = 0;
	bool framebufferResized = false;
	glm::mat4 invViewProj;

	float inputScale = 1.0f;
};

