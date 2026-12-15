#include "DiceState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookDiceTest,"HookOrCrook.Dice.ResultsAndAnimation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookDiceTest::RunTest(const FString&)
{
    FHookDiceState State;int32 Marked=0;
    TestFalse(TEXT("Reject invalid face"),State.Begin(6));
    for(int32 Face=0;Face<6;++Face)
    {
        Marked+=FHookDiceState::IsMarked(Face)?1:0;
        TestTrue(TEXT("Accept each face"),State.Begin(Face));
        TestFalse(TEXT("Block repeat clicks during animation"),State.Begin((Face+1)%6));
        TestEqual(TEXT("Pending face cannot change"),State.PendingFace,Face);
        TestFalse(TEXT("No early completion"),State.Advance(.5f));
        TestFalse(TEXT("Ignore negative time"),State.Advance(-2));
        TestTrue(TEXT("Frame hitch still completes once"),State.Advance(2));
        TestEqual(TEXT("Shown result equals accepted result"),State.LastFace,Face);
        TestFalse(TEXT("Completion cannot fire twice"),State.Advance(2));
        const FQuat Pose=FHookDiceState::Landing(Face);
        const float Facing=Pose.RotateVector(FHookDiceState::Normal(Face)).Z;
        for(int32 Other=0;Other<6;++Other)if(Other!=Face)
            TestTrue(TEXT("Result face is most visible to the camera"),Facing>Pose.RotateVector(FHookDiceState::Normal(Other)).Z);
    }
    TestEqual(TEXT("Exactly two of six faces marked"),Marked,2);
    TestTrue(TEXT("Marked faces opposite"),FHookDiceState::Normal(0).Equals(-FHookDiceState::Normal(1)));
    TestEqual(TEXT("Six rolls complete exactly once"),State.CompletedRolls,6);
    return true;
}
#endif
