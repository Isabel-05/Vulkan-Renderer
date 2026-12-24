#pragma once
#include "VulkanContext.h"
#include "CommandPool.h"
#include "DMesh.h"
#include "BufferUtils.h"

#include <memory>

struct GpuBuffer {

	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	VkDeviceSize capacity = 0;   // bytes currently allocated
	uint32_t count = 0;          // element count currently valid

	void cleanup(VulkanContext& context);

	template <typename T>
	void uploadOrResize(VulkanContext& ctx, CommandPool& pool, const std::vector<T>& data, VkBufferUsageFlags usage)
	{
		VkDeviceSize needed = sizeof(T) * data.size();
		if (needed == 0) return;

		if (needed > capacity)
		{
			if (buffer) { vkDestroyBuffer(ctx.logicalDevice, buffer, nullptr); vkFreeMemory(ctx.logicalDevice, memory, nullptr); }
			BufferUtils::createBuffer(ctx, needed, usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, buffer, memory);
			capacity = needed;
		}

		VkBuffer staging;
		VkDeviceMemory stagingMem;
		BufferUtils::createBuffer(ctx, needed, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging, stagingMem);

		void* mapped;
		vkMapMemory(ctx.logicalDevice, stagingMem, 0, needed, 0, &mapped);
		memcpy(mapped, data.data(), (size_t)needed);
		vkUnmapMemory(ctx.logicalDevice, stagingMem);

		BufferUtils::copyBuffer(ctx, pool, staging, buffer, needed);

		vkDestroyBuffer(ctx.logicalDevice, staging, nullptr);
		vkFreeMemory(ctx.logicalDevice, stagingMem, nullptr);
		count = (uint32_t)data.size();
	}
};

struct GpuSurfaceVertex
{
	glm::vec3 pos;
	glm::vec3 normal;
	glm::vec2 uv;
};

struct GpuPointVertex
{
	glm::vec3 pos;
	uint32_t selected;
};

namespace SurfaceVertexAttribs
{
	VkVertexInputBindingDescription getBindingDescription();
	std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
}

namespace PointVertexAttribs
{
	//shared by the point-cloud and edge-list pipelines: position-only input
	VkVertexInputBindingDescription getBindingDescription();
	std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
}

struct CornerTri { uint32_t c0, c1, c2, face; };

struct SurfaceExtract
{
	std::vector<GpuSurfaceVertex> vertices;	 //deduplicated by (position, normal, uv)
	std::vector<uint32_t> indices;	//3 per triangle
};

struct CornerKey
{
	uint32_t vert;
	glm::vec3 normal;
	glm::vec2 uv;
	bool operator==(const CornerKey& o) const
	{
		return vert == o.vert && normal == o.normal && uv == o.uv;
	}
};

struct GpuMeshCache
{
	std::shared_ptr<DMesh> dataMesh;

	//full mesh (triangulated, modifiers, etc)
	std::vector<GpuBuffer> surfaceVertBuffers;
	std::vector<GpuBuffer> surfaceIdxBuffers;

	//only datamesh points/edges (for edit mode overlay)
	std::vector<GpuBuffer> pointBuffers;
	std::vector<GpuBuffer> edgeIdxBuffers;

	void sync(VulkanContext& context, CommandPool& cmdPool, uint32_t currentFrame);

	void init(VulkanContext& context, CommandPool& cmdPool, std::shared_ptr<DMesh> dmesh, uint32_t framesInFlight);
	void cleanup(VulkanContext& context);

private:
	MeshVersion synced{ 0, 0, 0, 0, 0 }; //zeros so it doesnt match dmesh version on init

	std::vector<CornerTri> buildCornerTris(const DMesh& mesh);
	std::vector<glm::vec3> buildCornerNormals(const DMesh& mesh, const std::vector<CornerTri>& tris);

	SurfaceExtract extractSurface(const DMesh& mesh);
	std::vector<uint32_t> extractEdgeIndices(const DMesh& mesh);
	std::vector<GpuPointVertex> extractPoints(const DMesh& mesh);
};