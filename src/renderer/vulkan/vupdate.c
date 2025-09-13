#include "vupdate.h"
#include <easylogger.h>
#include "renderer/vulkan/vutils.h"
#include "renderer/vulkan/vinit.h"
#include "renderer/vulkan/vclean.h"
#include "renderer/renderer.h"

Renderer* g_vupdt_renderer_ref = NULL;

void VUPDT_RecordCommand(VkCommandBuffer command) {
    VkCommandBufferBeginInfo beginInfo = { 0 };
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    VkResult result = vkBeginCommandBuffer(command, &beginInfo);
    EZ_ASSERT(result == VK_SUCCESS, "Failed to begin recording command buffer!");

    // fire chips
    {
        vkCmdBindPipeline(
            command,
            VK_PIPELINE_BIND_POINT_COMPUTE,
            g_vupdt_renderer_ref->vulkan.core.context.pipeline.pipeline[0]);

        vkCmdBindDescriptorSets(
            command,
            VK_PIPELINE_BIND_POINT_COMPUTE,
            g_vupdt_renderer_ref->vulkan.core.context.pipeline.layout[0],
            0,
            1,
            &(g_vupdt_renderer_ref->vulkan.core.context.renderdata.descriptors[0].sets[g_vupdt_renderer_ref->swapchain.index]),
            0,
            NULL);

        float imgw = (uint32_t)g_vupdt_renderer_ref->dimensions.x;
        float imgh = (uint32_t)g_vupdt_renderer_ref->dimensions.y;
        vkCmdDispatch(command, ceil((imgw * imgh) / ((float)INVOCATION_GROUP_SIZE)), 1, 1);
    }

    // render image
    {
        vkCmdBindPipeline(
            command,
            VK_PIPELINE_BIND_POINT_COMPUTE,
            g_vupdt_renderer_ref->vulkan.core.context.pipeline.pipeline[1]);

        vkCmdBindDescriptorSets(
            command,
            VK_PIPELINE_BIND_POINT_COMPUTE,
            g_vupdt_renderer_ref->vulkan.core.context.pipeline.layout[1],
            0,
            1,
            &(g_vupdt_renderer_ref->vulkan.core.context.renderdata.descriptors[1].sets[g_vupdt_renderer_ref->swapchain.index]),
            0,
            NULL);

        float imgw = (uint32_t)g_vupdt_renderer_ref->dimensions.x;
        float imgh = (uint32_t)g_vupdt_renderer_ref->dimensions.y;
        vkCmdDispatch(command, ceil((imgw * imgh) / ((float)INVOCATION_GROUP_SIZE)), 1, 1);
    }

    // Copy image to staging
    {
        VkBufferImageCopy region = { 0 };
        region.bufferOffset = 0;
        region.bufferRowLength = 0; // Tightly packed
        region.bufferImageHeight = 0;
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;
        region.imageOffset = (VkOffset3D){ 0, 0, 0 };
        region.imageExtent = (VkExtent3D){ g_vupdt_renderer_ref->dimensions.x, g_vupdt_renderer_ref->dimensions.y, 1 };
        vkCmdCopyImageToBuffer(
            command,
            g_vupdt_renderer_ref->vulkan.core.context.targets[g_vupdt_renderer_ref->swapchain.index].image,
            VK_IMAGE_LAYOUT_GENERAL, g_vupdt_renderer_ref->vulkan.core.bridge.buffer, 1, &region);
    }

    // End command
    result = vkEndCommandBuffer(command);
    if (result != VK_SUCCESS) {
        EZ_FATAL("Failed to record command!");
    }
}

void VUPDT_DescriptorSets(VulkanDescriptors* descriptors) {
    uint32_t imgw = (uint32_t)g_vupdt_renderer_ref->dimensions.x;
    uint32_t imgh = (uint32_t)g_vupdt_renderer_ref->dimensions.y;
    for (size_t i = 0; i < CPUSWAP_LENGTH; i++) {
        VkDescriptorBufferInfo bufferInfo = { 0 };
        bufferInfo.buffer = g_vupdt_renderer_ref->vulkan.core.context.renderdata.ubos.objects[i].buffer;
        bufferInfo.offset = 0;
        bufferInfo.range = sizeof(UniformBufferObject);

        VkDescriptorBufferInfo pileStorageBufferInfo = { 0 };
        pileStorageBufferInfo.buffer = g_vupdt_renderer_ref->vulkan.core.context.renderdata.pile_ssbos[i].buffer;
        pileStorageBufferInfo.offset = 0;
        pileStorageBufferInfo.range = sizeof(Pile) * imgw * imgh;

        VkDescriptorBufferInfo pileBufferStorageBufferInfo = { 0 };
        pileBufferStorageBufferInfo.buffer = g_vupdt_renderer_ref->vulkan.core.context.renderdata.pilebuffer_ssbos[i].buffer;
        pileBufferStorageBufferInfo.offset = 0;
        pileBufferStorageBufferInfo.range = sizeof(Pile) * imgw * imgh;

        VkWriteDescriptorSet descriptorWrites[3] = { 0 };

        descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[0].dstSet = descriptors[0].sets[i];
        descriptorWrites[0].dstBinding = 0;
        descriptorWrites[0].dstArrayElement = 0;
        descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrites[0].descriptorCount = 1;
        descriptorWrites[0].pBufferInfo = &bufferInfo;

        descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[1].dstSet = descriptors[0].sets[i];
        descriptorWrites[1].dstBinding = 1;
        descriptorWrites[1].dstArrayElement = 0;
        descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        descriptorWrites[1].descriptorCount = 1;
        descriptorWrites[1].pBufferInfo = &pileStorageBufferInfo;

        descriptorWrites[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[2].dstSet = descriptors[0].sets[i];
        descriptorWrites[2].dstBinding = 2;
        descriptorWrites[2].dstArrayElement = 0;
        descriptorWrites[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        descriptorWrites[2].descriptorCount = 1;
        descriptorWrites[2].pBufferInfo = &pileBufferStorageBufferInfo;

        vkUpdateDescriptorSets(g_vupdt_renderer_ref->vulkan.core.general.interface, 3, descriptorWrites, 0, NULL);
    }
    for (size_t i = 0; i < CPUSWAP_LENGTH; i++) {
        VkDescriptorBufferInfo pileStorageBufferInfo = { 0 };
        pileStorageBufferInfo.buffer = g_vupdt_renderer_ref->vulkan.core.context.renderdata.pile_ssbos[i].buffer;
        pileStorageBufferInfo.offset = 0;
        pileStorageBufferInfo.range = sizeof(Pile) * imgw * imgh;
        
        VkDescriptorBufferInfo pileBufferStorageBufferInfo = { 0 };
        pileBufferStorageBufferInfo.buffer = g_vupdt_renderer_ref->vulkan.core.context.renderdata.pilebuffer_ssbos[i].buffer;
        pileBufferStorageBufferInfo.offset = 0;
        pileBufferStorageBufferInfo.range = sizeof(Pile) * imgw * imgh;

        VkDescriptorImageInfo imageInfo = { 0 };
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
        imageInfo.imageView = g_vupdt_renderer_ref->vulkan.core.context.targets[i].view;

        VkWriteDescriptorSet descriptorWrites[3] = { 0 };

        descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[0].dstSet = descriptors[1].sets[i];
        descriptorWrites[0].dstBinding = 0;
        descriptorWrites[0].dstArrayElement = 0;
        descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        descriptorWrites[0].descriptorCount = 1;
        descriptorWrites[0].pBufferInfo = &pileStorageBufferInfo;

        descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[1].dstSet = descriptors[1].sets[i];
        descriptorWrites[1].dstBinding = 1;
        descriptorWrites[1].dstArrayElement = 0;
        descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        descriptorWrites[1].descriptorCount = 1;
        descriptorWrites[1].pBufferInfo = &pileBufferStorageBufferInfo;

        descriptorWrites[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[2].dstSet = descriptors[1].sets[i];
        descriptorWrites[2].dstBinding = 2;
        descriptorWrites[2].dstArrayElement = 0;
        descriptorWrites[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        descriptorWrites[2].descriptorCount = 1;
        descriptorWrites[2].pImageInfo = &imageInfo;

        vkUpdateDescriptorSets(g_vupdt_renderer_ref->vulkan.core.general.interface, 3, descriptorWrites, 0, NULL);
    }
}

void VUPDT_UniformBuffers(UBOArray* ubos) {
    UniformBufferObject ubo = { 0 };
    ubo.width = g_vupdt_renderer_ref->dimensions.x;
    ubo.height = g_vupdt_renderer_ref->dimensions.y;
    memcpy(ubos->mapped[g_vupdt_renderer_ref->swapchain.index], &ubo, sizeof(UniformBufferObject));
}

void VUPDT_SetVulkanUpdateContext(Renderer* renderer) {
	g_vupdt_renderer_ref = renderer;
}

