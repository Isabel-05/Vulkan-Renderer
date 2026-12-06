#pragma once
#include "ImGuiRenderer.h"
#include "DMesh.h"
#include "Camera.h"
#include "ViewportState.h"

#include "SurfacePass.h"
#include "GridPass.h"
#include "OutlinePass.h"
#include "IdRenderpass.h"

class PickState;

class VulkanRenderer
{
public:
	VulkanRenderer() = default;
	~VulkanRenderer() = default;

	int init(GLFWwindow* newWindow);
	void cleanup();

	void drawFrame(Scene& scene, Camera& camera, PickState& pick);

	void onResize();
	ViewportState* getViewport() { return &guiRenderer->viewport; }

private:

	void update(Scene& scene, Camera& camera);
	void recordAllCommands(Scene& scene, Camera& camera, uint32_t imageIndex, PickState& pick);

	std::unique_ptr<ImGuiRenderer> guiRenderer;
	VkExtent2D viewportExtent = { 100, 100 };

	std::vector<RenderObject> renderObjects;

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

	void createRenderpassResources();
	void cleanupRenderpassResources();

	//selection
	uint32_t pickId(uint32_t currentFrame, uint32_t pixelX, uint32_t pixelY);

	void updateObjects(Scene& scene);
	void resizeViewportResources();
	void updateUniformBuffer(uint32_t currentImage, glm::mat4 viewMatrix, glm::mat4 projectionMatrix);

	//helper functions
	bool checkViewportResize();
	void toColorAt(VkCommandBuffer& cmdBuffer, VkImage& image);
	void toShaderRead(VkCommandBuffer& cmdBuffer, VkImage& image);

	//tracking variables
	uint32_t currentFrame = 0;
	bool framebufferResized = false;
	glm::mat4 invViewProj;
	float inputScale = 1.0f;
};

