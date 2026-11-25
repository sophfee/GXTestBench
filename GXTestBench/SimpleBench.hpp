#pragma once

#include "WorkBench.hpp"

namespace GX
{

	class SimpleBench : public WorkBench
	{
	public:
		void PostInit() override;
		void Render(u32 frameIndex, u32 imageIndex, u32 queueIndex, const FrameResource &frameResource) override;
	
	protected:
		void CreateShaderModules();
		void CreatePipelineLayout();
		void CreatePipeline();

		vk::UniqueShaderModule vertexShaderModule, fragmentShaderModule;
		vk::UniquePipelineLayout pipelineLayout;
		vk::UniquePipeline pipeline;
	};
}