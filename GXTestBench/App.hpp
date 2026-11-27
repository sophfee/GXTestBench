#pragma once

#include "Types.hpp"

#include <vulkan/vulkan.hpp>
#include <vma/vk_mem_alloc.hpp>

#include <SDL2/SDL.h>

#include <iostream>
#include <chrono>
#include <optional>

namespace GX
{
	namespace EXT
	{
		struct Swapchain
		{
			PFN_vkCreateSwapchainKHR vkCreateSwapchainKHR;
			PFN_vkDestroySwapchainKHR vkDestroySwapchainKHR;
			PFN_vkGetSwapchainImagesKHR vkGetSwapchainImagesKHR;
			PFN_vkAcquireNextImageKHR vkAcquireNextImageKHR;
			PFN_vkQueuePresentKHR vkQueuePresentKHR;
			PFN_vkGetDeviceGroupPresentCapabilitiesKHR vkGetDeviceGroupPresentCapabilitiesKHR;
			PFN_vkGetDeviceGroupSurfacePresentModesKHR vkGetDeviceGroupSurfacePresentModesKHR;
		};
	}

	class Environment;

	class App
	{
	public:
		Environment *env = nullptr;

		virtual ~App();

		virtual void Init();
		virtual void InitAllocator();
		virtual void InitSwapchain();

		// Window Hooks/Funcs
		virtual void InitWindow();
		virtual void GetWindowStartingSize(u32 &width, u32 &height);


		// Instance Hooks/Funcs
		virtual void InitInstance();
		virtual void GetApplicationInfo(vk::ApplicationInfo &appInfo);
		virtual void GetDeviceLayers(Vector<String> &layers) {}
		virtual void GetDeviceExtensions(Vector<String> &extensions);
		virtual void GetInstanceLayers(Vector<String> &layers);
		virtual void GetInstanceExtensions(Vector<String> &extensions);
		virtual void PreCreateInstance(vk::InstanceCreateInfo &ci) {}
		virtual void PostCreateInstance() {}

		// Surface Funcs
		virtual void InitSurface();

		// Physical Device Hooks/Funcs
		virtual void QueryPhysicalDeviceProperties(vk::PhysicalDeviceProperties2 &properties) {}
		virtual f64 ScorePhysicalDevice(vk::PhysicalDevice const &candidatePhysicalDevice);

		// Device Hooks/Funcs
		virtual void InitDevice();
		virtual void PreCreateDevice(vk::DeviceCreateInfo &ci) {}
		virtual void PostCreateDevice() {}

		// Allocator Hooks/Funcs
		virtual void PreCreateAllocator(vma::AllocatorCreateInfo &ci) {}
		virtual void PostCreateAllocator() {}

		// Swapchain Hooks/Funcs
		virtual vk::SurfaceFormat2KHR const& PickSwapChainFormat(Vector<vk::SurfaceFormat2KHR> const& candidates);
		virtual void PreCreateSwapchain(vk::SwapchainCreateInfoKHR &ci) {}
		virtual void PostCreateSwapchain() {}

		//	virtual vk::Pipeline CreatePipeline(
		//		vk::PipelineLayout layout,
		//		std::optional<vk::PipelineCreateFlags> flags,
		//		std::optional<vk::PipelineCreateFlags2> flags2,
		//		std::optional<Vector<vk::PipelineShaderStageCreateInfo>> const &shaderStages,
		//		std::optional<vk::PipelineVertexInputStateCreateInfo> const &vertexInput,
		//		std::optional<vk::PipelineViewportStateCreateInfo> const &viewportState,
		//		std::optional<vk::PipelineInputAssemblyStateCreateInfo> const &inputAssembly,
		//		std::optional<vk::PipelineTessellationStateCreateInfo> const &tessellation,
		//		std::optional<vk::PipelineMultisampleStateCreateInfo> const &multisample,
		//		std::optional<vk::PipelineRasterizationStateCreateInfo> const &rasterization,
		//		std::optional<vk::PipelineDepthStencilStateCreateInfo> const &depthStencil,
		//		std::optional<vk::PipelineColorBlendStateCreateInfo> const &colorBlend,
		//		std::optional<vk::PipelineDynamicStateCreateInfo> const &dynamicState
		//	);

		void CreateFrameResources();
		void ReleaseFrameResources();

		bool IsRunning() const { return running; }

		vk::UniqueInstance instance;
		vk::PhysicalDevice physicalDevice;
		vk::UniqueDevice device;
		vma::UniqueAllocator allocator;

		vk::SurfaceKHR surface;
		vk::UniqueSwapchainKHR swapchain;
		SDL_Window *window;

		Vector<vk::Queue> graphicsQueues;
		Vector<vk::Queue> computeQueues;
		Vector<vk::Queue> transferQueues;

		vk::UniqueCommandPool graphicsCommandPool;
		struct FrameResource
		{
			vk::UniqueCommandBuffer commandBuffer;
			Vector<vk::UniqueSemaphore> imageAvailableSemaphore;
			Vector<vk::UniqueSemaphore> renderFinishedSemaphore;
			Vector<vk::UniqueFence> fence;
		};
		Vector<FrameResource> frameResources;
		Vector<vk::Image> swapchainImages;
		Vector<vk::UniqueImageView> swapchainImageViews;

		u32 framesRendered = 0;

		std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
		std::chrono::time_point<std::chrono::high_resolution_clock> lastFrame;

		vk::SurfaceFormatKHR swapchainFormat;
		vk::Extent2D swapchainExtent;
		vk::Viewport swapchainViewport;
		vk::Rect2D swapchainScissor;
		
		std::atomic_bool running = true;

		// Actually useful hooks
		virtual void PostInit() {}

		virtual void Event(SDL_Event const &event);
		virtual void Update(f64 deltaTime);

		// If this is overridden, ensure that the base class Render is called, as it handles the frame resources and synchronization.
		// Return true if the frame was drawn, false if it was skipped (e.g. due to swapchain recreation).
		virtual bool DrawFrame(u32 frameIndex, u32 queueIndex);

		// Return true if used.
		virtual bool GetDepthAttachmentInfo(u32 frameIndex, u32 imageIndex, vk::RenderingAttachmentInfo &renderingAttachment) { return false; }
		// Return true if used.
		virtual bool GetStencilAttachmentInfo(u32 frameIndex, u32 imageIndex, vk::RenderingAttachmentInfo &renderingAttachment) { return false; }

		virtual void PreRender(u32 frameIndex, u32 imageIndex, u32 queueIndex, const FrameResource &frameResource) {}
		virtual void Render(u32 frameIndex, u32 imageIndex, u32 queueIndex, const FrameResource &frameResource) {}
		virtual void PostRender(u32 frameIndex, u32 imageIndex, u32 queueIndex, const FrameResource &frameResource) {}

		void LogInfo(String const &message)
		{
			::std::cout << "Info: " << message << '\n';
		}

		void LogWarn(String const &message)
		{
			::std::cout << "Warning: " << message << '\n';
		}

		void LogError(String const &message)
		{
			::std::cout << "Error: " << message << '\n';
		}
	};
}