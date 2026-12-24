#include "SurfacePass.h"


void SurfacePass::record(VulkanContext& context, VkCommandBuffer& cmdBuffer, CommandPool& cmdPool,
	VkExtent2D viewportExtent, FrameData& frameData, Swapchain& swapChain, uint32_t currentFrame, std::vector<RenderObject>& objList)
{
	VkRenderingAttachmentInfoKHR colorAttachment{};
	colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
	colorAttachment.imageView = swapChain.colorImageView;
	colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	colorAttachment.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
	colorAttachment.resolveImageView = swapChain.outputImageViews[currentFrame];
	colorAttachment.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	float bgcolor = 0.05f;
	colorAttachment.clearValue.color = { bgcolor, bgcolor, bgcolor, 1.0f };

	VkRenderingAttachmentInfo depthInfo{};
	depthInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depthInfo.pNext = nullptr;
	depthInfo.imageView = swapChain.depthImageView;
	depthInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	depthInfo.resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
	depthInfo.resolveImageView = swapChain.depthResolveView;
	depthInfo.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	depthInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depthInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	depthInfo.clearValue.depthStencil = { 1.0f, 0 };

	VkRenderingInfoKHR renderingInfo{};
	renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO_KHR;
	renderingInfo.renderArea = { {0, 0}, viewportExtent };
	renderingInfo.layerCount = 1;
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &colorAttachment;
	renderingInfo.pDepthAttachment = &depthInfo;

	vkCmdBeginRendering(cmdBuffer, &renderingInfo);

	VkViewport viewport{};
	viewport.x = 0.0f;
	viewport.y = 0.0f;
	viewport.width = static_cast<float>(viewportExtent.width);
	viewport.height = static_cast<float>(viewportExtent.height);
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;
	vkCmdSetViewport(cmdBuffer, 0, 1, &viewport);

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = viewportExtent;
	vkCmdSetScissor(cmdBuffer, 0, 1, &scissor);

	//DRAW OBJECTS	
	for (auto& RO : objList)
	{
		RO.sync(context, cmdPool, currentFrame);
		RO.drawSurface(context, cmdPool, cmdBuffer, frameData.cameraDescriptorSets[currentFrame], currentFrame);

		if (RO.gpuCache.dataMesh->type == EditorType::Edit)
		{
			RO.drawEdges(context, cmdPool, cmdBuffer, frameData.cameraDescriptorSets[currentFrame], currentFrame);
			RO.drawPoints(context, cmdPool, cmdBuffer, frameData.cameraDescriptorSets[currentFrame], currentFrame);
		}
	}
}

void SurfacePass::createResources(VulkanContext& context, VkDescriptorSetLayout& cameraDsLayout, VkFormat& swapchainFormat)
{
	MaterialUtils::createPipeline(
		context,
		std::string(SHADER_DIR) + "BaseVert.spv",
		std::string(SHADER_DIR) + "BaseFrag.spv",
		cameraDsLayout,
		VK_TRUE,
		VK_TRUE,
		VK_TRUE,
		VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		VK_POLYGON_MODE_FILL,
		swapchainFormat,
		64, // glm::mat4
		context.msaaSamples,
		SurfaceVertexAttribs::getBindingDescription(),
		SurfaceVertexAttribs::getAttributeDescriptions(),
		BaseShaderPl,
		BaseShaderLayout
	);

	MaterialUtils::createPipeline(
		context,
		std::string(SHADER_DIR) + "LineVert.spv",
		std::string(SHADER_DIR) + "LineFrag.spv",
		cameraDsLayout,
		VK_TRUE,
		VK_FALSE,
		VK_TRUE,
		VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
		VK_POLYGON_MODE_LINE,
		swapchainFormat,
		64,
		context.msaaSamples,
		PointVertexAttribs::getBindingDescription(),
		PointVertexAttribs::getAttributeDescriptions(),
		LineShaderPl,
		LineShaderLayout
	);

	MaterialUtils::createPipeline(
		context,
		std::string(SHADER_DIR) + "PointVert.spv",
		std::string(SHADER_DIR) + "PointFrag.spv",
		cameraDsLayout,
		VK_TRUE,
		VK_FALSE,
		VK_TRUE,
		VK_PRIMITIVE_TOPOLOGY_POINT_LIST,
		VK_POLYGON_MODE_POINT,
		swapchainFormat,
		64,
		context.msaaSamples,
		PointVertexAttribs::getBindingDescription(),
		PointVertexAttribs::getAttributeDescriptions(),
		PointShaderPl,
		PointShaderLayout
	);
}

void SurfacePass::cleanup(VulkanContext& context)
{
	vkDestroyPipeline(context.logicalDevice, BaseShaderPl, nullptr);
	vkDestroyPipelineLayout(context.logicalDevice, BaseShaderLayout, nullptr);

	vkDestroyPipeline(context.logicalDevice, LineShaderPl, nullptr);
	vkDestroyPipelineLayout(context.logicalDevice, LineShaderLayout, nullptr);

	vkDestroyPipeline(context.logicalDevice, PointShaderPl, nullptr);
	vkDestroyPipelineLayout(context.logicalDevice, PointShaderLayout, nullptr);
}
