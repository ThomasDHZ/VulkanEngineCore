#pragma once
#include "DLL.h"
#include "Platform.h"
#include <VulkanPipelineLoader.h>
#include <VulkanTexture.h>
#include "VulkanBoundDescriptorSet.h"

struct GpuMemoryPoolHeader
{
    uint64 FirstObjectOffset = sizeof(GpuMemoryPoolHeader);
    uint32 ObjectCount = 0;
    uint32 ObjectSize = 0;
};

struct MemoryPoolBlock
{
    uint32 StartIndex = 0;
    uint32 Count      = 0;
};

typedef uint MemoryBlockIndex;
struct MemoryPoolHeader
{
    uint32                                          ActiveCount = 0;
    uint32                                          Capacity = 0;
    uint32                                          SizeOfObject = 0;
    Vector<byte>                                    IsSlotActive;   // 0 = inactive, 1 = active
    Vector<uint32>                                  FreeIndices;
    UnorderedMap<MemoryBlockIndex, MemoryPoolBlock> ConcurrentMemoryBlockList; 
    bool                                            IsDirty = true;
};

struct alignas(16) TextureMetadataHeader
{
    uint32 Width = 0;
    uint32 Height = 0;
    uint32 Depth = 0;
    uint32 MipLevels = 1;
    uint32 LayerCount = 1;  // 1 = 2D, 6 = Cubemap
    uint32 Format = 1;
    uint32 Type = 0;       // 0 = 2D, 1 = Cube
    uint32 ArrayIndex = 0; // Index into the correct sampler array
};

class CORE_DLL_EXPORT MemoryPool
{
private:
    GpuMemoryPoolHeader                  m_memoryPoolGpuHeader{};
    MemoryPoolHeader                     m_memoryPoolHeader{};
    size_t                               m_memoryPoolTotalSize = 0;
    size_t                               m_memoryPoolGpuHeaderSize = 0;
    uint32                               m_memoryPoolBufferIndex = UINT32_MAX;
    bool                                 m_isGpuUsedMemoryPoolBuffer = true;
    bool                                 m_isGpuHeaderDirty = true;
    bool                                 m_isGpuPtrDirty = true;
    bool                                 m_isCompactMemoryPool = false;
    bool                                 m_isUsingDataBlocks = false;

    void                                 CreateMemoryPool(void* data, size_t count);
    void                                 ResizeMemoryPool(uint32 newCapacity);
    void                                 RefreshGpuHeaderCounts();
    void                                 RebuildFreeIndices();
    void                                 FlushRange(VkDeviceSize startAddress, VkDeviceSize sizeOfFlush);
    uint32                               SearchFreeMemoryPoolBlock(uint32 memoryPoolObjectsRequested);

public:
    void*                                m_mappedMemoryPoolBufferPtr = nullptr;

    MemoryPool();
    MemoryPool(uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool);
    MemoryPool(void* initialData, uint32 objectCount, uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool);
    MemoryPool(uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool);
    MemoryPool(void* initialData, uint32 objectCount, uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool);
    ~MemoryPool();

    template<typename T>
    MemoryPool(Vector<T>& objectList, uint32 initialCapacity, uint32 descriptorSetBinding)
    {
        m_memoryPoolHeader = MemoryPoolHeader{
            .ActiveCount = 0,
            .Capacity = initialCapacity,
            .SizeOfObject = sizeof(T),
            .IsSlotActive = Vector<byte>(initialCapacity, 0x00),
            .FreeIndices = {},
            .IsDirty = true
        };
        CreateMemoryPool(objectList.data(), objectList.size());
    }

    template<typename T>
    uint32 Allocate()
    {
        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject && "Size mismatch");
        return AllocateObject();
    }

    template<typename T>
    void UpdateMemoryPool(Vector<T>& objectData, VulkanBoundDescriptorSet& descriptorSet)
    {
        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject && "Size mismatch");
        UpdateMemoryPool(objectData.data(), objectData.size(), descriptorSet);
    }

    template<typename T>
    T& UpdateMemoryPoolObject(uint32 index)
    {
        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject && "Size mismatch");
        return *static_cast<T*>(UpdateMemoryPoolObject(index));
    }

    template<typename T>
    void UpdateMemoryPoolObject(uint32 index, T& updateObject)
    {
        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject && "Size mismatch");
        *static_cast<T*>(UpdateMemoryPoolObject(index)) = updateObject;
    }


    template<typename T>
    Vector<T> ObjectList() const
    {
        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject);

        Vector<T> result(m_memoryPoolHeader.ActiveCount);
        if (m_memoryPoolHeader.ActiveCount == 0) return result;

        const byte* src = static_cast<const byte*>(m_mappedMemoryPoolBufferPtr) + m_memoryPoolGpuHeaderSize;
        std::memcpy(result.data(), src, m_memoryPoolHeader.ActiveCount * sizeof(T));
        return result;
    }

    uint32                               AllocateObject();
    uint32                               AllocateObject(const void* object, size_t sizeOfObject);
    uint32                               AllocateObjectBlock(const void* objectData, size_t sizeOfObject, uint32 allocateCount);
    uint32                               AllocateRange(uint32 allocateCount);
    void                                 UpdateMemoryPoolHeader(uint32 newCapacity);
    uint32                               FindMemoryPoolIndexByPtr(void* ptr);
    void                                 UpdateMemoryPool(VulkanBoundDescriptorSet& descriptorSet);
    void                                 UpdateMemoryPool(void* objectData, uint32 objectCount, VulkanBoundDescriptorSet& descriptorSet);
    void*                                UpdateMemoryPoolObject(uint32 index); 
    void                                 UpdateMemoryPoolObjectRange(uint32 startIndex, uint32 count, const void* objectData);
    void                                 SwapMemoryPoolElement(uint32 a, uint32 b);
    void                                 FreeObject(uint32 index);
    void                                 Destroy();
    uint32                               ActiveCount()                          const;
    uint32                               SizeOfObject()                         const;
    uint32                               SizeOfHeader()                         const;
    uint32                               Capacity()                             const;
    void*                                GetMemoryPoolListPtr(uint32 startIndex, uint32 objectCount);
    void*                                RawMemoryPoolData(size_t& returnCount);
    [[nodiscard]] const VulkanBuffer&    MemoryPoolBufferData()                 const;
    [[nodiscard]] const size_t           MemoryPoolDataStartOffset()            const;
};