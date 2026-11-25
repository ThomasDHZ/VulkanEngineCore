#include "BufferSystem.h"
#include <VulkanSystem.h>
#include <iostream>

BufferSystem& bufferSystem = BufferSystem::Get();

BufferHandle BufferSystem::AllocateBufferId()
{
    BufferHandle handle;
    if (!m_freeList.empty())
    {
        handle.bufferId = m_freeList.back();
        m_freeList.pop_back();
        handle.generation = ++m_generations[handle.bufferId];
    }
    else
    {
        handle.bufferId = m_nextId++;
        if (handle.bufferId >= m_generations.size())
            m_generations.resize(handle.bufferId + 64, 0);
        handle.generation = ++m_generations[handle.bufferId];
    }
    return handle;
}

void BufferSystem::SetUpVmaAllocation()
{
    VmaVulkanFunctions vulkanFunctions = {
      .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
      .vkGetDeviceProcAddr = vkGetDeviceProcAddr
    };

    VmaAllocatorCreateInfo allocatorCreateInfo = {
        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        .physicalDevice = vulkan.PhysicalDevice(),
        .device = vulkan.LogicalDevice(),
        .preferredLargeHeapBlockSize = 64ull << 20,   // 64 MB
        .pVulkanFunctions = &vulkanFunctions,
        .instance = vulkan.InstanceHandle(),
        .vulkanApiVersion = vulkan.ApiVersion(),
    };

    VkResult result = vmaCreateAllocator(&allocatorCreateInfo, &m_vmaAllocator);
    if (result != VK_SUCCESS)
    {
        std::cerr << "Failed to create VMA allocator: " << result << std::endl;
    }
}

void BufferSystem::FreeBufferId(uint32 bufferId)
{
    if (bufferId > 0 && bufferId < m_generations.size())
    {
        m_freeList.push_back(bufferId);
        m_generations[bufferId]++;
    }
}

VulkanBuffer BufferSystem::CreateStagingBuffer(VkBuffer& outBuffer, VmaAllocation& outAllocation, VkDeviceSize size, const void* data)
{
    VulkanBuffer vulkanBuffer;
    vulkanBuffer.CreateStagingBuffer(outBuffer, outAllocation, size, data);
    return vulkanBuffer;
}

uint32 BufferSystem::CreateStaticBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags shaderUsageFlags, VkDeviceSize offset)
{
    VulkanBuffer vulkanBuffer;
    uint32 bufferId = vulkanBuffer.CreateStaticBuffer(srcData, size, shaderUsageFlags, offset);
    if (bufferId != 0)
        m_vulkanBufferMap[bufferId] = std::move(vulkanBuffer);
    return bufferId;
}

uint32 BufferSystem::CreateDynamicBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags usageFlags)
{
    VulkanBuffer vulkanBuffer;
    uint32 bufferId = vulkanBuffer.CreateDynamicBuffer(srcData, size, usageFlags);
    if (bufferId != 0)
        m_vulkanBufferMap[bufferId] = std::move(vulkanBuffer);
    return bufferId;
}

void BufferSystem::CopyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size, VkBufferUsageFlags usageFlags, VkDeviceSize offset)
{
    VkCommandBuffer cmd = vulkan.CommandBuffer().BeginSingleUseCommand();
    VkBufferCopy copyRegion = {
        .srcOffset = offset,
        .dstOffset = offset,
        .size = size
    };
    vkCmdCopyBuffer(cmd, srcBuffer, dstBuffer, 1, &copyRegion);

    VkBufferMemoryBarrier barrier = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT | VK_ACCESS_UNIFORM_READ_BIT | VK_ACCESS_SHADER_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = dstBuffer,
        .offset = offset,
        .size = size
    };
    vkCmdPipelineBarrier(cmd,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_VERTEX_INPUT_BIT | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
        0, 0, nullptr, 1, &barrier, 0, nullptr);

    vulkan.CommandBuffer().EndSingleUseCommand(cmd);
}

void BufferSystem::DestroyBuffer(uint32 bufferId)
{
    auto it = m_vulkanBufferMap.find(bufferId);
    if (it == m_vulkanBufferMap.end()) return;
    it->second.Destroy();
    m_vulkanBufferMap.erase(it);
}

void BufferSystem::DestroyBuffer(VulkanBuffer& vulkanBuffer)
{
    uint32 id = vulkanBuffer.Handle().bufferId;
    vulkanBuffer.Destroy();
    m_vulkanBufferMap.erase(id);
}

VulkanBuffer& BufferSystem::FindVulkanBuffer(uint32 bufferId)
{
    auto it = m_vulkanBufferMap.find(bufferId);
    if (it == m_vulkanBufferMap.end())
    {
        std::cerr << "Error: Buffer ID " << bufferId << " not found!" << std::endl;
        static VulkanBuffer empty{};
        return empty;
    }
    return it->second;
}

VmaAllocator                              BufferSystem::VmaAllocatorHandle()  const { return m_vmaAllocator; }
const UnorderedMap<uint32, VulkanBuffer>& BufferSystem::VulkanBufferMap()     const { return m_vulkanBufferMap; }