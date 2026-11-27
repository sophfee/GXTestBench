#include "App.hpp"

#include <SDL2/SDL_vulkan.h>

#include <ranges>
#include "Assert.hpp"
#include "Default.hpp"

using namespace GX;

App::~App()
{
	SDL_HideWindow(window);
	device->waitIdle();

	for (vk::UniqueImageView &imageView : swapchainImageViews)
		imageView.reset();

	ReleaseFrameResources();

	device->destroySwapchainKHR(*swapchain);
	swapchain.reset();

	instance->destroySurfaceKHR(surface);

	SDL_DestroyWindow(window);

	graphicsCommandPool.reset();
	device.reset();
	instance.reset();
}

#pragma region Init

void App::Init()
{
	InitWindow();
	InitInstance();
	InitSurface();
	InitDevice();
	InitAllocator();
	InitSwapchain();
	PostInit();
	SDL_ShowWindow(window);
}
#pragma endregion
#pragma region Window

void App::InitWindow()
{
	if (SDL_Init(SDL_INIT_VIDEO) != 0)
		throw std::runtime_error("Could not initialize SDL.");

	u32 width, height;
	GetWindowStartingSize(width, height);
	window = SDL_CreateWindow("GXTestBench", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		width, height, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN);
}

void App::GetWindowStartingSize(u32 &width, u32 &height)
{
	width = 1280;
	height = 720;
}

#pragma endregion
#pragma region Instance

void App::InitInstance()
{

	VULKAN_HPP_DEFAULT_DISPATCHER.init();

	Vector<const char *> extensions;

	u32 extensionCount = 0;
	const char **ppExtensions = nullptr;

	if (SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, ppExtensions) != SDL_TRUE)
		throw std::runtime_error("Could not get Vulkan instance extensions.");

	extensions.resize(extensionCount);

	if (SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, extensions.data()) != SDL_TRUE)
		throw std::runtime_error("Could not get Vulkan instance extensions.");

	Vector<const char *> layers;

	Vector<String> instanceExtensions;
	GetInstanceExtensions(instanceExtensions);

	for (const String &extension : instanceExtensions)
		extensions.push_back(extension.c_str());

	Vector<String> instanceLayers;
	GetInstanceLayers(instanceLayers);
	
	for (const String &layer : instanceLayers)
		layers.push_back(layer.c_str());

	vk::ApplicationInfo appInfo;
	GetApplicationInfo(appInfo);

	vk::InstanceCreateInfo createInfo = vk::InstanceCreateInfo()
		.setPEnabledExtensionNames(extensions)
		.setPEnabledLayerNames(layers)
		.setPApplicationInfo(&appInfo);

	PreCreateInstance(createInfo);
	
	instance = vk::createInstanceUnique(createInfo);
	VULKAN_HPP_DEFAULT_DISPATCHER.init(instance.get());

	PostCreateInstance();
}
inline void App::GetApplicationInfo(vk::ApplicationInfo &mAppInfo)
{
	mAppInfo = vk::ApplicationInfo()
		.setPApplicationName("GXTestBench")
		.setApplicationVersion(1)
		.setPEngineName("GXTestBench")
		.setEngineVersion(1)
		.setApiVersion(VK_API_VERSION_1_4);
}

inline void App::GetDeviceExtensions(Vector<String> &extensions)
{
	extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
}

inline void App::GetInstanceLayers(Vector<String> &layers)
{
	layers.push_back("VK_LAYER_KHRONOS_synchronization2");
	layers.push_back("VK_LAYER_KHRONOS_validation");
}

inline void App::GetInstanceExtensions(Vector<String> &extensions)
{
	extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
	extensions.push_back(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
}

#pragma endregion
#pragma region Surface
void App::InitSurface()
{
	VkSurfaceKHR sdlSurface;
	SDL_Vulkan_CreateSurface(window, instance.get(), &sdlSurface);
	*(VkSurfaceKHR *)&surface = sdlSurface;
}
#pragma endregion
#pragma region Physical Device

f64 App::ScorePhysicalDevice(vk::PhysicalDevice const &candidatePhysicalDevice)
{
	vk::PhysicalDeviceProperties properties = candidatePhysicalDevice.getProperties();
	f64 score = 0.0;

	score += properties.limits.maxImageDimension2D;
	
	if (properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu)
		score *= 1000.0;

	return score;
}

#pragma endregion
#pragma region Device
void App::InitDevice()
{
	{
		Vector<vk::PhysicalDevice> physicalDevices = instance->enumeratePhysicalDevices();
		f64 bestScore = 0.0;

		for (const vk::PhysicalDevice &candidatePhysicalDevice : physicalDevices)
		{
			f64 score = ScorePhysicalDevice(candidatePhysicalDevice);
			if (score > bestScore)
			{
				bestScore = score;
				physicalDevice = candidatePhysicalDevice;
			}
		}
	}

	vk::PhysicalDeviceProperties2 properties2;
	QueryPhysicalDeviceProperties(properties2);
	physicalDevice.getProperties2(&properties2); // chaining requires this.

	vk::PhysicalDeviceVulkan11Features features11 = vk::PhysicalDeviceVulkan11Features();
	vk::PhysicalDeviceVulkan12Features features12 = vk::PhysicalDeviceVulkan12Features()
		.setPNext(&features11);
	vk::PhysicalDeviceVulkan13Features features13 = vk::PhysicalDeviceVulkan13Features()
		.setPNext(&features12);
	vk::PhysicalDeviceVulkan14Features features14 = vk::PhysicalDeviceVulkan14Features()
		.setPNext(&features13)
		.setPushDescriptor(true);

	vk::PhysicalDeviceFeatures2 features2 = vk::PhysicalDeviceFeatures2().setPNext(&features14);
	physicalDevice.getFeatures2(&features2); // chaining requires this.

	features12 = features12
		.setDescriptorIndexing(true)
		.setRuntimeDescriptorArray(true)
		.setDescriptorBindingPartiallyBound(true)
		.setDescriptorBindingVariableDescriptorCount(true)
		.setDescriptorBindingSampledImageUpdateAfterBind(true)
		.setDescriptorBindingStorageImageUpdateAfterBind(true)
		.setDescriptorBindingStorageBufferUpdateAfterBind(true)
		.setDescriptorBindingUniformBufferUpdateAfterBind(true);

	vk::PhysicalDeviceShaderUntypedPointersFeaturesKHR shaderUntypedPointers = vk::PhysicalDeviceShaderUntypedPointersFeaturesKHR()
		.setPNext(nullptr)
		.setShaderUntypedPointers(true);

	vk::PhysicalDeviceDescriptorHeapFeaturesEXT descriptorHeapFeatures = vk::PhysicalDeviceDescriptorHeapFeaturesEXT()
		.setPNext(&shaderUntypedPointers)
		.setDescriptorHeap(true);

	features11 = features11.setPNext(&descriptorHeapFeatures);

	Vector<const char *> extensions;
	Vector<String> deviceExtensions;

	GetDeviceExtensions(deviceExtensions);
	for (const String &extension : deviceExtensions)
		extensions.push_back(extension.c_str());

	Vector<const char *> layers;
	Vector<String> deviceLayers;

	GetDeviceLayers(deviceLayers);
	for (const String &layer : deviceLayers)
		layers.push_back(layer.c_str());

	Vector<vk::DeviceQueueCreateInfo> queueCreateInfos;
	u32 graphicsFamily = 0, computeFamily = 0, transferFamily = 0;
	bool foundGraphicsFamily = false, foundComputeFamily = false, foundTransferFamily = false;
	u32 graphicsQueueCount = 0, computeQueueCount = 0, transferQueueCount = 0;
	Vector<Vector<f32>> queuePriority; // Keep it persistent because it seems to forget.

	const Vector<vk::QueueFamilyProperties> &queueFamilies = physicalDevice.getQueueFamilyProperties();
	for (size_t i = 0; i < queueFamilies.size(); ++i)
	{
		Vector<f32> &priorities = queuePriority.emplace_back(queueFamilies[i].queueCount, 1.0f);

		const vk::QueueFamilyProperties &queueFamilyProperties = queueFamilies[i];
		vk::DeviceQueueCreateInfo deviceQueueCreateInfo = vk::DeviceQueueCreateInfo()
			.setQueueFamilyIndex(i)
			.setQueueCount(queueFamilyProperties.queueCount)
			.setQueuePriorities(priorities);

		if (queueFamilyProperties.queueFlags & vk::QueueFlagBits::eGraphics && !foundGraphicsFamily)
		{
			graphicsFamily = i;
			foundGraphicsFamily = true;
			queueCreateInfos.push_back(deviceQueueCreateInfo);
			continue;
		}

		if (queueFamilyProperties.queueFlags & vk::QueueFlagBits::eCompute && !foundComputeFamily)
		{
			computeFamily = i;
			foundComputeFamily = true;
			queueCreateInfos.push_back(deviceQueueCreateInfo);
			continue;
		}

		if (queueFamilyProperties.queueFlags & vk::QueueFlagBits::eTransfer && !foundTransferFamily)
		{
			transferFamily = i;
			foundTransferFamily = true;
			queueCreateInfos.push_back(deviceQueueCreateInfo);
		}
	}

	vk::DeviceCreateInfo createInfo = vk::DeviceCreateInfo()
		.setPNext(&features2)
		.setQueueCreateInfos(queueCreateInfos)
		.setPEnabledLayerNames(layers)
		.setPEnabledExtensionNames(extensions);

	PreCreateDevice(createInfo);

	device = physicalDevice.createDeviceUnique(createInfo);
	VULKAN_HPP_DEFAULT_DISPATCHER.init(device.get());

	PostCreateDevice();

	for (const vk::DeviceQueueCreateInfo &queueCreateInfo : queueCreateInfos)
	{
		vk::Queue queue = device->getQueue(queueCreateInfo.queueFamilyIndex, 0);

		if (queueCreateInfo.queueFamilyIndex == graphicsFamily)
			for (s32 i = 0; i < queueCreateInfo.queueCount; ++i)
				graphicsQueues.push_back(
					device->getQueue2(vk::DeviceQueueInfo2()
						.setQueueFamilyIndex(queueCreateInfo.queueFamilyIndex)
						.setQueueIndex(i)));
		else if (queueCreateInfo.queueFamilyIndex == computeFamily)
			for (s32 i = 0; i < queueCreateInfo.queueCount; ++i)
				computeQueues.push_back(
					device->getQueue2(vk::DeviceQueueInfo2()
						.setQueueFamilyIndex(queueCreateInfo.queueFamilyIndex)
						.setQueueIndex(i)));
		else if (queueCreateInfo.queueFamilyIndex == transferFamily)
			for (s32 i = 0; i < queueCreateInfo.queueCount; ++i)
				transferQueues.push_back(
					device->getQueue2(vk::DeviceQueueInfo2()
						.setQueueFamilyIndex(queueCreateInfo.queueFamilyIndex)
						.setQueueIndex(i)));
	}

	vk::CommandPoolCreateInfo commandPoolCreateInfo = vk::CommandPoolCreateInfo()
		.setFlags(vk::CommandPoolCreateFlagBits::eResetCommandBuffer)
		.setQueueFamilyIndex(graphicsFamily);
	
	graphicsCommandPool = device->createCommandPoolUnique(commandPoolCreateInfo);

	queuePriority.clear(); // Not needed just uses up memory.
}
#pragma endregion
#pragma region Allocator
void App::InitAllocator()
{
	vma::VulkanFunctions vulkanFunctions = vma::VulkanFunctions()
		.setVkGetInstanceProcAddr(vkGetInstanceProcAddr)
		.setVkGetDeviceProcAddr(vkGetDeviceProcAddr)
		.setVkGetPhysicalDeviceProperties(vkGetPhysicalDeviceProperties)
		.setVkGetPhysicalDeviceMemoryProperties(vkGetPhysicalDeviceMemoryProperties)
		.setVkAllocateMemory(vkAllocateMemory)
		.setVkFreeMemory(vkFreeMemory)
		.setVkMapMemory(vkMapMemory)
		.setVkUnmapMemory(vkUnmapMemory)
		.setVkFlushMappedMemoryRanges(vkFlushMappedMemoryRanges)
		.setVkInvalidateMappedMemoryRanges(vkInvalidateMappedMemoryRanges)
		.setVkBindBufferMemory(vkBindBufferMemory)
		.setVkBindImageMemory(vkBindImageMemory)
		.setVkGetBufferMemoryRequirements(vkGetBufferMemoryRequirements)
		.setVkGetImageMemoryRequirements(vkGetImageMemoryRequirements)
		.setVkCreateBuffer(vkCreateBuffer)
		.setVkDestroyBuffer(vkDestroyBuffer)
		.setVkCreateImage(vkCreateImage)
		.setVkDestroyImage(vkDestroyImage)
		.setVkCmdCopyBuffer(vkCmdCopyBuffer);

	allocator = vma::createAllocatorUnique(vma::AllocatorCreateInfo()
		.setFlags(vma::AllocatorCreateFlagBits::eBufferDeviceAddress)
		.setInstance(*instance)
		.setPhysicalDevice(physicalDevice)
		.setDevice(*device)
		.setPVulkanFunctions(&vulkanFunctions));
}
#pragma endregion
#pragma region Swapchain
void App::InitSwapchain()
{
	// Clear any existing swapchain image views before creating a new swapchain.
	ReleaseFrameResources();

	vk::SurfaceCapabilitiesKHR caps = physicalDevice.getSurfaceCapabilitiesKHR(surface);

	std::vector<vk::SurfaceFormat2KHR> formats = physicalDevice.getSurfaceFormats2KHR(surface);
	const vk::SurfaceFormat2KHR &format = PickSwapChainFormat(formats);

	swapchainFormat = format.surfaceFormat;

	vk::SwapchainCreateInfoKHR createInfo = vk::SwapchainCreateInfoKHR()
		.setImageArrayLayers(1)
		.setImageColorSpace(format.surfaceFormat.colorSpace)
		.setImageFormat(format.surfaceFormat.format)
		.setImageExtent(caps.currentExtent)
		.setImageSharingMode(vk::SharingMode::eExclusive)
		.setImageUsage(vk::ImageUsageFlagBits::eColorAttachment)
		.setOldSwapchain(*swapchain)
		.setMinImageCount(caps.minImageCount)
		.setSurface(surface);

	vk::UniqueSwapchainKHR oldSwapchain = std::move(swapchain);
	swapchain = device->createSwapchainKHRUnique(createInfo);
	swapchainImages = device->getSwapchainImagesKHR(*swapchain);

	swapchainExtent = caps.currentExtent;
	swapchainViewport = vk::Viewport()
		.setX(0.0f)
		.setY(0.0f)
		.setWidth(static_cast<f32>(swapchainExtent.width))
		.setHeight(static_cast<f32>(swapchainExtent.height))
		.setMinDepth(0.0f)
		.setMaxDepth(1.0f);

	swapchainScissor  = vk::Rect2D()
		.setOffset(vk::Offset2D(0, 0))
		.setExtent(swapchainExtent);

	CreateFrameResources();

	oldSwapchain.reset();
}

vk::SurfaceFormat2KHR const &App::PickSwapChainFormat(Vector<vk::SurfaceFormat2KHR> const &candidates)
{
	constexpr vk::Format preferredFormats[] = {
		vk::Format::eR8G8B8A8Srgb,
		vk::Format::eB8G8R8A8Srgb,
		vk::Format::eR8G8B8Srgb,
		vk::Format::eB8G8R8Srgb,
		vk::Format::eR8G8B8A8Unorm,
		vk::Format::eB8G8R8A8Unorm,
		vk::Format::eR8G8B8Unorm,
		vk::Format::eB8G8R8Unorm
	};

	auto filterPredicate = [](const vk::SurfaceFormat2KHR &format, const vk::Format &preferredFormat)
	{
		return format.surfaceFormat.format == preferredFormat;
	};

	auto compatibleFormats = candidates | std::views::filter([&](const vk::SurfaceFormat2KHR &surfaceFormat)
	{
		return std::ranges::any_of(preferredFormats, [&](const vk::Format &preferredFormat)
		{
			return surfaceFormat.surfaceFormat.format == preferredFormat;
		});
	});

	if (!compatibleFormats.empty())
		return *compatibleFormats.begin();

	LogWarn("No preferred swapchain format found. Using first available format: " + vk::to_string(candidates[0].surfaceFormat.format));

	return candidates[0];
}

/*
vk::Pipeline App::CreatePipeline(
	vk::PipelineLayout layout,
	std::optional<vk::PipelineCreateFlags> flags,
	std::optional<vk::PipelineCreateFlags2> flags2,
	std::optional<Vector<vk::PipelineShaderStageCreateInfo>> const &shaderStages,
	std::optional<vk::PipelineVertexInputStateCreateInfo> const &vertexInput,
	std::optional<vk::PipelineViewportStateCreateInfo> const &viewportState,
	std::optional<vk::PipelineInputAssemblyStateCreateInfo> const &inputAssembly,
	std::optional<vk::PipelineTessellationStateCreateInfo> const &tessellation,
	std::optional<vk::PipelineMultisampleStateCreateInfo> const &multisample,
	std::optional<vk::PipelineRasterizationStateCreateInfo> const &rasterization,
	std::optional<vk::PipelineDepthStencilStateCreateInfo> const &depthStencil,
	std::optional<vk::PipelineColorBlendStateCreateInfo> const &colorBlend,
	std::optional<vk::PipelineDynamicStateCreateInfo> const &dynamicState
)
{
	vk::PipelineCreateFlags2CreateInfo pipelineFlags2 = vk::PipelineCreateFlags2CreateInfo();
	if (flags2.get() != nullptr)
		pipelineFlags2.setFlags(*flags2);

	vk::GraphicsPipelineCreateInfo pipelineInfo = vk::GraphicsPipelineCreateInfo()
		.setPNext(flags2)
		.setFlags(flags.get() != nullptr ? *flags.get() : static_cast<vk::PipelineCreateFlagBits>(0))
		.setStages(*shaderStages)
		.setPVertexInputState(&(vertexInput.value_or(Default<vk::PipelineVertexInputStateCreateInfo>())))
		.setPInputAssemblyState(&*inputAssembly)
		.setPTessellationState(&*tessellation)
		.setPViewportState(&*viewportState)
		.setPRasterizationState(&*rasterization)
		.setPMultisampleState(&*multisample)
		.setPDepthStencilState(&*depthStencil)
		.setPColorBlendState(&*colorBlend)
		.setPDynamicState(&*dynamicState)
		.setLayout(layout);

	return device->createGraphicsPipeline(VK_NULL_HANDLE, pipelineInfo).value;
}
*/

void App::CreateFrameResources()
{
	for (const vk::Image &image : swapchainImages)
	{
		vk::ImageViewCreateInfo imageViewCreateInfo = vk::ImageViewCreateInfo()
			.setImage(image)
			.setViewType(vk::ImageViewType::e2D)
			.setFormat(swapchainFormat.format)
			.setSubresourceRange(vk::ImageSubresourceRange()
				.setAspectMask(vk::ImageAspectFlagBits::eColor)
				.setBaseMipLevel(0)
				.setLevelCount(1)
				.setBaseArrayLayer(0)
				.setLayerCount(1));
		swapchainImageViews.push_back(device->createImageViewUnique(imageViewCreateInfo));
	}

	Vector<vk::UniqueCommandBuffer> commandBuffers = device->allocateCommandBuffersUnique(vk::CommandBufferAllocateInfo()
		.setCommandPool(*graphicsCommandPool)
		.setLevel(vk::CommandBufferLevel::ePrimary)
		.setCommandBufferCount(static_cast<u32>(swapchainImages.size())));

	for (std::size_t i = 0; i < swapchainImages.size(); ++i)
	{
		vk::FenceCreateInfo fenceCreateInfo = vk::FenceCreateInfo()
			.setFlags(vk::FenceCreateFlagBits::eSignaled);

		vk::SemaphoreCreateInfo semaphoreCreateInfo = vk::SemaphoreCreateInfo();

		FrameResource frameResource{
			.commandBuffer = std::move(commandBuffers[i]),
		};

		for (u32 j = 0; j < graphicsQueues.size(); ++j)
		{
			frameResource.imageAvailableSemaphore.push_back(device->createSemaphoreUnique(semaphoreCreateInfo));
			frameResource.renderFinishedSemaphore.push_back(device->createSemaphoreUnique(semaphoreCreateInfo));
			frameResource.fence.push_back(device->createFenceUnique(fenceCreateInfo));
		}

		frameResources.push_back(std::move(frameResource));
	}
}
void App::ReleaseFrameResources()
{
	swapchainImageViews.clear();

	for (FrameResource &frameResource : frameResources)
	{
		Vector<vk::Fence> fences(frameResource.fence.size());
		for (size_t i = 0; i < frameResource.fence.size(); ++i)
			fences[i] = *frameResource.fence[i];
		vk::detail::resultCheck(device->waitForFences(fences, true, std::numeric_limits<u64>::max()), "Failed to wait for fences.");
		for (size_t i = 0; i < frameResource.imageAvailableSemaphore.size(); ++i)
		{
			frameResource.imageAvailableSemaphore[i].reset();
			frameResource.renderFinishedSemaphore[i].reset();
		}
		frameResource.commandBuffer.reset();
	}
	frameResources.clear();
}
#pragma endregion

inline void App::Event(SDL_Event const &event)
{
	switch (event.type)
	{
		case SDL_QUIT:
			std::cout << "SDL_QUIT event received. Exiting...\n";
			running = false;
			break;
	}
}

inline void App::Update(f64 deltaTime)
{
	SDL_Event e;
	while (SDL_PollEvent(&e))
	{
		Event(e);
	}
}

bool App::DrawFrame(u32 frameIndex, u32 queueIndex)
{
	const FrameResource &frameResource = frameResources[frameIndex % frameResources.size()];

	const vk::UniqueCommandBuffer &commandBuffer = frameResource.commandBuffer;
	const vk::UniqueSemaphore &imageAvailableSemaphore = frameResource.imageAvailableSemaphore[queueIndex];
	const vk::UniqueSemaphore &renderFinishedSemaphore = frameResource.renderFinishedSemaphore[queueIndex];
	const vk::UniqueFence &inFlightFence = frameResource.fence[queueIndex];

	vk::Result result = device->waitForFences(*inFlightFence, true, std::numeric_limits<u64>::max());

	switch (result)
	{
		case vk::Result::eSuccess:
			break;
		case vk::Result::eErrorDeviceLost:
			throw std::runtime_error("Device lost while waiting for fence.");
		case vk::Result::eSuboptimalKHR:
			LogInfo("Swapchain is suboptimal! Recreating...");
			InitSwapchain();
			return false; // Return early!
		default:
			throw std::runtime_error(std::format("Unexpected result while waiting for fence: {}", vk::to_string(result)));
	}

	device->resetFences(*inFlightFence);
	//commandBuffer->reset();

	commandBuffer->begin(vk::CommandBufferBeginInfo()
		.setFlags(vk::CommandBufferUsageFlagBits::eSimultaneousUse));
	//vk::CommandBufferUsageFlagBits::eOneTimeSubmit

	u32 imageIndex = device->acquireNextImage2KHR(vk::AcquireNextImageInfoKHR()
		.setTimeout(std::numeric_limits<u64>::max())
		.setDeviceMask(1)
		.setSwapchain(*swapchain)
		.setSemaphore(*imageAvailableSemaphore)).value;

	PreRender(frameIndex, imageIndex, queueIndex, frameResource);
	const vk::Image &image = swapchainImages[imageIndex];

	{ // Scoping here is utilized to minimize stack size.
		vk::ImageMemoryBarrier2 swapchainImageTransition = vk::ImageMemoryBarrier2()
			.setSrcStageMask(vk::PipelineStageFlagBits2::eBottomOfPipe)
			.setDstStageMask(vk::PipelineStageFlagBits2::eColorAttachmentOutput)
			.setSrcAccessMask(vk::AccessFlagBits2::eNone)
			.setDstAccessMask(vk::AccessFlagBits2::eColorAttachmentWrite)
			.setOldLayout(vk::ImageLayout::eUndefined) // Undefined is a safer option, it tells the driver that we really do not care what the previous contents of the image were, and that it can discard them. This is important for performance, as it allows the driver to avoid unnecessary work.
			.setNewLayout(vk::ImageLayout::eColorAttachmentOptimal)
			.setImage(image)
			.setSubresourceRange(vk::ImageSubresourceRange()
				.setAspectMask(vk::ImageAspectFlagBits::eColor)
				.setBaseMipLevel(0)
				.setLevelCount(1)
				.setBaseArrayLayer(0)
				.setLayerCount(1));

		commandBuffer->pipelineBarrier2(vk::DependencyInfo()
			.setImageMemoryBarriers(swapchainImageTransition));
	}

	vk::RenderingAttachmentInfo depthAttachmentInfo{};
	bool useDepthAttachment = GetDepthAttachmentInfo(frameIndex, imageIndex, depthAttachmentInfo);

	vk::RenderingAttachmentInfo stencilAttachmentInfo{};
	bool useStencilAttachment = GetStencilAttachmentInfo(frameIndex, imageIndex, stencilAttachmentInfo);

	vk::RenderingAttachmentInfo colorAttachmentInfo = vk::RenderingAttachmentInfo()
		.setImageView(*swapchainImageViews[imageIndex])
		.setImageLayout(vk::ImageLayout::eColorAttachmentOptimal)
		.setLoadOp(vk::AttachmentLoadOp::eClear)
		.setStoreOp(vk::AttachmentStoreOp::eStore)
		.setClearValue(vk::ClearValue()
			.setColor(vk::ClearColorValue()
				.setFloat32({ 0.0f, 0.0f, 0.0f, 1.0f })));

	vk::RenderingInfo renderingInfo = vk::RenderingInfo()
		.setRenderArea(swapchainScissor)
		.setLayerCount(1)
		.setColorAttachments({ colorAttachmentInfo })
		.setPDepthAttachment(useDepthAttachment ? &depthAttachmentInfo : nullptr)
		.setPStencilAttachment(useStencilAttachment ? &stencilAttachmentInfo : nullptr)
		.setViewMask(0);

	commandBuffer->beginRendering(renderingInfo);

	Render(frameIndex, imageIndex, queueIndex, frameResource);

	commandBuffer->endRendering();

	{ // Scoping here is utilized to minimize stack size.
		vk::ImageMemoryBarrier2 swapchainImageTransition = vk::ImageMemoryBarrier2()
			.setSrcStageMask(vk::PipelineStageFlagBits2::eColorAttachmentOutput)
			.setDstStageMask(vk::PipelineStageFlagBits2::eBottomOfPipe)
			.setSrcAccessMask(vk::AccessFlagBits2::eColorAttachmentWrite)
			.setDstAccessMask(vk::AccessFlagBits2::eNone)
			.setOldLayout(vk::ImageLayout::eColorAttachmentOptimal)
			.setNewLayout(vk::ImageLayout::ePresentSrcKHR)
			.setImage(image)
			.setSubresourceRange(vk::ImageSubresourceRange()
				.setAspectMask(vk::ImageAspectFlagBits::eColor)
				.setBaseMipLevel(0)
				.setLevelCount(1)
				.setBaseArrayLayer(0)
				.setLayerCount(1));

		commandBuffer->pipelineBarrier2(vk::DependencyInfo()
			.setImageMemoryBarriers(swapchainImageTransition));
	}

	PostRender(frameIndex, imageIndex, queueIndex, frameResource);
	commandBuffer->end();

	vk::CommandBufferSubmitInfo commandBufferSubmitInfo = vk::CommandBufferSubmitInfo()
		.setCommandBuffer(*commandBuffer)
		.setDeviceMask(1);
	;
	vk::SemaphoreSubmitInfo waitSemaphoreInfos[] = {
		vk::SemaphoreSubmitInfo()
			.setStageMask(vk::PipelineStageFlagBits2::eColorAttachmentOutput)
			.setSemaphore(*imageAvailableSemaphore)
			.setDeviceIndex(0)
	};

	vk::SemaphoreSubmitInfo signalSemaphoreInfos[] = {
		vk::SemaphoreSubmitInfo()
			.setSemaphore(*renderFinishedSemaphore)
			.setStageMask(vk::PipelineStageFlagBits2::eColorAttachmentOutput)
	};

	vk::SubmitInfo2 submitInfo = vk::SubmitInfo2()
		.setCommandBufferInfos(commandBufferSubmitInfo)
		.setWaitSemaphoreInfos(waitSemaphoreInfos)
		.setSignalSemaphoreInfos(signalSemaphoreInfos);

	graphicsQueues[queueIndex].submit2(submitInfo, *inFlightFence);

	result = graphicsQueues[queueIndex].presentKHR(vk::PresentInfoKHR()
		.setWaitSemaphores(*renderFinishedSemaphore)
		.setSwapchains(*swapchain)
			.setImageIndices(imageIndex));

	vk::detail::resultCheck(result, "Failed to present swapchain image.");

	return true;
}