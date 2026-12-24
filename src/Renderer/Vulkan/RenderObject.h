#pragma once
#include "GpuMeshCache.h"
#include "FrameData.h"

struct GpuMaterial
{
	std::shared_ptr<VkPipeline> pipeline;
	std::shared_ptr<VkPipelineLayout> pipelineLayout;
};

struct RenderObject
{
	GpuMeshCache gpuCache;

	GpuMaterial surfaceMaterial;
	GpuMaterial pointMaterial;
	GpuMaterial edgeMaterial;

	void init(VulkanContext& context, CommandPool& cmdPool, std::shared_ptr<DMesh> dmesh, uint32_t maxFramesInFlight);
	void cleanup(VulkanContext& context);

	glm::mat4 getModelMatrix() const;
	void sync(VulkanContext& context, CommandPool& cmdPool, uint32_t currentFrame);
	void drawSurface(VulkanContext& context, CommandPool& cmdPool, VkCommandBuffer& commandBuffer, VkDescriptorSet& cameraDS, uint32_t currentFrame);
	void drawEdges(VulkanContext& context, CommandPool& cmdPool, VkCommandBuffer& commandBuffer, VkDescriptorSet& cameraDS, uint32_t currentFrame);
	void drawPoints(VulkanContext& context, CommandPool& cmdPool, VkCommandBuffer& commandBuffer, VkDescriptorSet& cameraDS, uint32_t currentFrame);
};