#include "PushDataApp.hpp"
#include "Environment.hpp"
#include "Default.hpp"

#include <slang/slang-com-helper.h>
#include <slang/slang-com-ptr.h>
#include <slang/slang.h>

#include <chrono>
#include <fstream>
#include "MemoryUtil.hpp"

using namespace GX;

using PComponent = Slang::ComPtr<slang::IComponentType>;
using PEntryPoint = Slang::ComPtr<slang::IEntryPoint>;
using PSession = Slang::ComPtr<slang::ISession>;
using PModule = Slang::ComPtr<slang::IModule>;
using PBlob = Slang::ComPtr<slang::IBlob>;

PushDataApp::~PushDataApp()
{
	allocator->destroyImage(image, imageAllocation);
	allocator->destroyBuffer(resourceBuffer, resourceBufferAllocation);
	allocator->destroyBuffer(sampleBuffer, sampleBufferAllocation);
}

void PushDataApp::PostInit()
{
	CreateImage();
	CreateResourceBuffer();
	CreateSampleBuffer();
	CreateShaderModules();
	CreatePipeline();
}

void PushDataApp::GetDeviceExtensions(Vector<String> &extensions)
{
	extensions.push_back(VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME);
	extensions.push_back(VK_KHR_SHADER_UNTYPED_POINTERS_EXTENSION_NAME);
	App::GetDeviceExtensions(extensions);
}

void PushDataApp::Render(u32 frameIndex, u32 imageIndex, u32 queueIndex, const FrameResource &frameResource)
{
	//std::this_thread::sleep_for(std::chrono::milliseconds(2));

	auto now = std::chrono::high_resolution_clock::now();
	std::chrono::duration<f32> time = now - startTime;

	f32 t = time.count();
	u32 x = 0;
	u8 buffer[64];
	std::memset(buffer, 0, sizeof(buffer));
	std::memcpy(buffer, &t, sizeof(f32));

	vk::HostAddressRangeConstEXT host = vk::HostAddressRangeConstEXT()
		.setSize(64)
		.setAddress(buffer);

	vk::PushDataInfoEXT pushData = vk::PushDataInfoEXT()
		.setData(host)
		.setOffset(0);

	const vk::UniqueCommandBuffer &commandBuffer = frameResource.commandBuffer;
	commandBuffer->bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline);

	commandBuffer->setViewport(0, swapchainViewport);
	commandBuffer->setScissor(0, swapchainScissor);

	commandBuffer->pushDataEXT(pushData);

	vk::DeviceAddressRangeEXT resourceHeapRange = vk::DeviceAddressRangeEXT()
		.setAddress(resourceHeapAddress)
		.setSize(resourceHeapSize);

	vk::BindHeapInfoEXT resourceHeapInfo = vk::BindHeapInfoEXT()
		.setReservedRangeOffset(heapProperties.imageDescriptorSize)
		.setReservedRangeSize(heapProperties.minResourceHeapReservedRange)
		.setHeapRange(resourceHeapRange);

	commandBuffer->bindResourceHeapEXT(resourceHeapInfo);

	vk::DeviceAddressRangeEXT samplerHeapRange = vk::DeviceAddressRangeEXT()
		.setAddress(sampleHeapAddress)
		.setSize(sampleHeapSize);

	vk::BindHeapInfoEXT samplerHeapInfo = vk::BindHeapInfoEXT()
		.setReservedRangeOffset(heapProperties.samplerDescriptorSize)
		.setReservedRangeSize(heapProperties.minSamplerHeapReservedRange)
		.setHeapRange(samplerHeapRange);

	commandBuffer->bindSamplerHeapEXT(samplerHeapInfo);

	commandBuffer->draw(6, 1, 0, 0);
}

void PushDataApp::QueryPhysicalDeviceProperties(vk::PhysicalDeviceProperties2 &pdp2)
{
	if (pdp2.pNext != nullptr)
		heapProperties.pNext = pdp2.pNext;
	pdp2.pNext = &heapProperties;
}

void PushDataApp::CreateShaderModules()
{
	PSession session = env->session;

	SlangResult result;
	PBlob diagnostics;

	PModule module;
	*module.writeRef() = session->loadModule("Shaders/PushDataApp/Main.slang", diagnostics.writeRef());

	PEntryPoint vertexEntryPoint;
	result = module->getDefinedEntryPoint(0, vertexEntryPoint.writeRef());
	assert(result == SLANG_OK && "Failed to get vertex entry point");

	PEntryPoint fragmentEntryPoint;
	result = module->getDefinedEntryPoint(1, fragmentEntryPoint.writeRef());
	assert(result == SLANG_OK && "Failed to get fragment entry point");

	PComponent composite;
	Vector<slang::IComponentType *> components = { module.get(), vertexEntryPoint.get(), fragmentEntryPoint.get() };
	session->createCompositeComponentType(components.data(), static_cast<SlangInt>(components.size()), composite.writeRef(), diagnostics.writeRef());

	PComponent program;
	composite->link(program.writeRef(), diagnostics.writeRef());

	PBlob vertexCode, fragmentCode;
	program->getEntryPointCode(0, 0, vertexCode.writeRef(), diagnostics.writeRef());
	program->getEntryPointCode(1, 0, fragmentCode.writeRef(), diagnostics.writeRef());

	vk::ShaderModuleCreateInfo vertexShaderCreateInfo = vk::ShaderModuleCreateInfo()
		.setPCode(reinterpret_cast<const u32 *>(vertexCode->getBufferPointer()))
		.setCodeSize(vertexCode->getBufferSize());
	vertexShaderModule = device->createShaderModuleUnique(vertexShaderCreateInfo);

	{
		std::ofstream vertexFile(GX_PROJECT_DIRECTORY "vertex.spv", std::ios::binary);
		vertexFile.write(reinterpret_cast<const char *>(vertexCode->getBufferPointer()), vertexCode->getBufferSize());
		vertexFile.close();
	}

	vk::ShaderModuleCreateInfo fragmentShaderCreateInfo = vk::ShaderModuleCreateInfo()
		.setPCode(reinterpret_cast<const u32 *>(fragmentCode->getBufferPointer()))
		.setCodeSize(fragmentCode->getBufferSize());
	fragmentShaderModule = device->createShaderModuleUnique(fragmentShaderCreateInfo);

	{
		std::ofstream fragmentFile(GX_PROJECT_DIRECTORY "fragment.spv", std::ios::binary);
		fragmentFile.write(reinterpret_cast<const char *>(fragmentCode->getBufferPointer()), fragmentCode->getBufferSize());
		fragmentFile.close();
	}
}

void PushDataApp::CreatePipeline()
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
		.setViewportCount(1)
		.setPScissors(&swapchainScissor)
		.setScissorCount(1);

	vk::PipelineInputAssemblyStateCreateInfo	inputAssembly = Default<vk::PipelineInputAssemblyStateCreateInfo>();
	vk::PipelineTessellationStateCreateInfo		tessellation = Default<vk::PipelineTessellationStateCreateInfo>();
	vk::PipelineMultisampleStateCreateInfo		multisample = Default<vk::PipelineMultisampleStateCreateInfo>();
	vk::PipelineRasterizationStateCreateInfo	rasterization = Default<vk::PipelineRasterizationStateCreateInfo>()
		.setDepthClampEnable(false)
		.setPolygonMode(vk::PolygonMode::eFill)
		.setCullMode(vk::CullModeFlagBits::eNone);

	vk::PipelineDepthStencilStateCreateInfo		depthStencil = Default<vk::PipelineDepthStencilStateCreateInfo>();

	vk::PipelineColorBlendAttachmentState colorBlendAttachment = Default<vk::PipelineColorBlendAttachmentState>()
		.setColorWriteMask(vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA)
		.setBlendEnable(false);

	vk::PipelineColorBlendStateCreateInfo		colorBlend = Default<vk::PipelineColorBlendStateCreateInfo>()
		.setAttachments(colorBlendAttachment);

	vk::DynamicState states[] = { vk::DynamicState::eViewport, vk::DynamicState::eScissor };
	vk::PipelineDynamicStateCreateInfo			dynamicState = Default<vk::PipelineDynamicStateCreateInfo>()
		.setDynamicStates(states);

	vk::Format format = swapchainFormat.format;

	vk::PipelineRenderingCreateInfo pipelineRendering = vk::PipelineRenderingCreateInfo()
		.setColorAttachmentCount(1)
		.setPColorAttachmentFormats(&format)
		.setViewMask(0);

	vk::PipelineCreateFlags2CreateInfo pipelineCreateFlags2 = vk::PipelineCreateFlags2CreateInfo()
		.setPNext(&pipelineRendering)
		.setFlags(vk::PipelineCreateFlagBits2::eDescriptorHeapEXT);

	vk::GraphicsPipelineCreateInfo pipelineCreateInfo = vk::GraphicsPipelineCreateInfo()
		.setPNext(&pipelineCreateFlags2)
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
		.setLayout(VK_NULL_HANDLE)
		.setRenderPass(VK_NULL_HANDLE) // Set your render pass here
		.setSubpass(0);

	pipeline = device->createGraphicsPipelineUnique(VK_NULL_HANDLE, pipelineCreateInfo).value;
}

#define RED 255,255,0,0
#define GRN 255,0,255,0
#define BLU 255,0,0,255
#define GRY 255,128,128

void PushDataApp::CreateImage()
{
	u8 imageData[] = {
		BLU, GRY, BLU, GRY,
		GRY, BLU, GRY, BLU,
		BLU, GRY, BLU, GRY,
		GRY, BLU, GRY, BLU
	}; // RGBA Red

	vk::ImageCreateInfo imageCreateInfo = vk::ImageCreateInfo()
		.setImageType(vk::ImageType::e2D)
		.setFormat(vk::Format::eR8G8B8A8Unorm)
		.setExtent(vk::Extent3D(4, 4, 1))
		.setMipLevels(1)
		.setArrayLayers(1)
		.setSamples(vk::SampleCountFlagBits::e1)
		.setTiling(vk::ImageTiling::eOptimal)
		.setUsage(vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled)
		.setSharingMode(vk::SharingMode::eExclusive)
		.setInitialLayout(vk::ImageLayout::eUndefined);

	vma::AllocationCreateInfo allocCreateInfo = vma::AllocationCreateInfo()
		.setUsage(vma::MemoryUsage::eGpuOnly)
		.setFlags(vma::AllocationCreateFlagBits::eMapped | vma::AllocationCreateFlagBits::eHostAccessSequentialWrite);

	auto imageAlloc = allocator->createImage(imageCreateInfo, allocCreateInfo);
	imageAllocation = imageAlloc.first;
	image = imageAlloc.second;

	imageViewCreateInfo = vk::ImageViewCreateInfo()
		.setImage(image)
		.setViewType(vk::ImageViewType::e2D)
		.setFormat(vk::Format::eR8G8B8A8Unorm)
		.setSubresourceRange(vk::ImageSubresourceRange()
			.setAspectMask(vk::ImageAspectFlagBits::eColor)
			.setBaseMipLevel(0)
			.setLevelCount(1)
			.setBaseArrayLayer(0)
			.setLayerCount(1));
	
	transitionCommand = std::move(device->allocateCommandBuffersUnique(vk::CommandBufferAllocateInfo()
		.setCommandPool(*graphicsCommandPool)
		.setLevel(vk::CommandBufferLevel::ePrimary)
		.setCommandBufferCount(1))[0]);

	vk::CommandBufferBeginInfo beginInfo = vk::CommandBufferBeginInfo()
		.setFlags(vk::CommandBufferUsageFlagBits::eOneTimeSubmit);

	{
		vk::BufferCreateInfo bufferCreateInfo = vk::BufferCreateInfo()
			.setSize(sizeof(imageData))
			.setUsage(vk::BufferUsageFlagBits::eTransferSrc)
			.setSharingMode(vk::SharingMode::eExclusive);
		vma::AllocationCreateInfo allocCreateInfo = vma::AllocationCreateInfo()
			.setUsage(vma::MemoryUsage::eCpuToGpu)
			.setFlags(vma::AllocationCreateFlagBits::eMapped | vma::AllocationCreateFlagBits::eHostAccessSequentialWrite);
		auto bufferAlloc = allocator->createBuffer(bufferCreateInfo, allocCreateInfo);
		*stagingBufferAllocation = std::move(bufferAlloc.first);
		*stagingBuffer = std::move(bufferAlloc.second);
		std::memcpy(allocator->getAllocationInfo(*stagingBufferAllocation).pMappedData, imageData, sizeof(imageData));
	}

	transitionCommand->begin(beginInfo);
	{
		vk::ImageMemoryBarrier2 imageMemoryBarrier = vk::ImageMemoryBarrier2()
			.setSrcStageMask(vk::PipelineStageFlagBits2::eNone)
			.setDstStageMask(vk::PipelineStageFlagBits2::eTransfer)
			.setSrcAccessMask(vk::AccessFlagBits2::eNone)
			.setDstAccessMask(vk::AccessFlagBits2::eTransferWrite)
			.setOldLayout(vk::ImageLayout::eUndefined)
			.setNewLayout(vk::ImageLayout::eTransferDstOptimal)
			.setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
			.setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
			.setImage(image)
			.setSubresourceRange(vk::ImageSubresourceRange()
				.setAspectMask(vk::ImageAspectFlagBits::eColor)
				.setBaseMipLevel(0)
				.setLevelCount(1)
				.setBaseArrayLayer(0)
				.setLayerCount(1));

		vk::DependencyInfo dependencyInfo = vk::DependencyInfo()
			.setPImageMemoryBarriers(&imageMemoryBarrier)
			.setImageMemoryBarrierCount(1);

		transitionCommand->pipelineBarrier2(dependencyInfo);
	}

	vk::BufferImageCopy2 bufferImageCopy2 = vk::BufferImageCopy2()
		.setBufferOffset(0)
		.setBufferRowLength(4)
		.setBufferImageHeight(4)
		.setImageSubresource(vk::ImageSubresourceLayers()
			.setAspectMask(vk::ImageAspectFlagBits::eColor)
			.setMipLevel(0)
			.setBaseArrayLayer(0)
			.setLayerCount(1))
		.setImageOffset(vk::Offset3D(0, 0, 0))
		.setImageExtent(vk::Extent3D(4, 4, 1));

	vk::CopyBufferToImageInfo2 copyBufferToImageInfo = vk::CopyBufferToImageInfo2()
		.setSrcBuffer(*stagingBuffer)
		.setDstImage(image)
		.setDstImageLayout(vk::ImageLayout::eTransferDstOptimal)
		.setRegionCount(1)
		.setPRegions(&bufferImageCopy2);

	transitionCommand->copyBufferToImage2(copyBufferToImageInfo);
	{
		vk::ImageMemoryBarrier2 imageMemoryBarrier = vk::ImageMemoryBarrier2()
			.setSrcStageMask(vk::PipelineStageFlagBits2::eTransfer)
			.setDstStageMask(vk::PipelineStageFlagBits2::eFragmentShader)
			.setSrcAccessMask(vk::AccessFlagBits2::eTransferWrite)
			.setDstAccessMask(vk::AccessFlagBits2::eShaderRead)
			.setOldLayout(vk::ImageLayout::eTransferDstOptimal)
			.setNewLayout(vk::ImageLayout::eShaderReadOnlyOptimal)
			.setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
			.setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
			.setImage(image)
			.setSubresourceRange(vk::ImageSubresourceRange()
				.setAspectMask(vk::ImageAspectFlagBits::eColor)
				.setBaseMipLevel(0)
				.setLevelCount(1)
				.setBaseArrayLayer(0)
				.setLayerCount(1));

		vk::DependencyInfo dependencyInfo = vk::DependencyInfo()
			.setPImageMemoryBarriers(&imageMemoryBarrier)
			.setImageMemoryBarrierCount(1);

		transitionCommand->pipelineBarrier2(dependencyInfo);
	}
	transitionCommand->end();

	vk::CommandBufferSubmitInfo cbsi = vk::CommandBufferSubmitInfo()
		.setCommandBuffer(*transitionCommand)
		.setDeviceMask(0);

	graphicsQueues.back().submit2(vk::SubmitInfo2()
		.setPCommandBufferInfos(&cbsi)
		.setCommandBufferInfoCount(1));
}

void PushDataApp::CreateResourceBuffer()
{
	resourceHeapSize =
		AlignedSize(heapProperties.imageDescriptorSize, heapProperties.imageDescriptorAlignment) +
		heapProperties.minResourceHeapReservedRange;

	vk::BufferCreateInfo bufferCreateInfo = vk::BufferCreateInfo()
		.setUsage(vk::BufferUsageFlagBits::eDescriptorHeapEXT | vk::BufferUsageFlagBits::eShaderDeviceAddress)
		.setSharingMode(vk::SharingMode::eExclusive)
		.setSize(resourceHeapSize);

	vma::AllocationCreateInfo allocCreateInfo = vma::AllocationCreateInfo()
		.setFlags(vma::AllocationCreateFlagBits::eMapped | vma::AllocationCreateFlagBits::eHostAccessSequentialWrite)
		.setMinAlignment(heapProperties.resourceHeapAlignment)
		.setUsage(vma::MemoryUsage::eAuto);

	auto bufferAlloc = allocator->createBuffer(bufferCreateInfo, allocCreateInfo);
	resourceBufferAllocation = bufferAlloc.first;
	resourceBuffer = bufferAlloc.second;

	resourceHeapAddress = device->getBufferAddress(vk::BufferDeviceAddressInfo()
		.setBuffer(resourceBuffer));

	resourceHeap = allocator->getAllocationInfo(resourceBufferAllocation).pMappedData;

	vk::ImageViewCreateInfo imageViewCI = vk::ImageViewCreateInfo()
		.setImage(image)
		.setFormat(vk::Format::eR8G8B8A8Unorm)
		.setViewType(vk::ImageViewType::e2D)
		.setComponents(vk::ComponentMapping()
			.setR(vk::ComponentSwizzle::eA)
			.setG(vk::ComponentSwizzle::eB)
			.setB(vk::ComponentSwizzle::eG)
			.setA(vk::ComponentSwizzle::eR))
		.setSubresourceRange(vk::ImageSubresourceRange()
			.setAspectMask(vk::ImageAspectFlagBits::eColor)
			.setBaseMipLevel(0)
			.setLevelCount(1)
			.setBaseArrayLayer(0)
			.setLayerCount(1));

	vk::ImageDescriptorInfoEXT imageDescriptorInfo = vk::ImageDescriptorInfoEXT()
		.setPView(&imageViewCI)
		.setLayout(vk::ImageLayout::eShaderReadOnlyOptimal);

	vk::ResourceDescriptorInfoEXT resourceDescriptorInfo = vk::ResourceDescriptorInfoEXT()
		.setType(vk::DescriptorType::eSampledImage)
		.setData(vk::ResourceDescriptorDataEXT()
			.setPImage(&imageDescriptorInfo));

	u8 *b = new u8[resourceHeapSize];
	
	vk::HostAddressRangeEXT host = vk::HostAddressRangeEXT()
		.setSize(resourceHeapSize)
		.setAddress(b);

	device->writeResourceDescriptorsEXT({ resourceDescriptorInfo }, { host });
	std::memcpy(resourceHeap, b, resourceHeapSize);
	
	delete[] b;
}

void PushDataApp::CreateSampleBuffer()
{
	sampleHeapSize = heapProperties.samplerDescriptorSize + heapProperties.minSamplerHeapReservedRange;

	vk::BufferCreateInfo bufferCreateInfo = vk::BufferCreateInfo()
		.setUsage(vk::BufferUsageFlagBits::eDescriptorHeapEXT | vk::BufferUsageFlagBits::eShaderDeviceAddress)
		.setSharingMode(vk::SharingMode::eExclusive)
		.setSize(sampleHeapSize);

	vma::AllocationCreateInfo allocCreateInfo = vma::AllocationCreateInfo()
		.setFlags(vma::AllocationCreateFlagBits::eMapped | vma::AllocationCreateFlagBits::eHostAccessSequentialWrite)
		.setMinAlignment(heapProperties.samplerHeapAlignment)
		.setUsage(vma::MemoryUsage::eAuto);

	auto bufferAlloc = allocator->createBuffer(bufferCreateInfo, allocCreateInfo);
	sampleBufferAllocation = bufferAlloc.first;
	sampleBuffer = bufferAlloc.second;

	sampleHeapAddress = device->getBufferAddress(vk::BufferDeviceAddressInfo()
		.setBuffer(sampleBuffer));

	sampleHeap = allocator->getAllocationInfo(sampleBufferAllocation).pMappedData;

	//vk::WriteSamplerHeap

	vk::SamplerCreateInfo samplerCI = vk::SamplerCreateInfo()
		.setAddressModeU(vk::SamplerAddressMode::eRepeat)
		.setAddressModeV(vk::SamplerAddressMode::eRepeat)
		.setAddressModeW(vk::SamplerAddressMode::eRepeat)
		.setMagFilter(vk::Filter::eNearest)
		.setMinFilter(vk::Filter::eNearest);

	u8 *b = new u8[sampleHeapSize];
	vk::HostAddressRangeEXT host = vk::HostAddressRangeEXT()
		.setSize(sampleHeapSize)
		.setAddress(b);

	device->writeSamplerDescriptorsEXT({ samplerCI }, { host });
	std::memcpy(sampleHeap, b, sampleHeapSize);

	delete[] b;
}
