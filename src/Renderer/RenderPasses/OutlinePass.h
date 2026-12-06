#pragma once 
#include "ShaderResources.h"


struct OutlinePass
{
	void record(VkCommandBuffer& cmdBuffer, VkDescriptorSet& outlineDs, VkExtent2D viewportExtent, VkImageView& target, uint32_t selectedObjId);
	void createResources(VulkanContext& context, const VkFormat& swapchainFormat, const VkDescriptorSetLayout& layout);
	void cleanup(VulkanContext& context);

	VkPipeline OutlineShaderPl;
	VkPipelineLayout OutlineShaderLayout;
};