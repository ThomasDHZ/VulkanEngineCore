#pragma once
#include "DLL.h"
#include "Platform.h"
#include "VulkanShader.h"
#include "VulkanPipeline.h"
#include "VulkanPipelineLoader.h"
#include "VulkanTexture.h"

enum MeshTypeEnum
{
    kMesh_None,
    kMesh_StaticMesh,
    kMesh_InstanceMesh,
    kMesh_Skinned,
    kMesh_Procedural,
    kMesh_FrameBuffer,
    kMesh_Undefined
};

enum DrawFlagBits : uint64
{
    kDrawFlag_DrawDefault = 1 << 0,
    kDrawFlag_DrawMesh = 1 << 1,
    kDrawFlag_DrawInstance = 1 << 2,
    kDrawFlag_DrawLine = 1 << 3,
    kDrawFlag_DrawCubeMap = 1 << 4,
    kDrawFlag_DrawDebugObjects = 1 << 5,
    kDrawFlag_DrawShadow = 1 << 6,
    kDrawFlag_DrawRenderAttachment = 1 << 7 
};

enum TextureVarTypeEnum
{
    kVar_TextureSize,
};

enum PushConstantVarTypeEnum
{
    kPushConstantVarType_PushConstant,
    kPushConstantVarType_TextureRefrence,
};

using MeshAssetId = uint64;
struct MeshDrawMessage
{
    VkBuffer	   VertexBuffer         = VK_NULL_HANDLE;
    VkBuffer       VertexExtBuffer      = VK_NULL_HANDLE;
    VkBuffer	   IndexBuffer          = VK_NULL_HANDLE;
    VkBuffer       InstanceBuffer       = VK_NULL_HANDLE;
    uint64         MeshAssetId          = 0;
    uint32         VertexBufferBinding  = 0;
    uint32         MeshPropertiesTypeId = 0;
    uint32         MeshPropertiesIndex  = 0;
    uint32         SizeOfVertex         = 0;
    uint32		   VertexCount          = 0;
    uint32		   IndexCount           = 0;
    uint32		   InstanceCount        = 1;
    VkDeviceSize   VertexOffset         = 0;
    VkDeviceSize   IndiceOffset         = 0;
    VkDeviceSize   InstanceOffset       = 0;
    uint32	       Drawlayer            = UINT32_MAX;
};

struct PushConstantConstVariable
{
    PushConstantVariable                 Value;
};

struct PushConstantRef
{
    VkGuid                               AssetId;
    TextureVarTypeEnum                   TextureVar;
    PushConstantVariable                 Value;
};

using PushConstantType = std::variant<PushConstantConstVariable, PushConstantRef>;
struct PushConstantUpdateRule
{
    String                               Variable;
    PushConstantType                     PushConstant;
};

struct CustomDrawInitContext
{
    VkGuid                RenderPassId;
    VkGuid                TextureAttachmentId;
    float                 TileSize;
};

struct VulkanSubPass
{
    VkGuid                               RenderPassGuid;
    VkGuid                               PipelinePackageId;
    MeshTypeEnum                         MeshType;
    DrawFlagBits                         RenderPassDrawFlags;
    std::optional<String>                ShaderPushConstant;
    Vector<PushConstantUpdateRule>       PushConstantUpdates;
    Vector<VkGuid>                       InputAttachmentList;
    Vector<VkGuid>                       InputTextureList;
    Vector<VkGuid>                       OutputTextureList;
    String                               CustomDrawCommand;
    CustomDrawInitContext                CustomDrawCommandContext;
    bool                                 OffScreenRenderPass = false;
    bool                                 UseCustomDrawCommand = false;
    bool                                 AlphaRenderPass = false;
};

struct VulkanSubPassLoader
{
    VkGuid                               PipelinePackageId;
    MeshTypeEnum                         MeshType;
    DrawFlagBits                         RenderPassDrawFlags;
    std::optional<String>                ShaderPushConstant;
    Vector<PushConstantUpdateRule>       PushConstantUpdates;
    Vector<VkGuid>                       InputAttachmentList;
    Vector<VkGuid>                       InputTextureList;
    Vector<VkGuid>                       OutputTextureList;
    String                               CustomDrawCommand;
    CustomDrawInitContext                CustomDrawCommandContext;
    bool                                 OffScreenRenderPass = false;
    bool                                 UseCustomDrawCommand = false;
    bool                                 AlphaRenderPass = false;
};

struct VulkanPipelinePackage
{
    VkGuid                                  PipelinePackageId;
    UnorderedMap<PipelineTypeEnum, VkGuid>  PipelineMap;
};

struct RenderPassLoader
{
    String                               Name;
    VkGuid                               RenderPassId = VkGuid();
    ivec2                                RenderPassResolution = ivec2(0);
    Vector<RenderPassAttachmentLoader>   AttachmentList;
    Vector<VkSubpassDependency>          SubpassDependencyList;
    Vector<String>                       PipelineList;
    Vector<VulkanPipelinePackage>        PipelinePackageList;
    Vector<Vector<VulkanSubPassLoader>>  SubPassList;
    Vector<ShaderLoader>                 ShaderList;
    Vector<VkClearValue>                 ClearValueList;
    VkSampleCountFlagBits                SampleCount = VK_SAMPLE_COUNT_1_BIT;

    bool                                 UseDefaultRenderResolution = true;
    bool                                 UseGlobalBindlessSet = false;
    bool                                 UseVkMultiview = false;
    bool                                 RenderAsCubemap = false;
    bool                                 UseFrameBufferResolution = false;
    bool                                 OneTimeDraw = false;
};

struct CORE_DLL_EXPORT VulkanRenderPass
{
public:
    static constexpr uint32                                 MAX_FRAMES_IN_FLIGHT = VulkanSwapchain::MAX_FRAMES_IN_FLIGHT;

private:

    VkGuid                                                  m_renderPassId = VkGuid();
    ivec2                                                   m_renderPassResolution = ivec2(0);
    VkRenderPass                                            m_renderPass = VK_NULL_HANDLE;
    Vector<VkGuid>                                          m_pipelineList;
    Vector<VkGuid>                                          m_attachmentIdList;
    std::array<Vector<VkFramebuffer>, MAX_FRAMES_IN_FLIGHT> m_frameBufferList;
    std::array<Vector<VulkanTexture>, MAX_FRAMES_IN_FLIGHT> m_attachmentList;
    Vector<RenderPassAttachmentReloader>                    m_renderPassReloaderList;
    Vector<Vector<VulkanSubPass>>                           m_subPassList;
    Vector<VkClearValue>                                    m_clearValueList;
    VkSampleCountFlagBits                                   m_sampleCount = VK_SAMPLE_COUNT_1_BIT;
    VkGuid                                                  m_currentBoundPipeline;
    bool                                                    m_useVkMultiview = false;
    bool                                                    m_renderAsCubemap = false;
    bool                                                    m_useDefaultRenderResolution = true;
    bool                                                    m_useFrameBufferResolution = false;

    void                                                    BuildRenderPass(RenderPassLoader& renderPassLoader);
    VulkanSubPass                                           BuildSubpasses(VulkanSubPassLoader& subPassLoader);
    Vector<VkAttachmentDescription>                         BuildAttachmentDescriptors(RenderPassLoader& renderPassLoader);
    void                                                    BuildAttachments(Vector<RenderPassAttachmentLoader>& attachmentTextureList);
    void                                                    BuildFrameBuffer();
    void                                                    TransitionRenderPassAttachmentsToFinalLayout();
    bool                                                    RenderPipelineExists(const VkGuid& pipelineId);
    ivec2                                                   ResolveResolution(ivec2 requestedRenderPassSize) const;

public:
    VulkanRenderPass();
    VulkanRenderPass(const VulkanRenderPass&);
    VulkanRenderPass& operator=(const VulkanRenderPass&);
    ~VulkanRenderPass();

    void                                                    LoadRenderPass(RenderPassLoader& renderPassLoader);
    void                                                    AddRenderPipeline(const VkGuid& pipelineId);
    void                                                    RebuildRenderPass();
    VulkanTexture                                           FindRenderPassAttachment(const VkGuid& attachmentId);
    bool                                                    RenderPassAttachmentExists(const VkGuid& attachmentId);
    void                                                    BeginRenderPass(VkCommandBuffer& commandBuffer, uint mipLevel = 0);
    void                                                    NextSubpass(VkCommandBuffer& commandBuffer);
    void                                                    BindViewPort(VkCommandBuffer& commandBuffer, uint drawMipLevel = 0);
    void                                                    BindRenderPassPipeline(VkCommandBuffer& commandBuffer, const VulkanPipeline& pipeline, uint32 firstSet);
    void                                                    DrawMesh(VkCommandBuffer cmd, VkPrimitiveTopology topology, MeshDrawMessage& mesh);
    void                                                    EndRenderPass(VkCommandBuffer& commandBuffer);
    void                                                    Destroy();

    [[nodiscard]] VkGuid                                    RenderPassId()               const noexcept;
    [[nodiscard]] VkRenderPass                              RenderPassHandle()           const noexcept;
    [[nodiscard]] ivec2                                     RenderPassResolution()       const noexcept;
    [[nodiscard]] Vector<VulkanTexture>                     AttachmentList()             const noexcept;
    [[nodiscard]] Vector<VkGuid>                            PipelineList()               const noexcept;
    [[nodiscard]] Vector<Vector<VulkanSubPass>>             SubPassList()                const noexcept;
    [[nodiscard]] VkSampleCountFlagBits                     SampleCount()                const noexcept;
    [[nodiscard]] bool                                      RenderAsCubemap()            const noexcept;
};