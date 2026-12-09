#include "MemoryPool.h"
#include <BufferSystem.h>
#include <MemorySystem.h>

MemoryPool::MemoryPool()
{
}

MemoryPool::MemoryPool(uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool)
{
    m_isCompactMemoryPool = compactMemoryPool;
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
    m_isCompactMemoryPool = compactMemoryPool;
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
    m_isGpuUsedMemoryPoolBuffer = true;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = memoryPoolGpuHeaderSize;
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
    m_isGpuUsedMemoryPoolBuffer = true;
    m_isCompactMemoryPool = compactMemoryPool;
    m_memoryPoolGpuHeaderSize = memoryPoolGpuHeaderSize;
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

    #ifndef NDEBUG
    std::memset(m_mappedMemoryPoolBufferPtr, 0xFF, m_memoryPoolTotalSize); 
    #else
    std::memset(m_mappedMemoryPoolBufferPtr, 0x00, m_memoryPoolTotalSize);
    #endif
    if (m_isGpuUsedMemoryPoolBuffer) memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, m_memoryPoolGpuHeaderSize);
    if (data && count > 0)
    {
        uint32 toCopy = static_cast<uint32>(std::min(count, static_cast<size_t>(m_memoryPoolHeader.Capacity)));
        size_t bytes = static_cast<size_t>(toCopy) * m_memoryPoolHeader.SizeOfObject;
        memcpy(static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize, data, bytes);

        m_memoryPoolHeader.ActiveCount = toCopy;
        for (uint32 x = 0; x < toCopy; ++x) m_memoryPoolHeader.IsSlotActive[x] = 1;

        if (m_isGpuUsedMemoryPoolBuffer)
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

    #ifndef NDEBUG
        std::memset(m_mappedMemoryPoolBufferPtr, 0xFF, m_memoryPoolTotalSize);
    #else
        std::memset(m_mappedMemoryPoolBufferPtr, 0x00, m_memoryPoolTotalSize);
    #endif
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

uint32 MemoryPool::SearchFreeMemoryPoolBlock(uint32 memoryPoolObjectsRequested)
{
    uint32 freeSlots = 0;
    for (uint32 x = 0; x < m_memoryPoolHeader.Capacity; ++x)
    {
        if (!m_memoryPoolHeader.IsSlotActive[x])
        {
            if (++freeSlots == memoryPoolObjectsRequested) return x - memoryPoolObjectsRequested + 1;
        }
        else freeSlots = 0;
    }
    return UINT32_MAX;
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
        RefreshGpuHeaderCounts();
        return index;
    }
    if (m_memoryPoolHeader.ActiveCount == m_memoryPoolHeader.Capacity) ResizeMemoryPool(std::max(m_memoryPoolHeader.Capacity * 2, 16u));

    uint32 index = m_memoryPoolHeader.ActiveCount++;
    m_memoryPoolHeader.IsSlotActive[index] = 0x01;
    m_memoryPoolHeader.IsDirty = true;
    RefreshGpuHeaderCounts();
    return index;
}

uint32 MemoryPool::AllocateObject(const void* objectData, size_t sizeOfObject)
{
    uint32 memoryPoolIndex = AllocateObject();
    void* objPtr = UpdateMemoryPoolObject(memoryPoolIndex);
    memcpy(objPtr, objectData, sizeOfObject);
    return memoryPoolIndex;
}

uint32 MemoryPool::AllocateObjectBlock(const void* objectData, size_t sizeOfObject, uint32 allocateCount)
{
    uint32 startIndex = AllocateRange(allocateCount);
    void* objStartPtr = UpdateMemoryPoolObject(startIndex);
    memcpy(objStartPtr, objectData, allocateCount * sizeOfObject);
    if (m_isGpuUsedMemoryPoolBuffer)
    {
        memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, m_memoryPoolGpuHeaderSize);
        m_isGpuHeaderDirty = false;
    }
    VkDeviceSize flushSize = m_isCompactMemoryPool ? m_memoryPoolGpuHeaderSize + static_cast<VkDeviceSize>(m_memoryPoolHeader.ActiveCount) * m_memoryPoolHeader.SizeOfObject : m_memoryPoolTotalSize;
    FlushRange(0, flushSize);

    if (allocateCount == 768)
    {
        VulkanBuffer& buffer = bufferSystem.FindVulkanBuffer(m_memoryPoolBufferIndex);
        vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(),
            buffer.BufferAllocation(),
            m_memoryPoolGpuHeaderSize + 7168 * sizeOfObject,
            allocateCount * sizeOfObject);
    }

    this->FlushRange(0, this->Capacity() * sizeof(uint32)); // or whatever your flush API is
    return startIndex;
}

uint32 MemoryPool::AllocateRange(uint32 allocateCount)
{
    uint32 startIndex = SearchFreeMemoryPoolBlock(allocateCount);
    //while (startIndex == UINT32_MAX)
    //{
    //    if (m_memoryPoolHeader.ActiveCount <= m_memoryPoolHeader.Capacity)
    //    {
    //        ResizeMemoryPool(std::max(m_memoryPoolHeader.Capacity * 2, 16u));
    //    }
    //    else
    //    {
    //        startIndex = SearchFreeMemoryPoolBlock(allocateCount);
    //    }
    //}

    m_memoryPoolHeader.FreeIndices.erase(
        std::remove_if(m_memoryPoolHeader.FreeIndices.begin(), m_memoryPoolHeader.FreeIndices.end(),
            [startIndex, allocateCount](uint32 index)
            {
                return index >= startIndex && index < startIndex + allocateCount;
            }),
        m_memoryPoolHeader.FreeIndices.end());

    std::memset(static_cast<void*>(&m_memoryPoolHeader.IsSlotActive[startIndex]), 0x01, allocateCount);
    if (startIndex + allocateCount > m_memoryPoolHeader.ActiveCount)
    {
        m_memoryPoolHeader.ActiveCount = startIndex + allocateCount;
    }
    m_memoryPoolHeader.ConcurrentMemoryBlockList[startIndex] = MemoryPoolBlock
    {
        .StartIndex = startIndex,
        .Count = allocateCount
    };

    m_memoryPoolHeader.IsDirty = true;
    RefreshGpuHeaderCounts();
    return startIndex;
}

void MemoryPool::UpdateMemoryPool(void* objectData, uint32 objectCount, VulkanBoundDescriptorSet& descriptorSet)
{
    if (!m_mappedMemoryPoolBufferPtr) return;

    objectCount = std::min(objectCount, m_memoryPoolHeader.Capacity);
    byte* dst = static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize;
    size_t bytesToCopy = static_cast<size_t>(objectCount) * m_memoryPoolHeader.SizeOfObject;
    #ifndef NDEBUG
        std::memset(dst, 0xFF, bytesToCopy);
    #else
        std::memset(dst, 0x00, bytesToCopy);
    #endif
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
  /*  if (m_memoryPoolHeader.IsDirty || m_isGpuHeaderDirty)
    {*/
        if (m_isGpuUsedMemoryPoolBuffer && m_isGpuHeaderDirty)
        {
            memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, m_memoryPoolGpuHeaderSize);
            m_isGpuHeaderDirty = false;
        }
        VkDeviceSize flushSize = m_isCompactMemoryPool ? m_memoryPoolGpuHeaderSize + static_cast<VkDeviceSize>(m_memoryPoolHeader.ActiveCount) * m_memoryPoolHeader.SizeOfObject : m_memoryPoolTotalSize;
        FlushRange(0, flushSize);
        m_memoryPoolHeader.IsDirty = false;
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

void MemoryPool::UpdateMemoryPoolObjectRange(uint32 startIndex, uint32 count, const void* objectData)
{
    if (count == 0 || !objectData) return;
    for (uint32 x = 0; x < count; ++x)
    {
        uint32 idx = startIndex + x;
        if (idx >= m_memoryPoolHeader.Capacity || !m_memoryPoolHeader.IsSlotActive[idx])
        {
            while (m_memoryPoolHeader.ActiveCount <= idx) AllocateObject();
        }
    }

    void* dst = static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize + startIndex * m_memoryPoolHeader.SizeOfObject;
    memcpy(dst, objectData, count * m_memoryPoolHeader.SizeOfObject);
    m_memoryPoolHeader.IsDirty = true;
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

uint32              MemoryPool::ActiveCount()               const { return m_memoryPoolHeader.ActiveCount; }
uint32              MemoryPool::SizeOfObject()              const { return m_memoryPoolHeader.SizeOfObject; }
uint32              MemoryPool::SizeOfHeader()              const { return m_memoryPoolGpuHeaderSize; }
uint32              MemoryPool::Capacity()                  const { return m_memoryPoolHeader.Capacity; }
const void*         MemoryPool::RawMemoryPoolData()         const { return m_mappedMemoryPoolBufferPtr; }
const VulkanBuffer& MemoryPool::MemoryPoolBufferData()      const { return bufferSystem.FindVulkanBuffer(m_memoryPoolBufferIndex); }
const size_t        MemoryPool::MemoryPoolDataStartOffset() const { return m_memoryPoolGpuHeaderSize; }