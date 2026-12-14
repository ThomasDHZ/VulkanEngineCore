#pragma once
#include "DLL.h"
#include "Platform.h"
#include "VulkanSystem.h"
#include "ShaderStructs.h"

struct ShaderLoader
{
    VkGuid                ShaderId;
    String                ShaderFile;
    VkShaderStageFlagBits ShaderStage;
    Vector<byte>          ShaderCode;
};

class CORE_DLL_EXPORT VulkanShader
{
private:
    VkGuid                                                     m_shaderId;
	VkShaderModule                                             m_shaderModule = VK_NULL_HANDLE;
    VkShaderStageFlagBits                                      m_shaderStages;
    ShaderPushConstant                                         m_pushConstant;
    Vector<VkVertexInputAttributeDescription>                  m_inputVertexAttributeList;
    Vector<VkVertexInputAttributeDescription>                  m_outputVertexAttributeList;
    Vector<VkVertexInputBindingDescription>                    m_vertexInputBindingList;
    Vector<ShaderDescriptorBinding>                            m_descriptorBindingList;
    Vector<SpvReflectSpecializationConstant>                   m_specializationConstantList;

    void                                                       LoadShader(const Vector<byte>& shaderCode);
    VkVertexInputRate                                          LoadVertexInputRate();
    void                                                       LoadShaderVertexInputVariables(const SpvReflectShaderModule& module);
    Vector<SpvReflectInterfaceVariable*>                       LoadShaderVertexOutputVariables(const SpvReflectShaderModule& module);
    void                                                       LoadShaderConstantBufferData(const SpvReflectShaderModule& module);
    void                                                       LoadShaderDescriptorBindings(const SpvReflectShaderModule& module);
    void                                                       LoadShaderSpecialConstants(const SpvReflectShaderModule& module);
    Vector<uint32>                                                LoadVertexBindingLocations();

    ShaderStruct                                               LoadShaderPipelineStructs(const SpvReflectTypeDescription& shaderInfo);
    Vector<ShaderVariable>                                     LoadShaderStructVariables(const SpvReflectTypeDescription& shaderInfo, size_t& returnBufferSize);

public:
	VulkanShader();
	VulkanShader(VkGuid& shaderId, const Vector<byte>& shadeCode);
    VulkanShader(const VulkanShader&);
    VulkanShader& operator=(const VulkanShader&);
	~VulkanShader();

	VkPipelineShaderStageCreateInfo                            GetShader();
    Vector<SpvReflectInterfaceVariable>                        GetShaderVertexInputVariables(const SpvReflectShaderModule& shaderModule);
    Vector<SpvReflectInterfaceVariable>                        GetShaderVertexOutputVariables(const SpvReflectShaderModule& shaderModule);
    Vector<SpvReflectSpecializationConstant>                   GetShaderSpecialConstants(const SpvReflectShaderModule& shaderModule);
    Vector<SpvReflectBlockVariable>                            GetShaderPushConstants(const SpvReflectShaderModule& shaderModule);
    Vector<SpvReflectDescriptorBinding>                        GetShaderDescriptorBindings(const SpvReflectShaderModule& shaderModule);
    void                                                       Destroy();

    Vector<SpvReflectSpecializationConstant>                   SearchShaderSpecialConstants(const String& searchString);
    size_t                                                     GetSpivByteAlignment(ShaderMemberTypeEnum shaderMemberEnum);
    size_t                                                     GetSpivByteAlignment(const PushConstantVariable& pushConstantVariable);

    [[nodiscard]] VkGuid                                       ShaderId()                   const;
    [[nodiscard]] VkShaderModule                               ShaderModule()               const;
    [[nodiscard]] VkShaderStageFlagBits                        ShaderStages()               const;
    [[nodiscard]] ShaderPushConstant                           PushConstant()               const;
    [[nodiscard]] Vector<VkVertexInputAttributeDescription>    InputVertexAttributeList()   const;
    [[nodiscard]] Vector<VkVertexInputAttributeDescription>    OutputVertexAttributeList()  const;
    [[nodiscard]] Vector<VkVertexInputBindingDescription>      VertexInputBindingList()     const;
    [[nodiscard]] Vector<ShaderDescriptorBinding>              DescriptorBindingList()      const;
    [[nodiscard]] Vector<SpvReflectSpecializationConstant>     SpecializationConstantList() const;

};

