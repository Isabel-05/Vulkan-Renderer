#include "IdRenderpass.h"
#include "MaterialUtils.h"
#include "Image.h"
#include "GpuMeshCache.h"

#include <array>

void IdRenderpass::createResources(VulkanContext& context, VkDescriptorSetLayout& cameraDsLayout, VkDescriptorSetLayout outlineDS, VkDescriptorPool pool, VkExtent2D inExtent, uint32_t maxFramesInFlight)
{
    extent = inExtent;

    MaterialUtils::createPipeline(
        context,
        std::string(SHADER_DIR) + "IdObjectVert.spv",
        std::string(SHADER_DIR) + "IdObjectFrag.spv",
        cameraDsLayout,
        VK_FALSE,
        VK_FALSE,
        VK_FALSE,
        VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        VkPolygonMode::VK_POLYGON_MODE_FILL,
        VK_FORMAT_R32_UINT,
        sizeof(IdPushConstants),
        VK_SAMPLE_COUNT_1_BIT,
        SurfaceVertexAttribs::getBindingDescription(),
        SurfaceVertexAttribs::getAttributeDescriptions(),
        idObjectPipeline,
        idObjectPipelineLayout
    );

    MaterialUtils::createPipeline(
        context,
        std::string(SHADER_DIR) + "IdEditVert.spv",
        std::string(SHADER_DIR) + "IdEditFrag.spv",
        cameraDsLayout,
        VK_FALSE,
        VK_FALSE,
        VK_TRUE,
        VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_POINT_LIST,
        VkPolygonMode::VK_POLYGON_MODE_POINT,
        VK_FORMAT_R32_UINT,
        sizeof(IdPushConstants),
        VK_SAMPLE_COUNT_1_BIT,
        PointVertexAttribs::getBindingDescription(),
        PointVertexAttribs::getAttributeDescriptions(),
        idEditPipeline,
        idEditPipelineLayout
    );

	idTextures.resize(maxFramesInFlight);
	idTextureViews.resize(maxFramesInFlight);
	idTextureMemories.resize(maxFramesInFlight);

    for (uint32_t i = 0; i < maxFramesInFlight; i++)
    {
        ImageUtils::createImage(
            context,
            inExtent.width,
            inExtent.height,
            VK_FORMAT_R32_UINT,
            VkImageTiling::VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            idTextures[i],
            idTextureMemories[i]
        );

        ImageUtils::createImageView(
            context,
            idTextures[i],
            VK_FORMAT_R32_UINT,
            VK_IMAGE_ASPECT_COLOR_BIT,
            idTextureViews[i],
            1
        );
    }

    BufferUtils::createBuffer(
        context,
        boxSize * boxSize * sizeof(uint32_t),
        VkBufferUsageFlagBits::VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        readbackBuffer,
        readbackBufferMemory
    );

    //no filtering/linear interpol sampler for uint texture
    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_NEAREST;
    samplerInfo.minFilter = VK_FILTER_NEAREST;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;

    if (vkCreateSampler(context.logicalDevice, &samplerInfo, nullptr, &outlineSampler) != VK_SUCCESS) {
        throw std::runtime_error("failed to create id texture sampler!");
    }

    std::vector<VkDescriptorSetLayout> layouts(maxFramesInFlight, outlineDS);
    VkDescriptorSetAllocateInfo dsAllocInfo{};
    dsAllocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsAllocInfo.descriptorPool = pool;
    dsAllocInfo.descriptorSetCount = maxFramesInFlight;
    dsAllocInfo.pSetLayouts = layouts.data();

    outlineDescriptorSets.resize(maxFramesInFlight);
    if (vkAllocateDescriptorSets(context.logicalDevice, &dsAllocInfo, outlineDescriptorSets.data()) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate id texture descriptor sets!");
    }

	updateDescriptorSets(context);
}

void IdRenderpass::record(VulkanContext& context, VkCommandBuffer& cmdBuffer, VkDescriptorSet& cameraDs, Swapchain& swapChain,
    VkExtent2D viewportExtent, uint32_t currentFrame, std::vector<RenderObject>& objList)
{
    ImageUtils::transitionImageLayout(context, cmdBuffer, idTextures[currentFrame], VK_FORMAT_R32_UINT,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 1);

    VkRenderingAttachmentInfo colorAttachment{};
    colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    colorAttachment.imageView = idTextureViews[currentFrame];
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue.color.uint32[0] = 0;

    VkRenderingAttachmentInfo depthAttachment{};
    depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView = swapChain.depthResolveView;
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;   // reuse depth from the last real frame
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;

    VkRenderingInfo renderInfo{};
    renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderInfo.renderArea = { {0, 0}, viewportExtent };
    renderInfo.layerCount = 1;
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments = &colorAttachment;
    renderInfo.pDepthAttachment = &depthAttachment;

    vkCmdBeginRendering(cmdBuffer, &renderInfo);

    VkViewport viewport{ 0, 0, (float)viewportExtent.width, (float)viewportExtent.height, 0.0f, 1.0f };
    vkCmdSetViewport(cmdBuffer, 0, 1, &viewport);
    VkRect2D scissor{ {0,0}, viewportExtent };
    vkCmdSetScissor(cmdBuffer, 0, 1, &scissor);

    for (uint32_t i = 0; i < objList.size(); i++)
    {
        RenderObject& obj = objList[i];

        if (obj.gpuCache.dataMesh->type == EditorType::Object)
        {
            vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, idObjectPipeline);
            VkBuffer vbufs[] = { obj.gpuCache.surfaceVertBuffers.at(currentFrame).buffer};
            VkDeviceSize offsets[] = { 0 };
            vkCmdBindVertexBuffers(cmdBuffer, 0, 1, vbufs, offsets);
            vkCmdBindIndexBuffer(cmdBuffer, obj.gpuCache.surfaceIdxBuffers.at(currentFrame).buffer, 0, VK_INDEX_TYPE_UINT32);
            vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, idObjectPipelineLayout, 0, 1, &cameraDs, 0, nullptr);

            IdPushConstants pc{ obj.getModelMatrix(), objList[i].gpuCache.dataMesh->id };
            vkCmdPushConstants(cmdBuffer, idObjectPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(pc), &pc);

            vkCmdDrawIndexed(cmdBuffer, obj.gpuCache.surfaceIdxBuffers.at(currentFrame).count, 1, 0, 0, 0);
        }
        else
        {
            vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, idEditPipeline);
            VkBuffer vbufs[] = { obj.gpuCache.pointBuffers.at(currentFrame).buffer };
            VkDeviceSize offsets[] = { 0 };
            vkCmdBindVertexBuffers(cmdBuffer, 0, 1, vbufs, offsets);
            vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, idEditPipelineLayout, 0, 1, &cameraDs, 0, nullptr);

            IdPushConstants pc{ obj.getModelMatrix(), 0 };
            vkCmdPushConstants(cmdBuffer, idEditPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(pc), &pc);

            vkCmdDraw(cmdBuffer, obj.gpuCache.pointBuffers.at(currentFrame).count, 1, 0, 0);
        }
    }
    vkCmdEndRendering(cmdBuffer);
}

void IdRenderpass::copyToReadbackBuffer(VulkanContext& context, VkCommandBuffer& cmdBuffer, uint32_t currentFrame, VkExtent2D viewportExtent, glm::ivec2 pickPos)
{
    ImageUtils::transitionImageLayout(context, cmdBuffer, idTextures[currentFrame], VK_FORMAT_R32_UINT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 1);

    //make sure box isnt outside of extent bounds
    int32_t valX = static_cast<int32_t>(pickPos.x) - static_cast<int32_t>(pickRadius);
    int32_t valY = static_cast<int32_t>(pickPos.y) - static_cast<int32_t>(pickRadius);
    int32_t maxX = static_cast<int32_t>(viewportExtent.width) - static_cast<int32_t>(boxSize);
    int32_t maxY = static_cast<int32_t>(viewportExtent.height) - static_cast<int32_t>(boxSize);

    int32_t x = glm::clamp(valX, 0, maxX);
    int32_t y = glm::clamp(valY, 0, maxY);


    VkBufferImageCopy region{};
    region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT /*VkImageAspectFlags */, 0 /*mipLevel*/, 0 /*baseArrayLayer*/, 1 /*layerCount*/ };
    region.imageOffset = { x, y, 0 };
    region.imageExtent = { boxSize, boxSize, 1 }; //safe bc min is 0
    vkCmdCopyImageToBuffer(cmdBuffer, idTextures[currentFrame], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readbackBuffer, 1, &region);
}

void IdRenderpass::updateDescriptorSets(VulkanContext& context)
{
    for (size_t i = 0; i < outlineDescriptorSets.size(); i++)
    {
        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView = idTextureViews[i];
        imageInfo.sampler = outlineSampler;

        VkWriteDescriptorSet writeSet{};
        writeSet.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writeSet.dstSet = outlineDescriptorSets[i];
        writeSet.dstBinding = 0;
        writeSet.descriptorCount = 1;
        writeSet.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writeSet.pImageInfo = &imageInfo;

        vkUpdateDescriptorSets(context.logicalDevice, 1, &writeSet, 0, nullptr);
    }
}


void IdRenderpass::cleanup(VulkanContext& context)
{
	for (int i = 0; i < idTextures.size(); i++)
	{
		vkDestroyImageView(context.logicalDevice, idTextureViews[i], nullptr);
		vkDestroyImage(context.logicalDevice, idTextures[i], nullptr);
		vkFreeMemory(context.logicalDevice, idTextureMemories[i], nullptr);
	}

	vkDestroySampler(context.logicalDevice, outlineSampler, nullptr);

    vkDestroyBuffer(context.logicalDevice, readbackBuffer, nullptr);
    vkFreeMemory(context.logicalDevice, readbackBufferMemory, nullptr);

    vkDestroyPipeline(context.logicalDevice, idObjectPipeline, nullptr);
    vkDestroyPipelineLayout(context.logicalDevice, idObjectPipelineLayout, nullptr);

    vkDestroyPipeline(context.logicalDevice, idEditPipeline, nullptr);
    vkDestroyPipelineLayout(context.logicalDevice, idEditPipelineLayout, nullptr);
}

void IdRenderpass::resize(VulkanContext& context, VkExtent2D inExtent)
{
    extent = inExtent;
    size_t size = idTextures.size();
    
    for (int i = 0; i < size; i++)
    {
        vkDestroyImageView(context.logicalDevice, idTextureViews[i], nullptr);
        vkDestroyImage(context.logicalDevice, idTextures[i], nullptr);
        vkFreeMemory(context.logicalDevice, idTextureMemories[i], nullptr);
    }

    for (uint32_t i = 0; i < size; i++)
    {
        ImageUtils::createImage(
            context,
            inExtent.width,
            inExtent.height,
            VK_FORMAT_R32_UINT,
            VkImageTiling::VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            idTextures[i],
            idTextureMemories[i]
        );

        ImageUtils::createImageView(
            context,
            idTextures[i],
            VK_FORMAT_R32_UINT,
            VK_IMAGE_ASPECT_COLOR_BIT,
            idTextureViews[i],
            1
        );
    }

	updateDescriptorSets(context);
}

void IdRenderpass::resizeCurrent(VulkanContext& context, VkExtent2D inExtent, uint32_t currentFrame)
{
    vkDestroyImageView(context.logicalDevice, idTextureViews[currentFrame], nullptr);
    vkDestroyImage(context.logicalDevice, idTextures[currentFrame], nullptr);
    vkFreeMemory(context.logicalDevice, idTextureMemories[currentFrame], nullptr);

    ImageUtils::createImage(
        context,
        inExtent.width,
        inExtent.height,
        VK_FORMAT_R32_UINT,
        VkImageTiling::VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        VkMemoryPropertyFlagBits::VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        idTextures[currentFrame],
        idTextureMemories[currentFrame]
    );

    ImageUtils::createImageView(
        context,
        idTextures[currentFrame],
        VK_FORMAT_R32_UINT,
        VK_IMAGE_ASPECT_COLOR_BIT,
        idTextureViews[currentFrame],
        1
    );

    updateDescriptorSets(context);
}
