#include "VulkanShader.h"

VulkanShader::VulkanShader()
{
}

VulkanShader::VulkanShader(VkGuid& shaderId, const Vector<byte>& shaderCode)
{
    m_shaderId = shaderId;
    SpvReflectShaderModule spvReflectModule;
    SPV_VULKAN_RESULT(spvReflectCreateShaderModule(shaderCode.size(), shaderCode.data(), &spvReflectModule));
    m_shaderStages = static_cast<VkShaderStageFlagBits>(spvReflectModule.shader_stage);

    LoadShaderSpecialConstants(spvReflectModule);
    LoadShader(shaderCode);

    if (spvReflectModule.shader_stage == SPV_REFLECT_SHADER_STAGE_VERTEX_BIT) LoadShaderVertexInputVariables(spvReflectModule);
    LoadShaderConstantBufferData(spvReflectModule);
    LoadShaderDescriptorBindings(spvReflectModule);
    spvReflectDestroyShaderModule(&spvReflectModule);
}

VulkanShader::VulkanShader(const VulkanShader&) = default;
VulkanShader& VulkanShader::operator=(const VulkanShader&) = default;

VulkanShader::~VulkanShader()
{
}

VkPipelineShaderStageCreateInfo VulkanShader::GetShader()
{
    return VkPipelineShaderStageCreateInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = m_shaderStages,
        .module = m_shaderModule,
        .pName = "main"
    };
}

void VulkanShader::LoadShaderVertexInputVariables(const SpvReflectShaderModule& spvReflectModule)
{
    Vector<SpvReflectInterfaceVariable> inputs = GetShaderVertexInputVariables(spvReflectModule);
    inputs.erase(std::remove_if(inputs.begin(), inputs.end(), [](SpvReflectInterfaceVariable input) { return input.built_in != -1; }), inputs.end());
    inputs.shrink_to_fit();

    std::sort(inputs.begin(), inputs.end(), [](SpvReflectInterfaceVariable a, SpvReflectInterfaceVariable b)
        {
            return a.location < b.location;
        });

    uint32 offset = 0;
    uint32 binding = 0;
    VkVertexInputRate inputRate = LoadVertexInputRate();
    Vector<uint> vertexBindingLocations = LoadVertexBindingLocations();
    for (int x = 0; x < inputs.size(); x++)
    {
        if (vertexBindingLocations.size() > binding && 
            x == vertexBindingLocations[binding])
        {
            binding++;
            offset = 0;
        }

        switch (inputs[x].type_description->op)
        {
            case SpvOpTypeInt:
            {
                m_inputVertexAttributeList.emplace_back(VkVertexInputAttributeDescription
                    {
                        .location = inputs[x].location,
                        .binding = static_cast<uint32>(binding),
                        .format = static_cast<VkFormat>(inputs[x].format),
                        .offset = offset
                    });
                offset += inputs[x].type_description->traits.numeric.scalar.width / 8;
                break;
            }
            case SpvOpTypeFloat:
            {
                m_inputVertexAttributeList.emplace_back(VkVertexInputAttributeDescription
                    {
                        .location = inputs[x].location,
                        .binding = static_cast<uint32>(binding),
                        .format = static_cast<VkFormat>(inputs[x].format),
                        .offset = offset
                    });
                offset += inputs[x].type_description->traits.numeric.scalar.width / 8;
                break;
            }
            case SpvOpTypeVector:
            {
                m_inputVertexAttributeList.emplace_back(VkVertexInputAttributeDescription
                    {
                        .location = inputs[x].location,
                        .binding = static_cast<uint32>(binding),
                        .format = static_cast<VkFormat>(inputs[x].format),
                        .offset = offset
                    });
                offset += (inputs[x].type_description->traits.numeric.scalar.width / 8) * inputs[x].type_description->traits.numeric.vector.component_count;
                break;
            }
            case SpvOpTypeMatrix:
            {
                for (int y = 0; y < inputs[x].type_description->traits.numeric.vector.component_count; y++)
                {
                    m_inputVertexAttributeList.emplace_back(VkVertexInputAttributeDescription
                        {
                            .location = inputs[x].location,
                            .binding = static_cast<uint32>(binding),
                            .format = static_cast<VkFormat>(inputs[x].format),
                            .offset = offset
                        });
                    inputs[x].location += 1;
                    offset += (inputs[x].type_description->traits.numeric.scalar.width / 8) * inputs[x].type_description->traits.numeric.vector.component_count;
                }
                break;
            }
        }
        m_vertexInputBindingList.emplace_back(VkVertexInputBindingDescription
            {
               .binding = m_inputVertexAttributeList[x].binding,
               .stride = offset,
               .inputRate = static_cast<VkVertexInputRate>(inputRate)
            });
        if (inputs.size() == x) offset = 0;
    }
}

Vector<SpvReflectInterfaceVariable*> VulkanShader::LoadShaderVertexOutputVariables(const SpvReflectShaderModule& spvReflectModule)
{
    uint32 outputCount = 0;
    SPV_VULKAN_RESULT(spvReflectEnumerateOutputVariables(&spvReflectModule, &outputCount, nullptr));
    Vector<SpvReflectInterfaceVariable*> outputs(outputCount);
    SPV_VULKAN_RESULT(spvReflectEnumerateOutputVariables(&spvReflectModule, &outputCount, outputs.data()));
    return outputs;
}

void VulkanShader::LoadShaderConstantBufferData(const SpvReflectShaderModule& spvReflectModule)
{
    Vector<SpvReflectBlockVariable> pushConstants = GetShaderPushConstants(spvReflectModule);
    if (pushConstants.empty()) return;

    size_t bufferSize = 0;
    String pushConstantName(pushConstants.front().name);
    Vector<ShaderVariable> shaderStructVariableList = LoadShaderStructVariables(*pushConstants.front().type_description, bufferSize);

    m_pushConstant = ShaderPushConstant
    {
       .PushConstantName = pushConstantName,
       .PushConstantSize = bufferSize,
       .ShaderStageFlags = static_cast<VkShaderStageFlags>(spvReflectModule.shader_stage),
       .PushConstantVariableList = shaderStructVariableList,
       .PushConstantBuffer = Vector<byte>(bufferSize, 0x00)
    };
}

void VulkanShader::LoadShaderDescriptorBindings(const SpvReflectShaderModule& spvReflectModule)
{
    Vector<SpvReflectDescriptorBinding> descriptorSetBindings = GetShaderDescriptorBindings(spvReflectModule);
    for (auto& descriptorBinding : descriptorSetBindings)
    {
        String name(descriptorBinding.name);
        m_descriptorBindingList.emplace_back(ShaderDescriptorBinding
            {
                .Name = name,
                .DescriptorSet = descriptorBinding.set,
                .Binding = descriptorBinding.binding,
                .ShaderStageFlags = static_cast<VkShaderStageFlags>(spvReflectModule.shader_stage),
                .DescriptorBindingType = descriptorBinding.descriptor_type,
                .DescripterType = static_cast<VkDescriptorType>(descriptorBinding.descriptor_type)
            });
    }
    std::sort(m_descriptorBindingList.begin(), m_descriptorBindingList.end(), [](const ShaderDescriptorBinding& a, const ShaderDescriptorBinding& b)
        {
            return a.Binding < b.Binding;
        });
}

void VulkanShader::LoadShaderSpecialConstants(const SpvReflectShaderModule& spvReflectModule)
{
    m_specializationConstantList = GetShaderSpecialConstants(spvReflectModule);
}

ShaderStruct VulkanShader::LoadShaderPipelineStructs(const SpvReflectTypeDescription& shaderInfo)
{
    size_t bufferSize = 0;
    Vector<ShaderVariable> structVariableList = LoadShaderStructVariables(shaderInfo, bufferSize);
    ShaderStruct shaderStruct =
    {
        .Name = String(shaderInfo.type_name),
        .ShaderBufferVariableList = structVariableList
    };
    return shaderStruct;
}

Vector<ShaderVariable> VulkanShader::LoadShaderStructVariables(const SpvReflectTypeDescription& shaderInfo, size_t& returnBufferSize)
{
    Vector<ShaderVariable> shaderVariables;
    Vector<SpvReflectTypeDescription> shaderVariableList = Vector<SpvReflectTypeDescription>(shaderInfo.members, shaderInfo.members + shaderInfo.member_count);
    for (auto& variable : shaderVariableList)
    {
        PushConstantVariable shaderVar;
        size_t arraySize = variable.traits.array.dims[0];
        switch (variable.op)
        {
            case SpvOpTypeInt:
            {
                if (variable.traits.numeric.scalar.width == 32)
                {
                    shaderVar = variable.traits.numeric.scalar.signedness ? uint32(0) : int(0); 
                    break;
                }
                if (variable.traits.numeric.scalar.width == 64)
                {
                    shaderVar = variable.traits.numeric.scalar.signedness ? uint64(0) : int64(0);
                    break;
                }
                break;
            }
            case SpvOpTypeFloat:
            {
                shaderVar = float(0);
                break;
            }
            case SpvOpTypeVector:
            {
                switch (variable.traits.numeric.vector.component_count)
                {
                    case 2: shaderVar = vec2(0.0f); break;
                    case 3: shaderVar = vec3(0.0f); break;
                    case 4: shaderVar = vec4(0.0f); break;
                } 
                break;
            }
            case SpvOpTypeMatrix:
            {
                const uint32 rowCount = variable.traits.numeric.matrix.row_count;
                const uint32 colCount = variable.traits.numeric.matrix.column_count;

                if      (rowCount == 2 && colCount == 2) shaderVar = mat2(1.0f);
                else if (rowCount == 3 && colCount == 3) shaderVar = mat3(1.0f);
                else if (rowCount == 4 && colCount == 4) shaderVar = mat4(1.0f);
                else    std::cerr << "Unsupported matrix size: " << rowCount << "x" << colCount << std::endl;
                break;
            }
            case SpvOpTypeArray:
            {
                if (variable.member_count == 0) break;
                //const SpvReflectTypeDescription& elem = variable.members[0];
                //PushConstantVariable elemVar;
                //// run the same switch on elem.op to fill elemVar
                //uint32 count = variable.traits.array.dims[0];
                //shaderVar = elemVar; // store the element type
                //// keep count in ShaderVariable
                break;
            }
        }

        shaderVariables.emplace_back(ShaderVariable
            {
                .Name = String(variable.struct_member_name),
                .Value = shaderVar
            });

        size_t alignment = GetSpivByteAlignment(shaderVariables.back().Value);
        size_t size = std::visit([](auto&& arg) -> size_t 
            {
                return sizeof(std::decay_t<decltype(arg)>);
            }, shaderVariables.back().Value);
        returnBufferSize = (returnBufferSize + alignment - 1) & ~(alignment - 1);
        returnBufferSize += size;
    }
    return shaderVariables;
}

void VulkanShader::LoadShader(const Vector<byte>& shaderCode)
{
    VkShaderModuleCreateInfo shaderModuleCreateInfo =
    {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = shaderCode.size(),
        .pCode = (const uint32*)shaderCode.data()
    };
    VULKAN_THROW_IF_FAIL(vkCreateShaderModule(vulkan.LogicalDevice(), &shaderModuleCreateInfo, nullptr, &m_shaderModule));
}

VkVertexInputRate VulkanShader::LoadVertexInputRate()
{
    Vector<SpvReflectSpecializationConstant> specialConstantResult = SearchShaderSpecialConstants("VertexInputRate");
    if (specialConstantResult.size())
    {
       return *static_cast<VkVertexInputRate*>(specialConstantResult[0].default_value);
    }
    return VkVertexInputRate::VK_VERTEX_INPUT_RATE_VERTEX;
}

Vector<uint32> VulkanShader::LoadVertexBindingLocations()
{
    Vector<uint32> vertexBindingLocations;
    Vector<SpvReflectSpecializationConstant> specialConstantResult = SearchShaderSpecialConstants("VertexExtBindingStart");
    for (uint32 x = 0; x < specialConstantResult.size(); x++)
    {
        vertexBindingLocations.emplace_back(*static_cast<uint32*>(specialConstantResult[x].default_value));
    }

    std::sort(vertexBindingLocations.begin(), vertexBindingLocations.end());
    return vertexBindingLocations;
}

Vector<SpvReflectInterfaceVariable> VulkanShader::GetShaderVertexInputVariables(const SpvReflectShaderModule& spvReflectModule)
{
    uint32 inputCount = 0;
    SPV_VULKAN_RESULT(spvReflectEnumerateInputVariables(&spvReflectModule, &inputCount, nullptr));
    Vector<SpvReflectInterfaceVariable*> inputs(inputCount);
    SPV_VULKAN_RESULT(spvReflectEnumerateInputVariables(&spvReflectModule, &inputCount, inputs.data()));

    Vector<SpvReflectInterfaceVariable> vertexInputVariableList;
    for (auto inputVertexVariable : inputs)
    {
        vertexInputVariableList.emplace_back(*inputVertexVariable);
    }
    return vertexInputVariableList;
}

Vector<SpvReflectInterfaceVariable> VulkanShader::GetShaderVertexOutputVariables(const SpvReflectShaderModule& spvReflectModule)
{
    uint32 outputCount = 0;
    SPV_VULKAN_RESULT(spvReflectEnumerateOutputVariables(&spvReflectModule, &outputCount, nullptr));
    Vector<SpvReflectInterfaceVariable*> outputs(outputCount);
    SPV_VULKAN_RESULT(spvReflectEnumerateOutputVariables(&spvReflectModule, &outputCount, outputs.data()));

    Vector<SpvReflectInterfaceVariable> vertexOutputVariableList;
    for (auto outputVertexVariable : outputs)
    {
        vertexOutputVariableList.emplace_back(*outputVertexVariable);
    }
    return vertexOutputVariableList;
}

Vector<SpvReflectSpecializationConstant> VulkanShader::GetShaderSpecialConstants(const SpvReflectShaderModule& spvReflectModule)
{
    uint32 specializationConstantCount = 0;
    SPV_VULKAN_RESULT(spvReflectEnumerateSpecializationConstants(&spvReflectModule, &specializationConstantCount, nullptr));
    Vector<SpvReflectSpecializationConstant*> specializationConstants(specializationConstantCount);
    SPV_VULKAN_RESULT(spvReflectEnumerateSpecializationConstants(&spvReflectModule, &specializationConstantCount, specializationConstants.data()));

    Vector<SpvReflectSpecializationConstant> specializationConstantList;
    for (auto specializationConstant : specializationConstants)
    {
        specializationConstantList.emplace_back(*specializationConstant);
    }
    return specializationConstantList;
}

Vector<SpvReflectBlockVariable> VulkanShader::GetShaderPushConstants(const SpvReflectShaderModule& spvReflectModule)
{
    uint32 pushConstCount = 0;
    SPV_VULKAN_RESULT(spvReflectEnumeratePushConstantBlocks(&spvReflectModule, &pushConstCount, nullptr));
    Vector<SpvReflectBlockVariable*> pushConstants(pushConstCount);
    SPV_VULKAN_RESULT(spvReflectEnumeratePushConstantBlocks(&spvReflectModule, &pushConstCount, pushConstants.data()));

    Vector<SpvReflectBlockVariable> pushConstantVariableList;
    for (auto pushConstantVariable : pushConstants)
    {
        pushConstantVariableList.emplace_back(*pushConstantVariable);
    }
    return pushConstantVariableList;
}

Vector<SpvReflectDescriptorBinding> VulkanShader::GetShaderDescriptorBindings(const SpvReflectShaderModule& spvReflectModule)
{
    uint32 descriptorBindingsCount = 0;
    SPV_VULKAN_RESULT(spvReflectEnumerateDescriptorBindings(&spvReflectModule, &descriptorBindingsCount, nullptr));
    Vector<SpvReflectDescriptorBinding*> descriptorSetBindings(descriptorBindingsCount);
    SPV_VULKAN_RESULT(spvReflectEnumerateDescriptorBindings(&spvReflectModule, &descriptorBindingsCount, descriptorSetBindings.data()));

    Vector<SpvReflectDescriptorBinding> descriptorBindingList;
    for (auto descriptorBinding : descriptorSetBindings)
    {
        descriptorBindingList.emplace_back(*descriptorBinding);
    }
    return descriptorBindingList;
}

void VulkanShader::Destroy()
{
    vkDestroyShaderModule(vulkan.LogicalDevice(), m_shaderModule, nullptr);
    m_shaderStages = VK_SHADER_STAGE_FLAG_BITS_MAX_ENUM;
    m_pushConstant = {};
    m_inputVertexAttributeList.clear();
    m_outputVertexAttributeList.clear();
    m_vertexInputBindingList.clear();
    m_descriptorBindingList.clear();
    m_specializationConstantList.clear();
}

Vector<SpvReflectSpecializationConstant> VulkanShader::SearchShaderSpecialConstants(const String& searchString)
{
    Vector<SpvReflectSpecializationConstant> results;
    for (auto constant : m_specializationConstantList)
    {
        String nameStr(constant.name);
        if (nameStr.find(searchString) != String::npos)
        {
            results.push_back(constant);
        }
    }
    return results;
}

size_t VulkanShader::GetSpivByteAlignment(ShaderMemberTypeEnum shaderMemberEnum)
{
    switch (shaderMemberEnum)
    {
    case kShaderMember_Int:     return 4;
    case kShaderMember_Int64:   return 8;
    case kShaderMember_Uint:    return 4;
    case kShaderMember_Uint64:  return 8;
    case kShaderMember_Float:   return 4;
    case kShaderMember_Double:  return 8;
    case kShaderMember_bool:    return 4;
    case kShaderMember_Ivec2:   return 8;
    case kShaderMember_Ivec3:   return 16;
    case kShaderMember_Ivec4:   return 16;
    case kShaderMember_Vec2:    return 8;
    case kShaderMember_Vec3:    return 16;
    case kShaderMember_Vec4:    return 16;
    case kShaderMember_Mat2:    return 8;
    case kShaderMember_Mat3:    return 16;
    case kShaderMember_Mat4:    return 16;
    default: throw std::runtime_error("Unknown ShaderMemberTypeEnum in GetSpivByteAlignment");
    }
}

size_t VulkanShader::GetSpivByteAlignment(const PushConstantVariable& pushConstantVariable)
{
    return std::visit([this](auto&& arg) -> size_t {
        using T = std::decay_t<decltype(arg)>;

        if      constexpr (std::is_same_v<T, int>)     return GetSpivByteAlignment(kShaderMember_Int);
        else if constexpr (std::is_same_v<T, int64>)   return GetSpivByteAlignment(kShaderMember_Int64);
        else if constexpr (std::is_same_v<T, uint32>)  return GetSpivByteAlignment(kShaderMember_Uint);
        else if constexpr (std::is_same_v<T, uint64>)  return GetSpivByteAlignment(kShaderMember_Uint64);
        else if constexpr (std::is_same_v<T, float>)   return GetSpivByteAlignment(kShaderMember_Float);
        else if constexpr (std::is_same_v<T, double>)  return GetSpivByteAlignment(kShaderMember_Double);
        else if constexpr (std::is_same_v<T, bool>)    return GetSpivByteAlignment(kShaderMember_bool);
        else if constexpr (std::is_same_v<T, ivec2>)   return GetSpivByteAlignment(kShaderMember_Ivec2);
        else if constexpr (std::is_same_v<T, ivec3>)   return GetSpivByteAlignment(kShaderMember_Ivec3);
        else if constexpr (std::is_same_v<T, ivec4>)   return GetSpivByteAlignment(kShaderMember_Ivec4);
        else if constexpr (std::is_same_v<T, vec2>)    return GetSpivByteAlignment(kShaderMember_Vec2);
        else if constexpr (std::is_same_v<T, vec3>)    return GetSpivByteAlignment(kShaderMember_Vec3);
        else if constexpr (std::is_same_v<T, vec4>)    return GetSpivByteAlignment(kShaderMember_Vec4);
        else if constexpr (std::is_same_v<T, mat2>)    return GetSpivByteAlignment(kShaderMember_Mat2);
        else if constexpr (std::is_same_v<T, mat3>)    return GetSpivByteAlignment(kShaderMember_Mat3);
        else if constexpr (std::is_same_v<T, mat4>)    return GetSpivByteAlignment(kShaderMember_Mat4);
        else {
            static_assert(false, "Unknown PushConstantVariable type");
            return 0;
        }
        }, pushConstantVariable);
}

VkGuid         VulkanShader::ShaderId()                                             const { return m_shaderId; }
VkShaderModule VulkanShader::ShaderModule()                                         const { return m_shaderModule; }
VkShaderStageFlagBits VulkanShader::ShaderStages()                                  const { return m_shaderStages; }
ShaderPushConstant VulkanShader::PushConstant()                                     const { return m_pushConstant; }
Vector<VkVertexInputAttributeDescription> VulkanShader::InputVertexAttributeList()  const { return m_inputVertexAttributeList; }
Vector<VkVertexInputAttributeDescription> VulkanShader::OutputVertexAttributeList() const { return m_outputVertexAttributeList; }
Vector<VkVertexInputBindingDescription> VulkanShader::VertexInputBindingList()      const { return m_vertexInputBindingList; }
Vector<ShaderDescriptorBinding> VulkanShader::DescriptorBindingList()               const { return m_descriptorBindingList; }
Vector<SpvReflectSpecializationConstant> VulkanShader::SpecializationConstantList() const { return m_specializationConstantList; }
