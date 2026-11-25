#include "SimpleBench.hpp"

#include "Default.hpp"
#include "Environment.hpp"

using namespace GX;
using namespace Slang;
using namespace slang;

using PComponent = ComPtr<IComponentType>;
using PEntryPoint = ComPtr<IEntryPoint>;
using PSession = ComPtr<ISession>;
using PModule = ComPtr<IModule>;
using PBlob = ComPtr<IBlob>;

static void PrintDiagnostics(PBlob diagnostics)
{
	if (diagnostics)
	{
		printf("Diagnostics: %s\n", (const char*)diagnostics->getBufferPointer());
	}
}

void SimpleBench::PostInit()
{
	CreateShaderModules();
	CreatePipelineLayout();
	CreatePipeline();
}

void GX::SimpleBench::Render(u32 frameIndex, u32 imageIndex, u32 queueIndex, const FrameResource &frameResource)
{
	const vk::UniqueCommandBuffer &commandBuffer = frameResource.commandBuffer;
	commandBuffer->bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline);

	vk::PushConstantsInfo pushConstantsInfo = vk::PushConstantsInfo()
		.setStageFlags(vk::ShaderStageFlagBits::eVertex)
		.setPValues(&framesRendered)
		.setLayout(*pipelineLayout)
		.setSize(sizeof(f32))
		.setOffset(0);

	commandBuffer->setViewport(0, swapchainViewport);
	commandBuffer->setScissor(0, swapchainScissor);

	commandBuffer->pushConstants2(pushConstantsInfo);
	commandBuffer->draw(3, 1, 0, 0);
}

void GX::SimpleBench::CreateShaderModules()
{
	PSession session = env->session;

	SlangResult result;
	PBlob diagnostics;

	PModule module;
	*module.writeRef() = session->loadModule("Shaders/SimpleBench/Main.slang", diagnostics.writeRef());
	PrintDiagnostics(diagnostics);

	PEntryPoint vertexEntryPoint;
	result = module->getDefinedEntryPoint(0, vertexEntryPoint.writeRef());
	assert(result == SLANG_OK && "Failed to get vertex entry point");

	PEntryPoint fragmentEntryPoint;
	result = module->getDefinedEntryPoint(1, fragmentEntryPoint.writeRef());
	assert(result == SLANG_OK && "Failed to get fragment entry point");

	PComponent composite;
	Vector<slang::IComponentType *> components = { module.get(), vertexEntryPoint.get(), fragmentEntryPoint.get() };
	session->createCompositeComponentType(components.data(), static_cast<SlangInt>(components.size()), composite.writeRef(), diagnostics.writeRef());
	PrintDiagnostics(diagnostics);

	PComponent program;
	composite->link(program.writeRef(), diagnostics.writeRef());
	PrintDiagnostics(diagnostics);

	PBlob vertexCode, fragmentCode;
	program->getEntryPointCode(0, 0, vertexCode.writeRef(),   diagnostics.writeRef());
	program->getEntryPointCode(1, 0, fragmentCode.writeRef(), diagnostics.writeRef());

	vk::ShaderModuleCreateInfo vertexShaderCreateInfo = vk::ShaderModuleCreateInfo()
		.setPCode(reinterpret_cast<const u32 *>(vertexCode->getBufferPointer()))
		.setCodeSize(vertexCode->getBufferSize());
	vertexShaderModule = device->createShaderModuleUnique(vertexShaderCreateInfo);

	vk::ShaderModuleCreateInfo fragmentShaderCreateInfo = vk::ShaderModuleCreateInfo()
		.setPCode(reinterpret_cast<const u32 *>(fragmentCode->getBufferPointer()))
		.setCodeSize(fragmentCode->getBufferSize());
	fragmentShaderModule = device->createShaderModuleUnique(fragmentShaderCreateInfo);
}

void SimpleBench::CreatePipelineLayout()
{
	vk::PushConstantRange pushConstantRange = vk::PushConstantRange()
		.setStageFlags(vk::ShaderStageFlagBits::eVertex)
		.setOffset(0)
		.setSize(sizeof(f32));

	vk::PipelineLayoutCreateInfo createInfo = vk::PipelineLayoutCreateInfo()
		.setPushConstantRanges(pushConstantRange)
		.setSetLayouts({});

	pipelineLayout = device->createPipelineLayoutUnique(createInfo);
}

void SimpleBench::CreatePipeline()
{
	vk::DynamicState dynamicStates[] = {
		vk::DynamicState::eViewport,
		vk::DynamicState::eScissor
	};

	vk::PipelineShaderStageCreateInfo shaderStages[] =
	{
		vk::PipelineShaderStageCreateInfo()
			.setStage(vk::ShaderStageFlagBits::eVertex)
			.setModule(*vertexShaderModule)
			.setPName("main"),
		vk::PipelineShaderStageCreateInfo()
			.setStage(vk::ShaderStageFlagBits::eFragment)
			.setModule(*fragmentShaderModule)
			.setPName("main")
	};

	vk::PipelineVertexInputStateCreateInfo vertexInput = vk::PipelineVertexInputStateCreateInfo()
		.setVertexBindingDescriptions({})
		.setVertexAttributeDescriptions({});

	vk::PipelineViewportStateCreateInfo viewportState = vk::PipelineViewportStateCreateInfo()
		.setPViewports(&swapchainViewport)
		.setPScissors(&swapchainScissor);

	vk::PipelineInputAssemblyStateCreateInfo	inputAssembly	=	Default<vk::PipelineInputAssemblyStateCreateInfo>();
	vk::PipelineTessellationStateCreateInfo		tessellation	=	Default<vk::PipelineTessellationStateCreateInfo>();
	vk::PipelineMultisampleStateCreateInfo		multisample		=	Default<vk::PipelineMultisampleStateCreateInfo>();
	vk::PipelineRasterizationStateCreateInfo	rasterization	=	Default<vk::PipelineRasterizationStateCreateInfo>()
		.setDepthClampEnable(false)
		.setPolygonMode(vk::PolygonMode::eFill)
		.setCullMode(vk::CullModeFlagBits::eNone);
	vk::PipelineDepthStencilStateCreateInfo		depthStencil	=	Default<vk::PipelineDepthStencilStateCreateInfo>();
	vk::PipelineColorBlendStateCreateInfo		colorBlend		=	Default<vk::PipelineColorBlendStateCreateInfo>();
	vk::PipelineDynamicStateCreateInfo			dynamicState	=	Default<vk::PipelineDynamicStateCreateInfo>();

	vk::GraphicsPipelineCreateInfo pipelineCreateInfo = vk::GraphicsPipelineCreateInfo()
		.setStages(shaderStages)
		.setPVertexInputState(&vertexInput)
		.setPInputAssemblyState(&inputAssembly)
		.setPTessellationState(&tessellation)
		.setPViewportState(&viewportState)
		.setPRasterizationState(&rasterization)
		.setPMultisampleState(&multisample)
		.setPDepthStencilState(&depthStencil)
		.setPColorBlendState(&colorBlend)
		.setPDynamicState(&dynamicState)
		.setLayout(*pipelineLayout)
		.setRenderPass(VK_NULL_HANDLE) // Set your render pass here
		.setSubpass(0);

	pipeline = device->createGraphicsPipelineUnique(VK_NULL_HANDLE, pipelineCreateInfo).value;
}