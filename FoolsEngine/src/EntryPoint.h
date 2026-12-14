#pragma once

#include "FoolsEngine/Foundation/Debug/Profiler.h"

#include "FoolsEngine/Application/Application.h"

#include "FoolsEngine/Foundation/Context/Context.h"
#include "FoolsEngine/Foundation/Containers/String.h"

#include "FoolsEngine/Foundation/Init.h"

#ifdef FE_PLATFORM_WINDOWS

namespace fe
{
	extern Application* CreateApplication();
}

int main(int argc, char** argv)
{
	using namespace fe;

	InitContext().InitGlobal();

	fe::Application* app;
	{
		ContextScope::Log::FE startup("STARTUP"_FE, LoggingLevel::Trace);
	
		FE_PROFILER_SESSION_START("Startup", "Logs/ProfileData_Startup.json");
		app = fe::CreateApplication();
		app->Startup();
		FE_PROFILER_SESSION_END();
	}

	{
		ContextScope::Log::FE startup("RUN"_FE, LoggingLevel::Debug);

		app->Run();
	}

	{
		ContextScope::Log::FE startup("SHUTDOWN"_FE, LoggingLevel::Trace);

		FE_PROFILER_SESSION_START("Shutdown", "Logs/ProfileData_Shutdown.json");
		app->ShutDown();
		app->~Application();
		FE_PROFILER_SESSION_END();
	}
}

#endif
