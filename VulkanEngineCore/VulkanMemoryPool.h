//#pragma once
//#include "MemoryPool.h"
//
//struct VulkanMemoryPoolHeader
//{
//    uint64 FirstObjectOffset = sizeof(VulkanMemoryPoolHeader);
//    uint32 ObjectCount = 0;
//    uint32 ObjectSize = 0;
//};
//
//class VulkanMemoryPool
//{
//private:
//    MemoryPool                           m_memoryPool{};
//    VulkanDescriptorSet                  m_memoryPoolDescriptorSet{};
//    VulkanMemoryPoolHeader               m_memoryPoolGpuHeader{};
//    uint32                               m_memoryPoolHeaderSize = UINT32_MAX;
//    uint32                               m_memoryPoolBufferIndex = UINT32_MAX;
//	uint32                               m_memoryPoolDescriptorSetBinding = UINT32_MAX;
//    bool                                 m_isHeaderDirty = true;
//    bool                                 m_isDescriptorSetDirty = true;
//
//    void                                 RefreshVulkanHeaderCounts();
//    void                                 ResizeMemoryPool(uint32 newCapacity);
//    void                                 UpdateMemoryPoolHeader(uint32 newCapacity);
//public:
//    VulkanMemoryPool();
//    VulkanMemoryPool(uint32 sizeOfObject, uint32 initialCapacity, uint32 descriptorSetBinding, VkDescriptorType memoryPoolType);
//    VulkanMemoryPool(void* initialData, uint32 sizeOfObject, uint32 objectCount, uint32 initialCapacity, uint32 descriptorSetBinding, VkDescriptorType memoryPoolType);
//    ~VulkanMemoryPool();
//
//    template<typename T>
//    void CreateMemoryPool(Vector<T>& objectList, uint32 initialCapacity)
//    {
//        m_memoryPoolDescriptorSetBinding = descriptorSetBinding;
//        m_memoryPoolGpuHeader = VulkanMemoryPoolHeader
//        {
//            .FirstObjectOffset = sizeof(VulkanMemoryPoolHeader),
//            .ObjectCount = 0,
//            .ObjectSize = sizeOfObject
//        };
//
//        m_memoryPoolDescriptorSet = VulkanDescriptorSet
//        {
//            .Binding = descriptorSetBinding,
//            .DescriptorType = memoryPoolType,
//            .DescriptorCount = 1,
//            .DescriptorPoolCount = initialCapacity,
//            .StageFlags = VK_SHADER_STAGE_ALL,
//            .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
//            .pBindings = nullptr,
//            .pImmutableSamplers = nullptr
//        };
//
//        m_memoryPool = MemoryPool(initialData, sizeOfObject, objectCount, initialCapacity, sizeof(VulkanMemoryPoolHeader));
//        memcpy(m_memoryPool.m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(VulkanMemoryPoolHeader));
//        if (m_memoryPool.m_mappedMemoryPoolBufferPtr && objectCount > 0)
//        {
//            m_memoryPoolGpuHeader.ObjectCount = objectCount;
//            memcpy(m_memoryPool.m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(VulkanMemoryPoolHeader));
//        }
//    }
//
//    template<typename T>
//    uint32 Allocate()
//    {
//        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
//        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject && "Size mismatch");
//        return AllocateObject();
//    }
//
//    template<typename T>
//    T& UpdateMemoryPoolObject(uint32 index)
//    {
//        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
//        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject && "Size mismatch");
//        return *static_cast<T*>(UpdateMemoryPoolObject(index));
//    }
//
//    template<typename T>
//    void UpdateMemoryPoolObject(uint32 index, T& updateObject)
//    {
//        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
//        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject && "Size mismatch");
//        *static_cast<T*>(UpdateMemoryPoolObject(index)) = updateObject;
//    }
//
//    template<typename T>
//    Vector<T> ObjectList() const
//    {
//        static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
//        assert(sizeof(T) == m_memoryPoolHeader.SizeOfObject);
//
//        Vector<T> result(m_memoryPoolHeader.ActiveCount);
//        if (m_memoryPoolHeader.ActiveCount == 0) return result;
//
//        const byte* src = static_cast<const byte*>(m_mappedMemoryPoolBufferPtr) + sizeof(GpuMemoryPoolHeader);
//        std::memcpy(result.data(), src, m_memoryPoolHeader.ActiveCount * sizeof(T));
//        return result;
//    }
//
//    uint32              AllocateObject();
//    uint32              AddTextureToMemoryPool(VulkanBoundDescriptorSet& descriptorSet, VulkanTexture& texture);
//    void                UpdateMemoryPool(VulkanBoundDescriptorSet& descriptorSet);
//    void*               UpdateMemoryPoolObject(uint32 index);
//    void                SwapMemoryPoolElement(uint32 a, uint32 b);
//    void                FreeObject(uint32 index);
//    void                Destroy();
//
//    VulkanDescriptorSet MemoryPoolDescriptorSet() const;
//    uint32              ActiveCount() const;
//    uint32              Capacity() const;
//};
//
