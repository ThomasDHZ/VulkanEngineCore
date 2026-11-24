//#include "VulkanMemoryPool.h"
//
//
//VulkanMemoryPool::VulkanMemoryPool()
//{
//}
//
//VulkanMemoryPool::VulkanMemoryPool(uint32 sizeOfObject, uint32 initialCapacity, uint32 descriptorSetBinding, VkDescriptorType memoryPoolType)
//{
//    m_memoryPoolDescriptorSetBinding = descriptorSetBinding;
//    m_memoryPoolGpuHeader = VulkanMemoryPoolHeader
//    {
//        .FirstObjectOffset = sizeof(VulkanMemoryPoolHeader),
//        .ObjectCount = 0,
//        .ObjectSize = sizeOfObject
//    };
//
//    m_memoryPoolDescriptorSet = VulkanDescriptorSet
//    {
//        .Binding = descriptorSetBinding,
//        .DescriptorType = memoryPoolType,
//        .DescriptorCount = 1,
//        .DescriptorPoolCount = initialCapacity,
//        .StageFlags = VK_SHADER_STAGE_ALL,
//        .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
//        .pBindings = nullptr,
//        .pImmutableSamplers = nullptr
//    };
//
//    m_memoryPool = MemoryPool(nullptr, sizeOfObject, 0, initialCapacity, sizeof(VulkanMemoryPoolHeader));
//    memcpy(m_memoryPool.m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(VulkanMemoryPoolHeader));
//
//    VulkanBuffer buffer = bufferSystem.FindVulkanBuffer(m_memoryPool.m_memoryPoolBufferIndex);
//    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), buffer.BufferAllocation(), 0, m_memoryPool.m_memoryPoolTotalSize);
//}
//
//VulkanMemoryPool::VulkanMemoryPool(void* initialData, uint32 sizeOfObject, uint32 objectCount, uint32 initialCapacity, uint32 descriptorSetBinding, VkDescriptorType memoryPoolType)
//{
//    m_memoryPoolDescriptorSetBinding = descriptorSetBinding;
//    m_memoryPoolGpuHeader = VulkanMemoryPoolHeader
//    {
//        .FirstObjectOffset = sizeof(VulkanMemoryPoolHeader),
//        .ObjectCount = 0,
//        .ObjectSize = sizeOfObject
//    };
//
//    m_memoryPoolDescriptorSet = VulkanDescriptorSet
//    {
//        .Binding = descriptorSetBinding,
//        .DescriptorType = memoryPoolType,
//        .DescriptorCount = 1,
//        .DescriptorPoolCount = initialCapacity,
//        .StageFlags = VK_SHADER_STAGE_ALL,
//        .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
//        .pBindings = nullptr,
//        .pImmutableSamplers = nullptr
//    };
//
//    m_memoryPool = MemoryPool(initialData, sizeOfObject, objectCount, initialCapacity, sizeof(VulkanMemoryPoolHeader));
//    memcpy(m_memoryPool.m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(VulkanMemoryPoolHeader));
//    if (m_memoryPool.m_mappedMemoryPoolBufferPtr && objectCount > 0)
//    {
//        m_memoryPoolGpuHeader.ObjectCount = objectCount;
//        memcpy(m_memoryPool.m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(VulkanMemoryPoolHeader));
//    }
//    VulkanBuffer buffer = bufferSystem.FindVulkanBuffer(m_memoryPool.m_memoryPoolBufferIndex);
//    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), buffer.BufferAllocation(), 0, m_memoryPool.m_memoryPoolTotalSize);
//}
//
//VulkanMemoryPool::~VulkanMemoryPool()
//{
//}
//
//void VulkanMemoryPool::RefreshVulkanHeaderCounts()
//{
//    m_memoryPoolGpuHeader.ObjectCount = m_memoryPool.m_memoryPoolHeader.ActiveCount;
//    m_isHeaderDirty = true;
//}
//
//void VulkanMemoryPool::ResizeMemoryPool(uint32 newCapacity)
//{
//    std::memset(m_mappedMemoryPoolBufferPtr, 0x00, m_memoryPoolTotalSize);
//    memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(GpuMemoryPoolHeader));
//
//    size_t bytesToCopy = static_cast<size_t>(m_memoryPoolHeader.ActiveCount) * m_memoryPoolHeader.SizeOfObject;
//    if (bytesToCopy > 0 && oldMapped)
//    {
//        byte* dst = static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + sizeof(GpuMemoryPoolHeader);
//        byte* src = static_cast<byte*>(oldMapped) + sizeof(GpuMemoryPoolHeader);
//        memcpy(dst, src, bytesToCopy);
//    }
//
//    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), newBuf.BufferAllocation(), 0, m_memoryPoolTotalSize);
//
//    //void* oldMapped = m_mappedMemoryPoolBufferPtr;
//    //uint32 oldBufferId = m_memoryPoolBufferIndex;
//    //UpdateMemoryPoolHeader(newCapacity);
//
//    //uint32 newBufferId = bufferSystem.CreateDynamicBuffer(nullptr, m_memoryPoolTotalSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
//    //VulkanBuffer& newBuf = bufferSystem.FindVulkanBuffer(newBufferId);
//    //m_mappedMemoryPoolBufferPtr = newBuf.BufferMappedData();
//
//    //std::memset(m_mappedMemoryPoolBufferPtr, 0x00, m_memoryPoolTotalSize);
//    //memcpy(m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(GpuMemoryPoolHeader));
//
//    //size_t bytesToCopy = static_cast<size_t>(m_memoryPoolHeader.ActiveCount) * m_memoryPoolHeader.SizeOfObject;
//    //if (bytesToCopy > 0 && oldMapped)
//    //{
//    //    byte* dst = static_cast<byte*>(m_mappedMemoryPoolBufferPtr) + sizeof(GpuMemoryPoolHeader);
//    //    byte* src = static_cast<byte*>(oldMapped) + sizeof(GpuMemoryPoolHeader);
//    //    memcpy(dst, src, bytesToCopy);
//    //}
//
//    //vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), newBuf.BufferAllocation(), 0, m_memoryPoolTotalSize);
//    //if (oldBufferId != UINT32_MAX) bufferSystem.DestroyBuffer(bufferSystem.FindVulkanBuffer(oldBufferId));
//
//    //m_memoryPoolBufferIndex = newBufferId;
//    //m_isDescriptorSetDirty = true;
//    //m_isHeaderDirty = true;
//}
//
//
//uint32 VulkanMemoryPool::AllocateObject()
//{
//    uint32 objectIndex = m_memoryPool.AllocateObject();
//    RefreshVulkanHeaderCounts();
//    return objectIndex;
//}
//
//uint32 VulkanMemoryPool::AddTextureToMemoryPool(VulkanBoundDescriptorSet& descriptorSet, VulkanTexture& texture)
//{
//    TextureMetadataHeader textureMetaDataHeader = TextureMetadataHeader
//    {
//        .Width = static_cast<uint32>(texture.TextureSize().x),
//        .Height = static_cast<uint32>(texture.TextureSize().y),
//        .Depth = static_cast<uint32>(texture.TextureSize().z),
//        .MipLevels = texture.MipMapLevels(),
//        .LayerCount = texture.TextureArrayLayers(),
//        .Format = (uint32)texture.TextureImageLayout(),
//        .Type = static_cast<uint32>(texture.IsCubeMap() ? 1 : 0)
//    };
//
//    uint32 gpuTextureIndex = AllocateObject();
//    if (gpuTextureIndex >= m_memoryPool.m_memoryPoolHeader.Capacity || gpuTextureIndex >= m_memoryPool.m_memoryPoolHeader.IsSlotActive.size() || !m_memoryPoolHeader.IsSlotActive[gpuTextureIndex]) throw std::runtime_error("Invalid texture metadata index");
//
//    uint32 offset = sizeof(GpuMemoryPoolHeader) + (gpuTextureIndex * sizeof(TextureMetadataHeader));
//    memcpy(static_cast<byte*>(m_memoryPool.m_mappedMemoryPoolBufferPtr) + offset, static_cast<void*>(&textureMetaDataHeader), sizeof(TextureMetadataHeader));
//    descriptorSet.UpdateTextureDescriptorSet(gpuTextureIndex, texture, m_memoryPoolDescriptorSet.Binding);
//    return gpuTextureIndex;
//}
//
//void VulkanMemoryPool::UpdateMemoryPool(VulkanBoundDescriptorSet& descriptorSet)
//{
//    VulkanBuffer& buffer = bufferSystem.FindVulkanBuffer(m_memoryPoolBufferIndex);
//    const VkDeviceSize atom = vulkan.Device().GetPhysicalDeviceProperties(vulkan.PhysicalDevice()).limits.nonCoherentAtomSize;
//    const VkDeviceSize allocationSize = m_memoryPool.m_memoryPoolTotalSize;
//
//    auto flushRange = [&](VkDeviceSize start, VkDeviceSize len)
//        {
//            if (len == 0 || start >= allocationSize) return;
//            VkDeviceSize end = std::min(start + len, allocationSize);
//            VkDeviceSize alignedStart = start & ~(atom - 1);
//            VkDeviceSize alignedEnd = (end + atom - 1) & ~(atom - 1);
//            alignedEnd = std::min(alignedEnd, (allocationSize + atom - 1) & ~(atom - 1));
//            vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), buffer.BufferAllocation(), alignedStart, alignedEnd - alignedStart);
//        };
//
//    m_memoryPool.UpdateMemoryPool(descriptorSet);
//    if (m_isHeaderDirty)
//    {
//        memcpy(m_memoryPool.m_mappedMemoryPoolBufferPtr, &m_memoryPoolGpuHeader, sizeof(GpuMemoryPoolHeader));
//        flushRange(0, sizeof(GpuMemoryPoolHeader));
//        m_isHeaderDirty = false;
//    }
//
//    if (m_isDescriptorSetDirty)
//    {
//        descriptorSet.UpdateDataBufferDescriptorSet(m_memoryPoolBufferIndex, m_memoryPoolDescriptorSet.Binding);
//        m_isDescriptorSetDirty = false;
//    }
//}
//
//void VulkanMemoryPool::UpdateMemoryPoolHeader(uint32 newCapacity)
//{
//    m_memoryPool.UpdateMemoryPoolHeader(newCapacity);
//    m_memoryPoolGpuHeader.ObjectCount = m_memoryPool.m_memoryPoolHeader.ActiveCount;
//    m_memoryPoolGpuHeader.ObjectSize = m_memoryPool.m_memoryPoolHeader.SizeOfObject;
//    m_isHeaderDirty = true;
//}
//
//void* VulkanMemoryPool::UpdateMemoryPoolObject(uint32 index)
//{
//    return m_memoryPool.UpdateMemoryPoolObject(index);
//}
//
//void VulkanMemoryPool::SwapMemoryPoolElement(uint32 a, uint32 b)
//{
//    m_memoryPool.UpdateMemoryPoolObject(a, b);
//}
//
//void VulkanMemoryPool::FreeObject(uint32 index)
//{
//    m_memoryPool.FreeObject(index);
//    RefreshVulkanHeaderCounts();
//}
//
//void VulkanMemoryPool::Destroy()
//{
//    m_memoryPool.Destroy();
//}
//
//VulkanDescriptorSet VulkanMemoryPool::MemoryPoolDescriptorSet() const
//{
//    return m_memoryPoolDescriptorSet;
//}
//
//uint32 VulkanMemoryPool::ActiveCount() const
//{
//    return m_memoryPool.ActiveCount();
//}
//
//uint32 VulkanMemoryPool::Capacity() const
//{
//    return m_memoryPool.Capacity();
//}