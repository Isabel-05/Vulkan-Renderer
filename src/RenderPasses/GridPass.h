#pragma once
#include "ShaderResources.h"


struct GridPass
{
	void record(VkCommandBuffer& cmdBuffer, VkDescriptorSet& cameraDs, glm::vec3 cameraPos, glm::mat4 invViewProj);
	void createResources(VulkanContext& context, const VkFormat& swapchainFormat, const VkDescriptorSetLayout& layout);
	void cleanup(VulkanContext& context);

	VkPipeline GridShaderPl;
	VkPipelineLayout GridShaderLayout;
};