#include "ShaderResources.h"
#include "MaterialUtils.h"
#include "GpuMeshCache.h"


void ShaderResources::cleanup(VulkanContext& context)
{
	//destroying descriptor pool also implicitly frees the descriptor sets allocated from it, so we dont have to free those individually
	vkDestroyDescriptorPool(context.logicalDevice, descriptorPool, nullptr);

	vkDestroyDescriptorSetLayout(context.logicalDevice, cameraDSLayout, nullptr);
	vkDestroyDescriptorSetLayout(context.logicalDevice, outlineDSLayout, nullptr);
}

void ShaderResources::createDescriptorSetLayouts(VulkanContext& context)
{
	//uniform buffer layout for Model view projection matrices
	VkDescriptorSetLayoutBinding uboLayoutBinding{};
	uboLayoutBinding.binding = 0;
	uboLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	uboLayoutBinding.descriptorCount = 1;
	uboLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

	VkDescriptorSetLayoutBinding cameraBinding = uboLayoutBinding;
	VkDescriptorSetLayoutCreateInfo cameralayoutInfo{};
	cameralayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	cameralayoutInfo.bindingCount = 1;
	cameralayoutInfo.pBindings = &cameraBinding;

	if (vkCreateDescriptorSetLayout(context.logicalDevice, &cameralayoutInfo, nullptr, &cameraDSLayout) != VK_SUCCESS) {
		throw std::runtime_error("failed to create descriptor set layout!");
	}

	VkDescriptorSetLayoutBinding idTextureBinding{};
	idTextureBinding.binding = 0;
	idTextureBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	idTextureBinding.descriptorCount = 1;
	idTextureBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	idTextureBinding.pImmutableSamplers = nullptr;

	VkDescriptorSetLayoutCreateInfo outlineLayoutInfo{};
	outlineLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	outlineLayoutInfo.bindingCount = 1;
	outlineLayoutInfo.pBindings = &idTextureBinding;

	if (vkCreateDescriptorSetLayout(context.logicalDevice, &outlineLayoutInfo, nullptr, &outlineDSLayout) != VK_SUCCESS) {
		throw std::runtime_error("failed to create id texture descriptor set layout!");
	}
}

void ShaderResources::createDescriptorPool(VulkanContext& context)
{
	VkDescriptorPoolSize poolSizes[2]{};
	poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	poolSizes[0].descriptorCount = 1000;
	poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	poolSizes[1].descriptorCount = 1000;

	VkDescriptorPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	poolInfo.poolSizeCount = 2;
	poolInfo.pPoolSizes = poolSizes;
	poolInfo.maxSets = 1000;

	if (vkCreateDescriptorPool(context.logicalDevice, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS) {
		throw std::runtime_error("failed to create descriptor pool!");
	}
}