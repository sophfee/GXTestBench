#include "Environment.hpp"
#include "WorkBench.hpp"

#include <cassert>
#include "Assert.hpp"

using namespace GX;

Environment::Environment(WorkBench *bench) : lastUpdate(std::chrono::duration<f64>(0.0)), bench(bench)
{
	bench->env = this;

	assert(bench != nullptr && "WorkBench pointer is null, if WorkBench is a scoped stack pointer, it must not go out of scope."
		"If not allocated on the stack, the pointer to the WorkBench must not be deleted."
		"Environment takes on ownership of all pointers supplied to it");
	
	this->bench = bench;
	
	Init();
}

Environment::~Environment()
{
	delete bench;
}

void Environment::Init()
{
	// Can be initialized without a bench.
	InitSlang();

	AssertWorkBench();
	bench->Init();
}

void Environment::InitSlang()
{
	AssertWorkBench();
	SlangResult res = 0;

	res = slang::createGlobalSession(globalSession.writeRef());
	assert(res == SLANG_OK && "Failed to create Slang global session.");

	{
		Vector<slang::CompilerOptionEntry> compilerOptions
		{{ slang::CompilerOptionName::DebugInformation, slang::CompilerOptionValue{ .intValue0 = 1 } }};

		slang::TargetDesc targetDesc =
		{
			.format = SLANG_SPIRV,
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
	while (bench->IsRunning())
	{
		Update();
		Render();
	}
}

void Environment::Render()
{
	AssertWorkBench();

	assert(!bench->frameResources.empty() && "No frame resources.");
	assert(!bench->graphicsQueues.empty() && "No graphics queues.");


	u32 frameIndex = bench->framesRendered % bench->frameResources.size();
	u32 queueIndex = bench->framesRendered % bench->graphicsQueues.size();

	if (!bench->IsRunning())
		return;

	bench->DrawFrame(frameIndex, queueIndex);
}

void Environment::Update()
{
	AssertWorkBench();

	if (!bench->IsRunning())
		return;

	bench->Update(0.0);
}

void Environment::AssertWorkBench()
{
	assert(bench != nullptr && "WorkBench pointer is null, if WorkBench is a scoped stack pointer, it must not go out of scope."
		"If not allocated on the stack, the pointer to the WorkBench must not be deleted."
		"Environment takes on ownership of all pointers supplied to it");
}