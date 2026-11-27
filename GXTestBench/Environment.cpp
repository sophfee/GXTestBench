#include "Environment.hpp"
#include "App.hpp"

#include <cassert>
#include "Assert.hpp"

using namespace GX;

Environment::Environment(App *app_) : lastUpdate(std::chrono::duration<f64>(0.0)), app(app_)
{
	app_->env = this;

	assert(app_ != nullptr && "App pointer is null, if App is a scoped stack pointer, it must not go out of scope."
		"If not allocated on the stack, the pointer to the App must not be deleted."
		"Environment takes on ownership of all pointers supplied to it");
	
	Init();
}

Environment::~Environment()
{
	delete app;
	session->release();
	globalSession->release();
}

void Environment::Init()
{
	// Can be initialized without a bench.
	InitSlang();

	AssertApp();
	app->Init();
}

void Environment::InitSlang()
{
	AssertApp();
	SlangResult res = 0;

	res = slang::createGlobalSession(globalSession.writeRef());
	assert(res == SLANG_OK && "Failed to create Slang global session.");

	{
		Vector<slang::CompilerOptionEntry> compilerOptions
		{
			{
				slang::CompilerOptionName::DebugInformation,
				slang::CompilerOptionValue{.kind = slang::CompilerOptionValueKind::Int, .intValue0 = 1 }
			},
			{
				.name = slang::CompilerOptionName::Capability,
				.value = slang::CompilerOptionValue{
					.kind=slang::CompilerOptionValueKind::Int,
					.intValue0 = globalSession->findCapability("spvDescriptorHeapEXT"),
				}
			}/*,
			{
				.name = slang::CompilerOptionName::Capability,
				.value = slang::CompilerOptionValue{
					.kind = slang::CompilerOptionValueKind::String,
					.intValue0 = globalSession->findCapability("SPV_KHR_untyped_pointers"),
					.stringValue0 = "SPV_KHR_untyped_pointers"
				}
			}*/
		};

		slang::TargetDesc targetDesc =
		{
			.format = SLANG_SPIRV,
			.profile = globalSession->findProfile("spirv_1_6"),
			.compilerOptionEntries = compilerOptions.data(),
			.compilerOptionEntryCount = static_cast<u32>(compilerOptions.size())
		};

		Vector<slang::TargetDesc> targets
		{
			targetDesc
		};

		Vector<const char*> searchPaths
		{
			GX_PROJECT_DIRECTORY
		};

		slang::SessionDesc desc{
			.targets = targets.data(),
			.targetCount = static_cast<SlangInt>(targets.size()),
			.searchPaths = searchPaths.data(),
			.searchPathCount = static_cast<SlangInt>(searchPaths.size()),
			.compilerOptionEntries = compilerOptions.data(),
			.compilerOptionEntryCount = static_cast<u32>(compilerOptions.size())
		};
		res = globalSession->createSession(desc, session.writeRef());
		assert(res == SLANG_OK && "Failed to create Slang session.");
	}

}

void Environment::Run()
{
	while (app->IsRunning())
	{
		Update();
		Render();
	}
}

void Environment::Render()
{
	AssertApp();

	assert(!app->frameResources.empty() && "No frame resources.");
	assert(!app->graphicsQueues.empty() && "No graphics queues.");


	u32 frameIndex = app->framesRendered % app->frameResources.size();
	u32 queueIndex = app->framesRendered % app->graphicsQueues.size();

	if (!app->IsRunning())
		return;

	app->DrawFrame(frameIndex, queueIndex);
}

void Environment::Update()
{
	AssertApp();

	if (!app->IsRunning())
		return;

	app->Update(0.0);
}

void Environment::AssertApp()
{
	assert(app != nullptr && "App pointer is null, if App is a scoped stack pointer, it must not go out of scope."
		"If not allocated on the stack, the pointer to the App must not be deleted."
		"Environment takes on ownership of all pointers supplied to it");
}