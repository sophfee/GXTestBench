#pragma once

#include "App.hpp"

namespace GX
{
	class PushDataApp : public App
	{
	public:
		~PushDataApp() override;
		void PostInit() override;
		void GetDeviceExtensions(Vector<String> &extensions) override;
		void Render(u32 frameIndex, u32 imageIndex, u32 queueIndex, const FrameResource &frameResource) override;

		void QueryPhysicalDeviceProperties(vk::PhysicalDeviceProperties2 &pdp2);

	protected:
		void CreateShaderModules();
		void CreatePipeline();

		void CreateImage();
		void CreateResourceBuffer();
		void CreateSampleBuffer();

		vk::UniqueCommandBuffer transitionCommand;

		vk::PhysicalDeviceDescriptorHeapPropertiesEXT heapProperties;

		vk::Image image;
		vk::ImageViewCreateInfo imageViewCreateInfo;
		vma::Allocation imageAllocation;

		vk::Buffer resourceBuffer;
		vma::Allocation resourceBufferAllocation;
		vk::DeviceSize resourceHeapSize;
		vk::DeviceAddress resourceHeapAddress;
		void *resourceHeap;

		vk::Buffer sampleBuffer;
		vma::Allocation sampleBufferAllocation;
		vk::DeviceSize sampleHeapSize;
		vk::DeviceAddress sampleHeapAddress;
		void *sampleHeap;

		vk::UniqueBuffer stagingBuffer;
		vma::UniqueAllocation stagingBufferAllocation;

		vk::UniqueShaderModule vertexShaderModule, fragmentShaderModule;
		vk::UniquePipeline pipeline;
	};
}