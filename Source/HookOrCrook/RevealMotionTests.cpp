#include "RevealMotion.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookRevealMotionTest,"HookOrCrook.Bullets.SmoothReveal",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookRevealMotionTest::RunTest(const FString&)
{
    const FVector A(-121,-373,30),B(0,0,102);const FVector2D Small(240,344),Big(410,590);
    const auto Start=FHookRevealMotion::Sample(0,A,B,Small,Big),End=FHookRevealMotion::Sample(2,A,B,Small,Big);
    TestTrue(TEXT("Starts exactly on deck"),Start.Position.Equals(A,.001));
    TestTrue(TEXT("Starts showing back"),Start.Rotation.RotateVector(FVector::UpVector).Z<-.999);
    TestTrue(TEXT("Lands exactly on discard"),End.Position.Equals(B,.001));
    TestTrue(TEXT("Ends face up"),End.Rotation.RotateVector(FVector::UpVector).Z>.999);
    TestTrue(TEXT("Final dimensions match discard slot"),End.Size.Equals(Big,.001));
    for(int32 FPS:{30,60,144})
    {
        for(int32 I=0;I<=FPS*2;++I)
        {
            const auto P=FHookRevealMotion::Sample(float(I)/FPS,A,B,Small,Big);
            TestFalse(TEXT("Finite pose at every frame rate"),P.Position.ContainsNaN()||P.Rotation.ContainsNaN());
            TestTrue(TEXT("Card size stays positive"),P.Size.X>0&&P.Size.Y>0);
        }
    }
    return true;
}
#endif
