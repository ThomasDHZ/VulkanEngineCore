#include "VulkanBuffer.h"
#include "BufferSystem.h"

VulkanBuffer::VulkanBuffer(VulkanBuffer&& other) noexcept
{
    *this = std::move(other);
}

VulkanBuffer& VulkanBuffer::operator=(VulkanBuffer&& other) noexcept
{
    if (this != &other)
    {
        Destroy();

        m_handle = other.m_handle;
        m_buffer = other.m_buffer;
        m_gpuMappedData = other.m_gpuMappedData;
        m_allocation = other.m_allocation;
        m_size = other.m_size;
        m_usage = other.m_usage;
        m_mappedData = other.m_mappedData;
        m_usingStagingBuffer = other.m_usingStagingBuffer;
        m_isPersistentlyMapped = other.m_isPersistentlyMapped;

        other.m_handle = {};
        other.m_buffer = VK_NULL_HANDLE;
        other.m_gpuMappedData = 0;
        other.m_allocation = VK_NULL_HANDLE;
        other.m_size = 0;
        other.m_usage = 0;
        other.m_mappedData = nullptr;
        other.m_usingStagingBuffer = false;
        other.m_isPersistentlyMapped = false;
    }
    return *this;
}

uint32 VulkanBuffer::CreateStaticBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags shaderUsageFlags, VkDeviceSize offset)
{
    if (bufferSystem.VmaAllocatorHandle() == VK_NULL_HANDLE)
    {
        std::cerr << "[VMA] Allocator is null! Cannot create static buffer." << std::endl;
        return 0;
    }
    if (size == 0) return 0;

    m_handle = bufferSystem.AllocateBufferId();
    m_size = size;
    m_usage = shaderUsageFlags;
    m_usingStagingBuffer = true;
    m_isPersistentlyMapped = false;

    VkBufferCreateInfo bufferInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = m_size,
        .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | shaderUsageFlags | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    VmaAllocationCreateInfo allocInfo = {
        .usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE
    };

    VkResult result = vmaCreateBuffer(bufferSystem.VmaAllocatorHandle(), &bufferInfo, &allocInfo, &m_buffer, &m_allocation, nullptr);
    if (result != VK_SUCCESS)
    {
        std::cerr << "[VMA] Failed to create static buffer. Error: " << result << std::endl;
        return 0;
    }

    if (srcData == nullptr) return m_handle.bufferId;

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VmaAllocation stagingAllocation = VK_NULL_HANDLE;
    CreateStagingBuffer(stagingBuffer, stagingAllocation, size, nullptr); 

    VmaAllocationInfo stagingInfo{};
    vmaGetAllocationInfo(bufferSystem.VmaAllocatorHandle(), stagingAllocation, &stagingInfo);

    void* mapped = stagingInfo.pMappedData;
    bool needUnmap = false;
    if (!mapped)
    {
        vmaMapMemory(bufferSystem.VmaAllocatorHandle(), stagingAllocation, &mapped);
        needUnmap = true;
    }

    memcpy(static_cast<char*>(mapped) + offset, srcData, size - offset);
    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), stagingAllocation, offset, size - offset);
    if (needUnmap) vmaUnmapMemory(bufferSystem.VmaAllocatorHandle(), stagingAllocation);

    bufferSystem.CopyBuffer(stagingBuffer, m_buffer, size - offset, shaderUsageFlags, offset);
    vmaDestroyBuffer(bufferSystem.VmaAllocatorHandle(), stagingBuffer, stagingAllocation);

    VkBufferDeviceAddressInfo addressInfo = VkBufferDeviceAddressInfo
    { 
       .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
       .pNext = nullptr,
       .buffer = m_buffer 
    };
    m_gpuMappedData = vkGetBufferDeviceAddress(vulkan.LogicalDevice(), &addressInfo);
    if (m_gpuMappedData == 0)
    {
        std::cerr << "[BDA] Failed to get buffer device address\n";
        return 0;
    }
    return m_handle.bufferId;
}

uint32 VulkanBuffer::CreateDynamicBuffer(const void* srcData, VkDeviceSize size, VkBufferUsageFlags usageFlags)
{
    if (bufferSystem.VmaAllocatorHandle() == VK_NULL_HANDLE)
    {
        std::cerr << "[VMA] Allocator is null! Cannot create dynamic buffer." << std::endl;
        return 0;
    }
    if (size == 0) return 0;

    m_handle = bufferSystem.AllocateBufferId();
    m_size = size;
    m_usage = usageFlags;
    m_usingStagingBuffer = false;
    m_isPersistentlyMapped = true;

    VkBufferCreateInfo bufferInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = m_size, 
        .usage = usageFlags | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    VmaAllocationCreateInfo allocInfo = {
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
        .preferredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    };

    VmaAllocationInfo allocOut{};
    VkResult result = vmaCreateBuffer(bufferSystem.VmaAllocatorHandle(), &bufferInfo, &allocInfo, &m_buffer, &m_allocation, &allocOut);
    if (result != VK_SUCCESS)
    {
        std::cerr << "[VMA] Failed to create dynamic buffer. Error: " << result << std::endl;
        return 0;
    }

    m_mappedData = allocOut.pMappedData;
    if (!m_mappedData)
    {
        result = vmaMapMemory(bufferSystem.VmaAllocatorHandle(), m_allocation, &m_mappedData);
        if (result != VK_SUCCESS)
        {
            std::cerr << "[VMA] Failed to map dynamic buffer." << std::endl;
            vmaDestroyBuffer(bufferSystem.VmaAllocatorHandle(), m_buffer, m_allocation);
            m_buffer = VK_NULL_HANDLE;
            m_allocation = VK_NULL_HANDLE;
            return 0;
        }
    }

    if (srcData)
    {
        memcpy(m_mappedData, srcData, size);
        vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), m_allocation, 0, size);
    }

    VkBufferDeviceAddressInfo addressInfo = VkBufferDeviceAddressInfo
    {
       .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
       .pNext = nullptr,
       .buffer = m_buffer
    };
    m_gpuMappedData = vkGetBufferDeviceAddress(vulkan.LogicalDevice(), &addressInfo);
    if (m_gpuMappedData == 0)
    {
        std::cerr << "[BDA] Failed to get buffer device address\n";
        return 0;
    }
    return m_handle.bufferId;
}

void VulkanBuffer::UpdateDynamicBuffer(const void* data, VkDeviceSize size, VkDeviceSize offset)
{
    if (!m_mappedData || !m_isPersistentlyMapped)
    {
        std::cerr << "UpdateDynamicBuffer called on non-mapped buffer (id=" << m_handle.bufferId << ")" << std::endl;
        return;
    }
    if (offset + size > m_size)
    {
        std::cerr << "UpdateDynamicBuffer out of bounds" << std::endl;
        return;
    }

    memcpy(static_cast<char*>(m_mappedData) + offset, data, size);
    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), m_allocation, offset, size);
}

void VulkanBuffer::CreateStagingBuffer(VkBuffer& outBuffer, VmaAllocation& outAllocation, VkDeviceSize size, const void* data)
{
    if (size == 0)
    {
        outBuffer = VK_NULL_HANDLE;
        outAllocation = VK_NULL_HANDLE;
        return;
    }

    VkBufferCreateInfo bufferInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size,
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    VmaAllocationCreateInfo allocInfo = {
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };

    VmaAllocationInfo allocResult{};
    VkResult result = vmaCreateBuffer(bufferSystem.VmaAllocatorHandle(), &bufferInfo, &allocInfo, &outBuffer, &outAllocation, &allocResult);
    if (result != VK_SUCCESS)
    {
        outBuffer = VK_NULL_HANDLE;
        outAllocation = VK_NULL_HANDLE;
        return;
    }

    if (data)
    {
        void* mapped = allocResult.pMappedData;
        bool needUnmap = false;
        if (!mapped)
        {
            vmaMapMemory(bufferSystem.VmaAllocatorHandle(), outAllocation, &mapped);
            needUnmap = true;
        }
        memcpy(mapped, data, size);
        vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), outAllocation, 0, size);
        if (needUnmap) vmaUnmapMemory(bufferSystem.VmaAllocatorHandle(), outAllocation);
    }
}

void VulkanBuffer::Destroy()
{
    if (m_buffer == VK_NULL_HANDLE) return;

    bufferSystem.FreeBufferId(m_handle.bufferId);

    if (m_allocation != VK_NULL_HANDLE)
    {
        vmaDestroyBuffer(bufferSystem.VmaAllocatorHandle(), m_buffer, m_allocation);
    }
    else
    {
        vkDestroyBuffer(vulkan.LogicalDevice(), m_buffer, nullptr);
    }

    m_buffer = VK_NULL_HANDLE;
    m_allocation = VK_NULL_HANDLE;
    m_mappedData = nullptr;
    m_gpuMappedData = 0;
    m_size = 0;
    m_usage = 0;
    m_isPersistentlyMapped = false;
    m_usingStagingBuffer = false;
    m_handle = {};
}