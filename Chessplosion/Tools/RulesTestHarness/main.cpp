// Runs the Chess-Plosion rules automation tests without Unreal.
#define WITH_DEV_AUTOMATION_TESTS 1
#include "../../Source/Chessplosion/Private/Tests/ChessCombatTests.cpp"

int main()
{
	FChessCombatRulesTest Test;
	Test.RunTest(FString());
	std::printf("%s: %d checks, %d failures\n", FChessCombatRulesTest::TestName, Test.Checks, Test.Failures);
	return Test.Failures == 0 ? 0 : 1;
}
