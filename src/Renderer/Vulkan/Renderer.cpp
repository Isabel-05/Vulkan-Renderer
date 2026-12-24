#include "Renderer.h"
#include "ImGuiRenderer.h"
#include "PickState.h"

#include <chrono>
#include <iostream>
#include <algorithm>


int VulkanRenderer::init(GLFWwindow* newWindow)
{
	try {
		context.init(newWindow);

		int winW, fbW;
		glfwGetWindowSize(newWindow, &winW, nullptr);
		glfwGetFramebufferSize(newWindow, &fbW, nullptr);
		inputScale = abs((float)fbW / winW);

		//Base Vulkan setup
		commandPool.create(context);
		swapChain.createSwapchain(context);
		swapChain.createImageViews(context);
		swapChain.createColorResources(context, commandPool, viewportExtent);
		swapChain.createDepthResources(context, commandPool, viewportExtent);
		swapChain.createOutputResources(context, commandPool, frameData.maxFramesInFlight, viewportExtent);

		//Shader Resources
		shaderResources.createDescriptorPool(context);
		shaderResources.createDescriptorSetLayouts(context);
		
		//Rendering loop resources
		frameData.createUniformBuffers(context);
		frameData.createDescriptorSets(context, shaderResources.descriptorPool, shaderResources.cameraDSLayout);
		frameData.createCommandBuffers(context, commandPool);
		frameData.createSyncObjects(context, swapChain.imageCount);

		//ImGui setup
		guiRenderer = std::make_unique<ImGuiRenderer>(ImGuiRenderer(context, frameData.maxFramesInFlight));
		guiRenderer->init((float)swapChain.extent.width, (float)swapChain.extent.height);
		guiRenderer->loadOutputImages(swapChain.outputSampler, swapChain.outputImageViews);

		createRenderpassResources();
	}
	catch (const std::runtime_error& e)
	{
		printf("ERROR: %s\n", e.what());
		return EXIT_FAILURE;
	}

	return 0;
}

void VulkanRenderer::cleanup()
{
	vkDeviceWaitIdle(context.logicalDevice);

	for (auto& obj : renderObjects)
	{
		obj.cleanup(context);
	}

	guiRenderer->cleanup();
	swapChain.cleanup(context);
	shaderResources.cleanup(context);
	cleanupRenderpassResources();
	frameData.cleanup(context, swapChain.imageCount);
	commandPool.cleanup(context);
	context.cleanup();
}

void VulkanRenderer::createRenderpassResources()
{
	surfacePass.createResources(context, shaderResources.cameraDSLayout, swapChain.imageFormat);
	gridPass.createResources(context, swapChain.imageFormat, shaderResources.cameraDSLayout);
	idPass.createResources(context, shaderResources.cameraDSLayout, shaderResources.outlineDSLayout,
		shaderResources.descriptorPool, swapChain.extent, frameData.maxFramesInFlight);
	outlinePass.createResources(context, swapChain.imageFormat, shaderResources.outlineDSLayout);
}

void VulkanRenderer::cleanupRenderpassResources()
{
	surfacePass.cleanup(context);
	gridPass.cleanup(context);
	idPass.cleanup(context);
	outlinePass.cleanup(context);
}

void VulkanRenderer::update(Scene& scene, Camera& camera, ViewportState& viewport)
{
	if (scene.isDirty) {
		updateObjects(scene);
		scene.isDirty = false;
	}

	// VIEWPORT RESIZE HANDLING	
	if (checkViewportResize(viewport)) {
		resizeViewportResources();
	}	

	// UPDATE VIEW PROJECTION UBO	
	glm::mat4 viewMatrix = camera.getViewMatrix();
	glm::mat4 projectionMatrix = camera.getProjectionMatrix((float)viewportExtent.width / (float)viewportExtent.height, 0.1f, 50.0f);
	updateUniformBuffer(currentFrame, viewMatrix, projectionMatrix);
}

void VulkanRenderer::drawFrame(Scene& scene, Camera& camera, PickState& pick, ViewportState& viewport)
{
	update(scene, camera, viewport);

	vkWaitForFences(context.logicalDevice, 1, &frameData.inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

	uint32_t imageIndex;
	VkResult result = vkAcquireNextImageKHR(context.logicalDevice, swapChain.handle, UINT64_MAX, frameData.imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);

	vkResetFences(context.logicalDevice, 1, &frameData.inFlightFences[currentFrame]);

	recordAllCommands(scene, camera, imageIndex, pick, viewport);

	// SUBMIT START
	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

	VkSemaphore waitSemaphores[] = { frameData.imageAvailableSemaphores[currentFrame] };
	VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = waitSemaphores;
	submitInfo.pWaitDstStageMask = waitStages;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &frameData.commandBuffers[currentFrame];

	VkSemaphore signalSemaphores[] = { frameData.renderFinishedSemaphores[imageIndex] };
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = signalSemaphores;

	VkResult submitResult = vkQueueSubmit(context.graphicsQueue, 1, &submitInfo, frameData.inFlightFences[currentFrame]);
	if (submitResult != VK_SUCCESS) {
		std::cerr << "vkQueueSubmit failed with VkResult: " << submitResult << std::endl;
		throw std::runtime_error("failed to submit draw command buffer!");
	}

	// PRESENT START	
	VkPresentInfoKHR presentInfo{};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = signalSemaphores;

	VkSwapchainKHR swapChains[] = { swapChain.handle };
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = swapChains;
	presentInfo.pImageIndices = &imageIndex;

	result = vkQueuePresentKHR(context.presentQueue, &presentInfo);

	// WINDOW RESIZE HANDLING
	if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized) {
		framebufferResized = false;
		resizeViewportResources();
		swapChain.recreateSwapChain(context, commandPool, frameData.maxFramesInFlight);

		ImGuiIO& io = ImGui::GetIO();
		io.DisplaySize = ImVec2(static_cast<float>(swapChain.extent.width), static_cast<float>(swapChain.extent.height));
	}
	else if (result != VK_SUCCESS) {
		throw std::runtime_error("failed to present swap chain image!");
	}

	// SELECTION HANDLING
	if (pick.wasClicked)
	{
		vkWaitForFences(context.logicalDevice, 1, &frameData.inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

		uint32_t id = pickId(currentFrame, pick.x, pick.y);
		scene.updateSelection(id);
		pick.wasClicked = false;
	}

	currentFrame = (currentFrame + 1) % frameData.maxFramesInFlight;
}

void VulkanRenderer::recordAllCommands(Scene& scene, Camera& camera, uint32_t imageIndex, PickState& pick, ViewportState& viewport)
{
	VkCommandBuffer cmdBuffer = frameData.commandBuffers[currentFrame];

	// COMMAND RECORDING START	
	vkResetCommandBuffer(cmdBuffer, 0);

	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

	if (vkBeginCommandBuffer(cmdBuffer, &beginInfo) != VK_SUCCESS) {
		throw std::runtime_error("failed to begin recording command buffer!");
	}

	// VIEWPORT RENDERING COMMANDS
	toColorAt(cmdBuffer, swapChain.outputImages[currentFrame]);

	surfacePass.record(context, cmdBuffer, commandPool, viewportExtent, frameData, swapChain, currentFrame, renderObjects);
	gridPass.record(cmdBuffer, frameData.cameraDescriptorSets[currentFrame], camera.getPosition(), invViewProj);

	//ID PASS (for outline and selection)
	std::shared_ptr<DMesh> selectedObj = scene.getSelectedObj();
	bool wantOutline = selectedObj && selectedObj->type == EditorType::Object;
	if (pick.wasClicked || wantOutline)
	{
		idPass.record(context, cmdBuffer, frameData.cameraDescriptorSets[currentFrame],
			swapChain, viewportExtent, currentFrame, renderObjects);
		idPass.copyToReadbackBuffer(context, cmdBuffer, currentFrame, viewportExtent, glm::ivec2(pick.x, pick.y));
	}
	if (wantOutline)
	{
		ImageUtils::transitionImageLayout(context, cmdBuffer, idPass.idTextures[currentFrame], VK_FORMAT_R32_UINT,
			VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 1);
		outlinePass.record(cmdBuffer, idPass.outlineDescriptorSets[currentFrame],
			viewportExtent, swapChain.outputImageViews[currentFrame], scene.getSelectedObjId());
	}

	//FINISH VIEWPORT RENDERING
	toShaderRead(cmdBuffer, swapChain.outputImages[currentFrame]);

	// IMGUI RENDERING COMMANDS
	viewport.textureHandle = (void*)guiRenderer->getViewportTextureHandle(currentFrame);
	guiRenderer->updateBuffers(currentFrame, frameData.maxFramesInFlight);
	ImageUtils::transitionImageLayout(context, cmdBuffer, swapChain.images[imageIndex], swapChain.imageFormat,
		VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 1);
	guiRenderer->recordCmdBuffer(currentFrame, cmdBuffer, commandPool, swapChain.imageViews[imageIndex]);

	// COMMAND RECORDING END
	ImageUtils::transitionImageLayout(context, cmdBuffer, swapChain.images[imageIndex], swapChain.imageFormat,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 1);

	if (vkEndCommandBuffer(cmdBuffer) != VK_SUCCESS) {
		throw std::runtime_error("failed to record command buffer!");
	}
}

uint32_t VulkanRenderer::pickId(uint32_t currentFrame, uint32_t pixelX, uint32_t pixelY)
{
	int32_t x = glm::clamp((int32_t)(pixelX - idPass.pickRadius), 0, (int32_t)(viewportExtent.width - idPass.boxSize));
	int32_t y = glm::clamp((int32_t)(pixelY - idPass.pickRadius), 0, (int32_t)(viewportExtent.height - idPass.boxSize));

	void* mapped;
	vkMapMemory(context.logicalDevice, idPass.readbackBufferMemory, 0, idPass.boxSize * idPass.boxSize * sizeof(uint32_t), 0, &mapped);
	
	uint32_t* ids = reinterpret_cast<uint32_t*>(mapped);

	int32_t localCursorX = (int32_t)pixelX - x;
	int32_t localCursorY = (int32_t)pixelY - y;

	uint32_t id = 0;
	int32_t closestId = INT32_MAX;

	//pick closest id to center of picking box (aka where the input was)
	for (int32_t y = 0; y < idPass.boxSize; y++)
	{
		for (int32_t x = 0; x < idPass.boxSize; x++)
		{
			uint32_t candidate = ids[y * idPass.boxSize + x];
			if (candidate == 0) continue;

			int32_t dx = x - localCursorX;
			int32_t dy = y - localCursorY;
			int32_t distSq = dx * dx + dy * dy;

			if (distSq < closestId)
			{
				closestId = distSq;
				id = candidate;
			}
		}
	}

	vkUnmapMemory(context.logicalDevice, idPass.readbackBufferMemory);

	return id;
}

bool VulkanRenderer::checkViewportResize(ViewportState& viewport)
{
	uint32_t newW = std::max((int)idPass.boxSize + 1, static_cast<int>(viewport.width));
	uint32_t newH = std::max((int)idPass.boxSize + 1, static_cast<int>(viewport.height));

	if (newW != viewportExtent.width || newH != viewportExtent.height)
	{
		viewportExtent = { newW, newH };
		return true;
	}
	if (swapChain.outputExtents[currentFrame].width != viewportExtent.width ||
		swapChain.outputExtents[currentFrame].height != viewportExtent.height)
	{
		return true;
	}
	return false;
}

void VulkanRenderer::updateUniformBuffer(uint32_t currentImage, glm::mat4 viewMatrix, glm::mat4 projectionMatrix)
{
	UniformBufferObject ubo{};
	ubo.view = viewMatrix;
	ubo.proj = projectionMatrix;
	ubo.proj[1][1] *= -1;
	invViewProj = glm::inverse(ubo.proj * ubo.view);

	memcpy(frameData.uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}

void VulkanRenderer::updateObjects(Scene& scene)
{
	vkDeviceWaitIdle(context.logicalDevice);

	for (auto& obj : renderObjects)
	{
		obj.cleanup(context);
	}
	renderObjects.clear();

	for (auto& dmesh : scene.objList)
	{
		RenderObject newRO;
		newRO.init(context, commandPool, dmesh, frameData.maxFramesInFlight);

		GpuMaterial basemat;
		basemat.pipeline = std::make_shared<VkPipeline>(surfacePass.BaseShaderPl);
		basemat.pipelineLayout = std::make_shared<VkPipelineLayout>(surfacePass.BaseShaderLayout);
		newRO.surfaceMaterial = basemat;

		GpuMaterial edgemat;
		edgemat.pipeline = std::make_shared<VkPipeline>(surfacePass.LineShaderPl);
		edgemat.pipelineLayout = std::make_shared<VkPipelineLayout>(surfacePass.LineShaderLayout);
		newRO.edgeMaterial = edgemat;

		GpuMaterial pointmat;
		pointmat.pipeline = std::make_shared<VkPipeline>(surfacePass.PointShaderPl);
		pointmat.pipelineLayout = std::make_shared<VkPipelineLayout>(surfacePass.PointShaderLayout);
		newRO.pointMaterial = pointmat;

		renderObjects.push_back(newRO);
	}
}

void VulkanRenderer::resizeViewportResources()
{
	vkDeviceWaitIdle(context.logicalDevice);

	swapChain.recreateCurrentResources(context, commandPool, currentFrame, viewportExtent);

	idPass.resizeCurrent(context, viewportExtent, currentFrame);

	guiRenderer->reloadOutputImages(swapChain.outputSampler, swapChain.outputImageViews);
}

void VulkanRenderer::toColorAt(VkCommandBuffer& cmdBuffer, VkImage& image)
{
	VkImageMemoryBarrier2 toColorAttachment{};
	toColorAttachment.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
	toColorAttachment.srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
	toColorAttachment.srcAccessMask = VK_ACCESS_2_SHADER_READ_BIT; // 0 if first use
	toColorAttachment.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
	toColorAttachment.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
	toColorAttachment.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; // or SHADER_READ_ONLY_OPTIMAL
	toColorAttachment.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	toColorAttachment.image = image;
	toColorAttachment.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

	VkDependencyInfo dep{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
	dep.imageMemoryBarrierCount = 1;
	dep.pImageMemoryBarriers = &toColorAttachment;
	vkCmdPipelineBarrier2(cmdBuffer, &dep);
}

void VulkanRenderer::toShaderRead(VkCommandBuffer& cmdBuffer, VkImage& image)
{
	VkImageMemoryBarrier2 toShaderRead{};
	toShaderRead.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
	toShaderRead.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
	toShaderRead.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
	toShaderRead.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
	toShaderRead.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
	toShaderRead.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	toShaderRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	toShaderRead.image = image;
	toShaderRead.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

	VkDependencyInfo depInfo{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
	depInfo.imageMemoryBarrierCount = 1;
	depInfo.pImageMemoryBarriers = &toShaderRead;
	vkCmdPipelineBarrier2(cmdBuffer, &depInfo);
}

/////////////
//PUBLIC API

void VulkanRenderer::onResize()
{
	framebufferResized = true;
}
