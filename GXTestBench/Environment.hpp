#pragma once

#include "Types.hpp"

#include <slang/slang-com-helper.h>
#include <slang/slang-com-ptr.h>
#include <slang/slang.h>

#include <chrono>
#include <thread>

namespace GX
{
	class WorkBench;

	class Environment
	{
	public:
		Environment(WorkBench *bench);
		~Environment();

		void Init();
		void InitSlang();

		void Run();
		void Render();
		void Update();

		f64 GetDeltaTime() const { return lastUpdate.count(); }

		Slang::ComPtr<slang::IGlobalSession> globalSession;
		Slang::ComPtr<slang::ISession> session;

	protected:
		void AssertWorkBench();

	private:
		std::chrono::duration<f64> lastUpdate;
		WorkBench *bench;
	};
}