#include "MemoryPool.h"
#include <BufferSystem.h>
#include <MemorySystem.h>

MemoryPool::MemoryPool()
{
}

MemoryPool::MemoryPool(uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool)
{
    m_isGpuBuffer = false;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = 0;
    m_memoryPoolDescriptorSetBinding = UINT32_MAX;
    m_memoryPoolHeader = MemoryPoolHeader
    {
        .ActiveCount = 0,
        .Capacity = initialCapacity,
        .SizeOfObject = objectSize,
        .IsSlotActive = Vector<byte>(initialCapacity, 0x00),
        .FreeIndices = {},
        .IsDirty = true
    };
    CreateMemoryPool(nullptr, 0);
}

MemoryPool::MemoryPool(void* initialData, uint32 objectCount, uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool)
{
    m_isGpuBuffer = false;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = 0;
    m_memoryPoolDescriptorSetBinding = UINT32_MAX;
    m_memoryPoolHeader = MemoryPoolHeader
    {
        .ActiveCount = 0,
        .Capacity = initialCapacity,
        .SizeOfObject = objectSize,
        .IsSlotActive = Vector<byte>(initialCapacity, 0x00),
        .FreeIndices = {},
        .IsDirty = true
    };
    CreateMemoryPool(initialData, objectCount);
}

MemoryPool::MemoryPool(uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool)
{
    m_isGpuBuffer = true;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = memoryPoolGpuHeaderSize;
    m_memoryPoolDescriptorSetBinding = UINT32_MAX;
    m_memoryPoolHeader = MemoryPoolHeader
    {
        .ActiveCount = 0,
        .Capacity = initialCapacity,
        .SizeOfObject = objectSize,
        .IsSlotActive = Vector<byte>(initialCapacity, 0x00),
        .FreeIndices = {},
        .IsDirty = true
    };
    CreateMemoryPool(nullptr, 0);
}

MemoryPool::MemoryPool(void* initialData, uint32 objectCount, uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize , bool compactMemoryPool)
{
    m_isGpuBuffer = true;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = memoryPoolGpuHeaderSize;
    m_memoryPoolDescriptorSetBinding = UINT32_MAX;
    m_memoryPoolHeader = MemoryPoolHeader
    {
        .ActiveCount = 0,
        .Capacity = initialCapacity,
        .SizeOfObject = objectSize,
        .IsSlotActive = Vector<byte>(initialCapacity, 0x00),
        .FreeIndices = {},
        .IsDirty = true
    };
    CreateMemoryPool(initialData, objectCount);
}

MemoryPool::MemoryPool(uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, uint32 descriptorSetBinding, VkDescriptorType memoryPoolType, bool compactMemoryPool)
{
    m_isGpuBuffer = true;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = memoryPoolGpuHeaderSize;
    m_memoryPoolDescriptorSetBinding = descriptorSetBinding;
    m_memoryPoolHeader = MemoryPoolHeader
    {
        .ActiveCount = 0,
        .Capacity = initialCapacity,
        .SizeOfObject = objectSize,
        .IsSlotActive = Vector<byte>(initialCapacity, 0x00),
        .FreeIndices = {},
        .IsDirty = true
    };
    m_memoryPoolGpuHeader = GpuMemoryPoolHeader
    {
        .FirstObjectOffset = m_memoryPoolGpuHeaderSize,
        .ObjectCount = 0,
        .ObjectSize = m_memoryPoolHeader.SizeOfObject
    };
    m_memoryPoolDescriptorSet = VulkanDescriptorSet
    {
        .Binding = descriptorSetBinding,
        .DescriptorType = memoryPoolType,
        .DescriptorCount = 1,
        .DescriptorPoolCount = m_memoryPoolHeader.Capacity,
        .StageFlags = VK_SHADER_STAGE_ALL,
        .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
        .pBindings = nullptr,
        .pImmutableSamplers = nullptr
    };
    CreateMemoryPool(nullptr, 0);
}

MemoryPool::MemoryPool(void* initialData, uint32 objectCount, uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, uint32 descriptorSetBinding, VkDescriptorType memoryPoolType, bool compactMemoryPool)
{
    m_isGpuBuffer = true;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = memoryPoolGpuHeaderSize;
    m_memoryPoolDescriptorSetBinding = descriptorSetBinding;
    m_memoryPoolHeader = MemoryPoolHeader
    {
        .ActiveCount = 0,
        .Capacity = initialCapacity,
        .SizeOfObject = objectSize,
        .IsSlotActive = Vector<byte>(initialCapacity, 0x00),
        .FreeIndices = {},
        .IsDirty = true
    };
    m_memoryPoolGpuHeader = GpuMemoryPoolHeader
    {
        .FirstObjectOffset = m_memoryPoolGpuHeaderSize,
        .ObjectCount = 0,
        .ObjectSize = m_memoryPoolHeader.SizeOfObject
    };
    m_memoryPoolDescriptorSet = VulkanDescriptorSet
    {
        .Binding = descriptorSetBinding,
        .DescriptorType = memoryPoolType,
        .DescriptorCount = 1,
        .DescriptorPoolCount = m_memoryPoolHeader.Capacity,
        .StageFlags = VK_SHADER_STAGE_ALL,
        .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
        .pBindings = nullptr,
        .pImmutableSamplers = nullptr
    };
    CreateMemoryPool(initialData, objectCount);
}

MemoryPool::~MemoryPool()
{
}

void MemoryPool::CreateMemoryPool(void* data, size_t count)
{
    m_memoryPoolTotalSize = m_memoryPoolGpuHeaderSize + (static_cast<size_t>(m_memoryPoolHeader.Capacity) * m_memoryPoolHeader.SizeOfObject);
    m_memoryPoolBufferIndex = bufferSystem.CreateDynamicBuffer(nullptr, m_memoryPoolTotalSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | 
                                                                                               VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | 
                                                                                               VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                                                                                               VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);

    VulkanBuffer& buffer = bufferSystem.FindVulkanBuffer(m_memoryPoolBufferIndex);
    m_mappedMemoryPoolBufferPtr = buffer.BufferMappedData();

    std::memset(m_mappedMemoryPoolBufferPtr, 0xFF, m_memoryPoolTotalSize);
    if (m_isGpuBuffer) memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, m_memoryPoolGpuHeaderSize);
    if (data && count > 0)
    {
        uint32 toCopy = static_cast<uint32>(std::min(count, static_cast<size_t>(m_memoryPoolHeader.Capacity)));
        size_t bytes = static_cast<size_t>(toCopy) * m_memoryPoolHeader.SizeOfObject;
        memcpy(static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize, data, bytes);

        m_memoryPoolHeader.ActiveCount = toCopy;
        for (uint32 x = 0; x < toCopy; ++x) m_memoryPoolHeader.IsSlotActive[x] = 1;

        if (m_isGpuBuffer)
        {
            m_memoryPoolGpuHeader.ObjectCount = toCopy;
            memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, m_memoryPoolGpuHeaderSize);
        }
    }
    FlushRange(0, m_isCompactMemoryPool ? m_memoryPoolGpuHeaderSize + m_memoryPoolHeader.SizeOfObject * m_memoryPoolHeader.ActiveCount : m_memoryPoolTotalSize);
}

void MemoryPool::ResizeMemoryPool(uint32 newCapacity)
{
    void* oldMapped = m_mappedMemoryPoolBufferPtr;
    uint32 oldBufferId = m_memoryPoolBufferIndex;
    UpdateMemoryPoolHeader(newCapacity);

    uint32 newBufferId = bufferSystem.CreateDynamicBuffer(nullptr, m_memoryPoolTotalSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT |
                                                                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                                                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                                                                                          VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
    VulkanBuffer& newBuf = bufferSystem.FindVulkanBuffer(newBufferId);
    m_mappedMemoryPoolBufferPtr = newBuf.BufferMappedData();

    std::memset(m_mappedMemoryPoolBufferPtr, 0xFF, m_memoryPoolTotalSize);
    memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, m_memoryPoolGpuHeaderSize);
    size_t bytesToCopy = static_cast<size_t>(m_memoryPoolHeader.ActiveCount) * m_memoryPoolHeader.SizeOfObject;
    if (bytesToCopy > 0 && oldMapped)
    {
        byte* dst = static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize;
        byte* src = static_cast<byte*>(oldMapped) + m_memoryPoolGpuHeaderSize;
        memcpy(dst, src, bytesToCopy);
    }

    FlushRange(0, m_isCompactMemoryPool ? m_memoryPoolHeader.SizeOfObject * m_memoryPoolHeader.ActiveCount : m_memoryPoolTotalSize);
    if (oldBufferId != UINT32_MAX) bufferSystem.DestroyBuffer(bufferSystem.FindVulkanBuffer(oldBufferId));

    m_memoryPoolBufferIndex = newBufferId;
    m_isDescriptorSetDirty = true;
    m_isGpuHeaderDirty = true;
}

void MemoryPool::RefreshGpuHeaderCounts()
{
    m_memoryPoolGpuHeader.ObjectCount = m_memoryPoolHeader.ActiveCount;
    m_isGpuHeaderDirty = true;
}

void MemoryPool::RebuildFreeIndices()
{
    m_memoryPoolHeader.FreeIndices.clear();
    for (uint32 x = 0; x < m_memoryPoolHeader.Capacity; ++x)
    {
        if (m_memoryPoolHeader.IsSlotActive[x] == 0) m_memoryPoolHeader.FreeIndices.push_back(x);
    }
}

void MemoryPool::FlushRange(VkDeviceSize startAddress, VkDeviceSize sizeOfFlush)
{
    if (sizeOfFlush == 0 || startAddress >= m_memoryPoolTotalSize) return;
    
    VulkanBuffer& buffer = bufferSystem.FindVulkanBuffer(m_memoryPoolBufferIndex);
    const VkDeviceSize atom = vulkan.Device().GetPhysicalDeviceProperties(vulkan.PhysicalDevice()).limits.nonCoherentAtomSize;

    VkDeviceSize end = std::min(startAddress + sizeOfFlush, m_memoryPoolTotalSize);
    VkDeviceSize alignedStart = startAddress & ~(atom - 1);
    VkDeviceSize alignedEnd = (end + atom - 1) & ~(atom - 1);
    alignedEnd = std::min(alignedEnd, (m_memoryPoolTotalSize + atom - 1) & ~(atom - 1));
    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), buffer.BufferAllocation(), alignedStart, alignedEnd - alignedStart);
}

uint32 MemoryPool::AllocateObject()
{
    if (!m_memoryPoolHeader.FreeIndices.empty())
    {
        uint32 index = m_memoryPoolHeader.FreeIndices.back();
        m_memoryPoolHeader.FreeIndices.pop_back();
        m_memoryPoolHeader.IsSlotActive[index] = 1;

        if (index + 1 > m_memoryPoolHeader.ActiveCount) m_memoryPoolHeader.ActiveCount = index + 1;
        m_memoryPoolHeader.IsDirty = true;
        m_isDescriptorSetDirty = true;
        RefreshGpuHeaderCounts();
        return index;
    }
    if (m_memoryPoolHeader.ActiveCount == m_memoryPoolHeader.Capacity) ResizeMemoryPool(std::max(m_memoryPoolHeader.Capacity * 2, 16u));

    uint32 index = m_memoryPoolHeader.ActiveCount++;
    m_memoryPoolHeader.IsSlotActive[index] = 0x01;
    m_memoryPoolHeader.IsDirty = true;
    m_isDescriptorSetDirty = true;
    RefreshGpuHeaderCounts();
    return index;
}

uint32 MemoryPool::AddTextureToMemoryPool(VulkanBoundDescriptorSet& descriptorSet, VulkanTexture& texture)
{
    TextureMetadataHeader textureMetaDataHeader = TextureMetadataHeader
    {
        .Width = static_cast<uint32>(texture.TextureSize().x),
        .Height = static_cast<uint32>(texture.TextureSize().y),
        .Depth = static_cast<uint32>(texture.TextureSize().z),
        .MipLevels = texture.MipMapLevels(),
        .LayerCount = texture.TextureArrayLayers(),
        .Format = (uint32)texture.TextureImageLayout(),
        .Type = static_cast<uint32>(texture.IsCubeMap() ? 1 : 0)
    };

    uint32 gpuTextureIndex = AllocateObject();
    if (gpuTextureIndex >= m_memoryPoolHeader.Capacity || gpuTextureIndex >= m_memoryPoolHeader.IsSlotActive.size() || !m_memoryPoolHeader.IsSlotActive[gpuTextureIndex]) throw std::runtime_error("Invalid texture metadata index");

    uint32 offset = m_memoryPoolGpuHeaderSize + (gpuTextureIndex * sizeof(TextureMetadataHeader));
    memcpy(static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + offset, static_cast<void*>(&textureMetaDataHeader), sizeof(TextureMetadataHeader));
    descriptorSet.UpdateTextureDescriptorSet(gpuTextureIndex, texture, m_memoryPoolDescriptorSet.Binding);
    return gpuTextureIndex;
}

void MemoryPool::UpdateMemoryPool(void* objectData, uint32 objectCount, VulkanBoundDescriptorSet& descriptorSet)
{
    if (!m_mappedMemoryPoolBufferPtr) return;

    objectCount = std::min(objectCount, m_memoryPoolHeader.Capacity);
    byte* dst = static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize;
    size_t bytesToCopy = static_cast<size_t>(objectCount) * m_memoryPoolHeader.SizeOfObject;
    std::memset(dst, 0x00, bytesToCopy);
    std::memcpy(dst, objectData, bytesToCopy);
    for (uint32 x = objectCount; x < m_memoryPoolHeader.Capacity; ++x)
    {
        m_memoryPoolHeader.IsSlotActive[x] = 0;
    }
    RebuildFreeIndices();

    m_memoryPoolGpuHeader.ObjectCount = objectCount;
    m_memoryPoolGpuHeader.ObjectSize = m_memoryPoolHeader.SizeOfObject;
    m_isGpuHeaderDirty = true;
    m_memoryPoolHeader.IsDirty = true;
    UpdateMemoryPool(descriptorSet);
}

void MemoryPool::UpdateMemoryPool(VulkanBoundDescriptorSet& descriptorSet)
{
    if (!m_mappedMemoryPoolBufferPtr) return;
    if (m_memoryPoolHeader.IsDirty || m_isGpuHeaderDirty)
    {
        if (m_isGpuBuffer && m_isGpuHeaderDirty)
        {
            memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, m_memoryPoolGpuHeaderSize);
            m_isGpuHeaderDirty = false;
        }
        VkDeviceSize flushSize = m_isCompactMemoryPool ? m_memoryPoolGpuHeaderSize + static_cast<VkDeviceSize>(m_memoryPoolHeader.ActiveCount) * m_memoryPoolHeader.SizeOfObject : m_memoryPoolTotalSize;
        FlushRange(0, flushSize);
        m_memoryPoolHeader.IsDirty = false;
    }

    //if (m_isGpuBuffer)
    //{
    //    descriptorSet.UpdateDataBufferDescriptorSet(m_memoryPoolBufferIndex, m_memoryPoolDescriptorSet.Binding);
    //    m_isDescriptorSetDirty = false;
    //}
}

void MemoryPool::UpdateMemoryPoolHeader(uint32 newCapacity)
{
    MemoryPoolHeader old = m_memoryPoolHeader;
    m_memoryPoolHeader = MemoryPoolHeader{
        .ActiveCount = std::min(old.ActiveCount, newCapacity),
        .Capacity = newCapacity,
        .SizeOfObject = old.SizeOfObject,
        .IsSlotActive = Vector<byte>(newCapacity, 0x00),
        .FreeIndices = {},
        .IsDirty = true
    };

    uint32 copyCount = std::min(old.ActiveCount, newCapacity);
    if (copyCount > 0 && !old.IsSlotActive.empty()) memcpy(m_memoryPoolHeader.IsSlotActive.data(), old.IsSlotActive.data(), copyCount);
    RebuildFreeIndices();

    m_memoryPoolTotalSize = m_memoryPoolGpuHeaderSize + static_cast<size_t>(newCapacity) * m_memoryPoolHeader.SizeOfObject;
    m_memoryPoolGpuHeader.ObjectCount = m_memoryPoolHeader.ActiveCount;
    m_memoryPoolGpuHeader.ObjectSize = m_memoryPoolHeader.SizeOfObject;
    m_isGpuHeaderDirty = true;
}

void* MemoryPool::UpdateMemoryPoolObject(uint32 index)
{
    if (index >= m_memoryPoolHeader.Capacity) throw std::out_of_range("MemoryPool index out of range");
    if (!m_memoryPoolHeader.IsSlotActive[index]) throw std::runtime_error("Trying to update inactive slot");

    m_memoryPoolHeader.IsDirty = true;
    return static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize + index * m_memoryPoolHeader.SizeOfObject;
}

void MemoryPool::SwapMemoryPoolElement(uint32 a, uint32 b)
{
    if (a == b) return;
    if (a >= m_memoryPoolHeader.Capacity || b >= m_memoryPoolHeader.Capacity) throw std::out_of_range("slot out of range");

    size_t size = m_memoryPoolHeader.SizeOfObject;
    byte* base = static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize;

    Vector<byte> temp(size);
    memcpy(temp.data(), base + b * size, size);
    memcpy(base + b * size, base + a * size, size);
    memcpy(base + a * size, temp.data(), size);

    std::swap(m_memoryPoolHeader.IsSlotActive[a], m_memoryPoolHeader.IsSlotActive[b]);

    RebuildFreeIndices();
    m_memoryPoolHeader.IsDirty = true;
}

void MemoryPool::FreeObject(uint32 index)
{
    if (index >= m_memoryPoolHeader.Capacity || !m_memoryPoolHeader.IsSlotActive[index]) return;

    m_memoryPoolHeader.IsSlotActive[index] = 0;
    m_memoryPoolHeader.FreeIndices.push_back(index);
    m_memoryPoolHeader.IsDirty = true;

    while (m_memoryPoolHeader.ActiveCount > 0 && m_memoryPoolHeader.IsSlotActive[m_memoryPoolHeader.ActiveCount - 1] == 0)
    {
        m_memoryPoolHeader.ActiveCount--;
    }
    RefreshGpuHeaderCounts();
}

void MemoryPool::Destroy()
{
    bufferSystem.DestroyBuffer(m_memoryPoolBufferIndex);
}

uint32 MemoryPool::FindMemoryPoolIndexByPtr(void* ptr)
{
    for (int x = 0; x < m_memoryPoolHeader.ActiveCount; x++)
    {
        uint32 offset = m_memoryPoolGpuHeaderSize + (x * m_memoryPoolHeader.SizeOfObject);
        void* objectPtr = reinterpret_cast<void*>(static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + offset);
        if (objectPtr == ptr) return x;
    }
    return UINT32_MAX;
}

VulkanDescriptorSet MemoryPool::MemoryPoolDescriptorSet()   const { return m_memoryPoolDescriptorSet; }
uint32              MemoryPool::ActiveCount()               const { return m_memoryPoolHeader.ActiveCount; }
uint32              MemoryPool::SizeOfObject()              const { return m_memoryPoolHeader.SizeOfObject; }
uint32              MemoryPool::SizeOfHeader()              const { return m_memoryPoolGpuHeaderSize; }
uint32              MemoryPool::Capacity()                  const { return m_memoryPoolHeader.Capacity; }
const void*         MemoryPool::RawMemoryPoolData()         const { return m_mappedMemoryPoolBufferPtr; }
const VulkanBuffer& MemoryPool::MemoryPoolBufferData()      const { return bufferSystem.FindVulkanBuffer(m_memoryPoolBufferIndex); }
const size_t        MemoryPool::MemoryPoolDataStartOffset() const { return m_memoryPoolGpuHeaderSize; }