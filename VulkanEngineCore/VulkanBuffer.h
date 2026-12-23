#pragma once
#include "DLL.h"
#include <Platform.h>
#include "VmaConfig.h"
#include "vk_mem_alloc.h"

struct BufferHandle
{
    uint32 bufferId = 0;
    uint32 generation = 0;
};

inline bool operator==(const BufferHandle& lhs, const BufferHandle& rhs)
{
    return lhs.bufferId == rhs.bufferId && lhs.generation == rhs.generation;
}

inline bool operator!=(const BufferHandle& lhs, const BufferHandle& rhs)
{
    return !(lhs == rhs);
}

namespace std
{
    template<>
    struct hash<BufferHandle>
    {
        size_t operator()(const BufferHandle& h) const noexcept
        {
            return (size_t)h.bufferId ^ ((size_t)h.generation << 32);
        }
    };
}

class VulkanBuffer
{
private:
    BufferHandle        m_handle{};
    VkBuffer            m_buffer = VK_NULL_HANDLE;
    VkDeviceAddress     m_gpuMappedData = 0;
    void*               m_mappedData = nullptr;
    VmaAllocation       m_allocation = VK_NULL_HANDLE;
    VkDeviceSize        m_size = 0;
    VkBufferUsageFlags  m_usage = 0;

    bool                m_usingStagingBuffer = false;
    bool                m_isPersistentlyMapped = false;
    bool                m_isGpuBufferDataDirty = false;

public:
    VulkanBuffer() = default;
    ~VulkanBuffer() = default;

    VulkanBuffer(const VulkanBuffer&) = delete;
    VulkanBuffer& operator=(const VulkanBuffer&) = delete;
    VulkanBuffer(VulkanBuffer&& other) noexcept;
    VulkanBuffer& operator=(VulkanBuffer&& other) noexcept;

    void   CreateStagingBuffer(VkBuffer& outBuffer, VmaAllocation& outAllocation, VkDeviceSize size, const void* data);
    uint32 CreateStaticBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags shaderUsageFlags, VkDeviceSize offset = 0);
    uint32 CreateDynamicBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags usageFlags);
    void   UpdateDynamicBuffer(const void* data, VkDeviceSize size, VkDeviceSize offset = 0);
    void   Destroy();

    [[nodiscard]] BufferHandle        Handle() const noexcept { return m_handle; }
    [[nodiscard]] VkBuffer            Buffer() const noexcept { return m_buffer; }
    [[nodiscard]] VkDeviceAddress     GpuBufferPtr() const noexcept { return m_gpuMappedData; }
    [[nodiscard]] VmaAllocation       BufferAllocation() const noexcept { return m_allocation; }
    [[nodiscard]] VkDeviceSize        BufferSize() const noexcept { return m_size; }
    [[nodiscard]] VkBufferUsageFlags  BufferUsage() const noexcept { return m_usage; }
    [[nodiscard]] void*               BufferMappedData() const noexcept { return m_mappedData; }

    [[nodiscard]] bool                IsValid() const noexcept { return m_buffer != VK_NULL_HANDLE; }
    [[nodiscard]] bool                IsPersistentlyMapped() const noexcept { return m_isPersistentlyMapped && m_mappedData != nullptr; }
};