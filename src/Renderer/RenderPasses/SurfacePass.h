#pragma once
#include "ShaderResources.h"
#include "CommandPool.h"
#include "FrameData.h"
#include "Swapchain.h"
#include "MaterialUtils.h"
#include "GpuMeshCache.h"
#include "RenderObject.h"


struct SurfacePass
{
	void record(VulkanContext& context, VkCommandBuffer& cmdBuffer, CommandPool& cmdPool,
		VkExtent2D viewportExtent, FrameData& frameData, Swapchain& swapChain, uint32_t currentFrame, std::vector<RenderObject>& objList);
	void createResources(VulkanContext& context, VkDescriptorSetLayout& cameraDsLayout, VkFormat& swapchainFormat);
	void cleanup(VulkanContext& context);


	VkPipeline BaseShaderPl;
	VkPipelineLayout BaseShaderLayout;

	VkPipeline LineShaderPl;
	VkPipelineLayout LineShaderLayout;

	VkPipeline PointShaderPl;
	VkPipelineLayout PointShaderLayout;
};