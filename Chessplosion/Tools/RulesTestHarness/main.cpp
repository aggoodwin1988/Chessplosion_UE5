// Runs the Chess-Plosion rules automation tests without Unreal.
#define WITH_DEV_AUTOMATION_TESTS 1
#include <chrono>
#include "../../Source/Chessplosion/Private/Tests/ChessCombatTests.cpp"
#include "../../Source/Chessplosion/Private/Tests/ChessAITests.cpp"

template <class T>
int32 RunOne()
{
	T Test;
	const auto Start = std::chrono::steady_clock::now();
	Test.RunTest(FString());
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	std::printf("%s: %d checks, %d failures (%.2fs)\n", T::TestName, Test.Checks, Test.Failures, Seconds);
	return Test.Failures;
}

int main()
{
	int32 Failures = 0;
	Failures += RunOne<FChessCombatRulesTest>();
	Failures += RunOne<FChessAIRulesTest>();
	return Failures == 0 ? 0 : 1;
}
