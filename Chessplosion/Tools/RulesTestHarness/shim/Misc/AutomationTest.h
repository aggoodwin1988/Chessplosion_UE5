// Off-engine stand-in for Unreal's automation test macros.
#pragma once
#include "CoreMinimal.h"
#include <cstdio>
struct FString {};
namespace EAutomationTestFlags { enum { EditorContext = 1, ClientContext = 2, EngineFilter = 4 }; }
struct FHarnessTestBase
{
	int32 Checks = 0;
	int32 Failures = 0;
	void TestTrue(const char* What, bool bValue)
	{
		++Checks;
		if (!bValue) { ++Failures; std::printf("FAIL: %s\n", What); }
	}
};
#define IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, Flags) \
	struct Class : FHarnessTestBase { static constexpr const char* TestName = Name; bool RunTest(const FString&); };
