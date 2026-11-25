#pragma once

// A long, long list of Vulkan structs with default values. This is a convenience header to avoid having to write out all the default values for Vulkan structs. 
// It is not meant to be a complete list of all Vulkan structs, just the ones that are commonly used in this project.
#include <vulkan/vulkan.hpp>

#define DEFAULT_STRUCT_CALL_QUALIFIER inline

namespace GX
{
	template <typename T>
	DEFAULT_STRUCT_CALL_QUALIFIER T Default()
	{
		return T();
	};

#define CONSTRUCTOR(...) using BaseType = T; Default() : __VA_ARGS__ {}
#define CONCAT(A, B) A##B
#define VKPP_TYPENAME(T) ::vk::##T
#define VK_TYPENAME_VK(T) ::Vk##T
#define DEFAULT(T) template <> DEFAULT_STRUCT_CALL_QUALIFIER VK_TYPENAME_VK(T) Default< VK_TYPENAME_VK(T) >() { return VK_TYPENAME_VK(T){ .sType = static_cast<VkStructureType>(VKPP_TYPENAME(T)::structureType), 

#define DEFAULT_NO_STYPE(T) template <> DEFAULT_STRUCT_CALL_QUALIFIER VK_TYPENAME_VK(T) Default< VK_TYPENAME_VK(T) >() { return VK_TYPENAME_VK(T){

// template <> DEFAULT_STRUCT_CALL_QUALIFIER VKPP_TYPENAME(T) Default< VKPP_TYPENAME(T) >()	{ return static_cast<VKPP_TYPENAME(T)>(Default< VK_TYPENAME_VK(T) >()); }

#define CI(NAME) CONCAT(NAME, CreateInfo)

#define PS(NAME) CI(Pipeline ## NAME ## State)

#define END(T) };} template <> DEFAULT_STRUCT_CALL_QUALIFIER VKPP_TYPENAME(T) Default< VKPP_TYPENAME(T) >()	{ return static_cast<VKPP_TYPENAME(T)>(Default< VK_TYPENAME_VK(T) >()); }; 

#define UPCAST(U) operator U &() { return static_cast<U&>(value); }

	DEFAULT(CI(GraphicsPipeline))
		.pNext = nullptr,
		.flags = 0,
		.stageCount = 0,
		.pStages = nullptr,
		.pVertexInputState = nullptr,
		.pInputAssemblyState = nullptr,
		.pTessellationState = nullptr,
		.pViewportState = nullptr,
		.pRasterizationState = nullptr,
		.pMultisampleState = nullptr,
		.pDepthStencilState = nullptr,
		.pColorBlendState = nullptr,
		.pDynamicState = nullptr,
		.layout = VK_NULL_HANDLE,
		.renderPass = VK_NULL_HANDLE,
		.subpass = 0,
		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1
	END(CI(GraphicsPipeline))

	DEFAULT(PS(InputAssembly))
		.pNext = nullptr,
		.flags = 0,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		.primitiveRestartEnable = VK_FALSE
	END(PS(InputAssembly))

	DEFAULT(PS(Tessellation))
		.pNext = nullptr,
		.flags = 0,
		.patchControlPoints = 0
	END(PS(Tessellation))

	DEFAULT(PS(Rasterization))
		.pNext = nullptr,
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_BACK_BIT,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f
	END(PS(Rasterization))

	DEFAULT(PS(Multisample))
		.pNext = nullptr,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE,
		.minSampleShading = 1.0f,
		.pSampleMask = nullptr,
		.alphaToCoverageEnable = VK_FALSE,
		.alphaToOneEnable = VK_FALSE
	END(PS(Multisample))

	DEFAULT(PS(DepthStencil))
		.pNext = nullptr,
		.depthTestEnable = VK_FALSE,
		.depthWriteEnable = VK_FALSE,
		.depthCompareOp = VK_COMPARE_OP_ALWAYS,
		.depthBoundsTestEnable = VK_FALSE,
		.stencilTestEnable = VK_FALSE,
		.front = VkStencilOpState{
			.failOp = VK_STENCIL_OP_KEEP,
			.passOp = VK_STENCIL_OP_KEEP,
			.depthFailOp = VK_STENCIL_OP_KEEP,
			.compareOp = VK_COMPARE_OP_ALWAYS,
			.compareMask = 0,
			.writeMask = 0,
			.reference = 0
		},
		.back = VkStencilOpState{
			.failOp = VK_STENCIL_OP_KEEP,
			.passOp = VK_STENCIL_OP_KEEP,
			.depthFailOp = VK_STENCIL_OP_KEEP,
			.compareOp = VK_COMPARE_OP_ALWAYS,
			.compareMask = 0,
			.writeMask = 0,
			.reference = 0
		},
		.minDepthBounds = 0.0f,
		.maxDepthBounds = 1.0f
	END(PS(DepthStencil))

	DEFAULT(PS(ColorBlend))
		.pNext = nullptr,
		.logicOpEnable = VK_FALSE,
		.logicOp = VK_LOGIC_OP_COPY,
		.attachmentCount = 0,
		.pAttachments = nullptr,
		.blendConstants = { 0.0f, 0.0f, 0.0f, 0.0f }
	END(PS(ColorBlend))

	DEFAULT(PS(Dynamic))
		.pNext = nullptr,
		.dynamicStateCount = 0,
		.pDynamicStates = nullptr
	END(PS(Dynamic))

	DEFAULT(CI(PipelineLayout))
		.pNext = nullptr,
		.flags = 0,
		.setLayoutCount = 0,
		.pSetLayouts = nullptr,
		.pushConstantRangeCount = 0,
		.pPushConstantRanges = nullptr
	END(CI(PipelineLayout))

	DEFAULT_NO_STYPE(PushConstantRange)
		.stageFlags = 0,
		.offset = 0,
		.size = 0
	END(PushConstantRange)

	DEFAULT(CI(DescriptorSetLayout))
		.pNext = nullptr,
		.flags = 0,
		.bindingCount = 0,
		.pBindings = nullptr
	END(CI(DescriptorSetLayout))
}

#undef DEFAULT
#undef DEFAULT_NO_STYPE
#undef CI
#undef PS
#undef END
#undef UPCAST
#undef VKPP_TYPENAME
#undef VK_TYPENAME_VK