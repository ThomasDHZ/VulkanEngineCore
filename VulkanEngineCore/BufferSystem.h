#pragma once
#include "DLL.h"
#include <Platform.h>
#include <VulkanSystem.h>
#include "VulkanBuffer.h"
#include "VmaConfig.h"
#include "vk_mem_alloc.h"

class BufferSystem
{
    friend class VulkanBuffer;
public:
    static BufferSystem& Get();
private:
    BufferSystem() = default;
    ~BufferSystem() = default;
    BufferSystem(const BufferSystem&) = delete;
    BufferSystem& operator=(const BufferSystem&) = delete;

private:
    uint32                                            m_nextId = 1;
    Vector<uint32>                                    m_freeList;
    Vector<uint32>                                    m_generations;
    VmaAllocator                                      m_vmaAllocator = VK_NULL_HANDLE;
    UnorderedMap<uint32, VulkanBuffer>                m_vulkanBufferMap;

    BufferHandle                                      AllocateBufferId();
    void                                              FreeBufferId(uint32 id);

public:

    template <typename T>
    uint32 CreateVulkanBuffer(T& bufferData, VkBufferUsageFlags shaderUsageFlags, bool usingStagingBuffer)
    {
        if (usingStagingBuffer) return CreateStaticBuffer(&bufferData, sizeof(T), shaderUsageFlags);
        else                    return CreateDynamicBuffer(&bufferData, sizeof(T), shaderUsageFlags);
    }

    template <typename T>
    uint32 CreateVulkanBuffer(Vector<T>& bufferData, VkBufferUsageFlags shaderUsageFlags, bool usingStagingBuffer)
    {
        VkDeviceSize bufferSize = bufferData.empty() ? sizeof(T) * 64 : sizeof(T) * bufferData.size();
        if (usingStagingBuffer) return CreateStaticBuffer(bufferData.data(), bufferSize, shaderUsageFlags);
        else                    return CreateDynamicBuffer(bufferData.data(), bufferSize, shaderUsageFlags);
    }

    template <typename T>
    void UpdateBufferMemory(uint32 bufferId, T& bufferData)
    {
        auto& buf = FindVulkanBuffer(bufferId);
        buf.UpdateDynamicBuffer(&bufferData, sizeof(T));
    }

    template <typename T>
    void UpdateBufferMemory(uint32 bufferId, Vector<T>& bufferData)
    {
        auto& buf = FindVulkanBuffer(bufferId);
        buf.UpdateDynamicBuffer(bufferData.data(), sizeof(T) * bufferData.size());
    }

    CORE_DLL_EXPORT void                                                    SetUpVmaAllocation();
    CORE_DLL_EXPORT VulkanBuffer                                            CreateStagingBuffer(VkBuffer& outBuffer, VmaAllocation& outAllocation, VkDeviceSize size, const void* data);
    CORE_DLL_EXPORT uint32                                                  CreateStaticBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags shaderUsageFlags, VkDeviceSize offset = 0);
    CORE_DLL_EXPORT uint32                                                  CreateDynamicBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags usageFlags);
    CORE_DLL_EXPORT void                                                    CopyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size, VkBufferUsageFlags usageFlags, VkDeviceSize offset = 0);
    CORE_DLL_EXPORT void                                                    DestroyBuffer(uint32 bufferId);
    CORE_DLL_EXPORT void                                                    DestroyBuffer(VulkanBuffer& vulkanBuffer);
    CORE_DLL_EXPORT VulkanBuffer& FindVulkanBuffer(uint32 bufferId);

    CORE_DLL_EXPORT [[nodiscard]] VmaAllocator                              VmaAllocatorHandle() const;
    CORE_DLL_EXPORT [[nodiscard]] const UnorderedMap<uint32, VulkanBuffer>& VulkanBufferMap() const;
};
CORE_DLL_EXPORT extern BufferSystem& bufferSystem;
inline BufferSystem& BufferSystem::Get()
{
    static BufferSystem instance;
    return instance;
}
