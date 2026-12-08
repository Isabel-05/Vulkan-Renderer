#pragma once
#include "VulkanContext.h"
#include "CommandPool.h"
#include "Swapchain.h"
#include "RenderObject.h"
#include <glm/glm.hpp>

struct IdPushConstants
{
	glm::mat4 model;
	uint32_t id;
};

struct IdRenderpass 
{
	void createResources(VulkanContext& context, VkDescriptorSetLayout& cameraDsLayout, VkDescriptorSetLayout outlineDS,
		VkDescriptorPool descriptorPool, VkExtent2D inExtent, uint32_t maxFramesInFlight);
	void resize(VulkanContext& context, VkExtent2D inExtent);
	void resizeCurrent(VulkanContext& context, VkExtent2D inExtent, uint32_t currentFrame);
	void cleanup(VulkanContext& context);

	void record(VulkanContext& context, VkCommandBuffer& cmdBuffer, VkDescriptorSet& cameraDs, Swapchain& swapChain,
		VkExtent2D viewportExtent, uint32_t currentFrame, std::vector<RenderObject>& objList);
	void copyToReadbackBuffer(VulkanContext& context, VkCommandBuffer& cmdBuffer, uint32_t currentFrame, VkExtent2D viewportExtent, glm::ivec2 pickPos);
	void updateDescriptorSets(VulkanContext& context);

	
	VkPipeline idEditPipeline;
	VkPipelineLayout idEditPipelineLayout;

	VkPipeline idObjectPipeline;
	VkPipelineLayout idObjectPipelineLayout;

	std::vector<VkImage> idTextures;
	std::vector<VkImageView> idTextureViews;
	std::vector<VkDeviceMemory> idTextureMemories;

	VkBuffer readbackBuffer;
	VkDeviceMemory readbackBufferMemory;

	VkSampler outlineSampler;
	std::vector<VkDescriptorSet> outlineDescriptorSets;

	VkExtent2D extent;

	const uint32_t pickRadius = 8;
	const uint32_t boxSize = (pickRadius * 2) + 1;
};