#include "ShuffleMotion.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookShuffleTest,"HookOrCrook.Bullets.ShuffleMotion",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookShuffleTest::RunTest(const FString&)
{
    for(int32 I=0;I<14;++I)
    {
        const FVector Origin(-121,-373,30+I*2);
        const auto Start=FHookShuffleMotion::Sample(0,Origin,I,14);
        const auto End=FHookShuffleMotion::Sample(10,Origin,I,14);
        TestTrue(TEXT("Shuffle starts and ends on deck"),Start.Position.Equals(Origin,.001)&&End.Position.Equals(Origin,.001));
        TestTrue(TEXT("Cards finish face down"),End.Rotation.RotateVector(FVector::UpVector).Z<-.999);
        for(float Rate:{30.f,60.f,144.f})
            for(float T=0;T<FHookShuffleMotion::Duration;T+=1.f/Rate)
            {
                const auto P=FHookShuffleMotion::Sample(T,Origin,I,14);
                TestTrue(TEXT("Compact horizontal movement"),FMath::Abs(P.Position.Y-Origin.Y)<=38.01f && FMath::Abs(P.Position.X-Origin.X)<=18.01f);
                TestFalse(TEXT("Finite shuffle pose"),P.Position.ContainsNaN()||P.Rotation.ContainsNaN());
                TestTrue(TEXT("Card stays face down"),P.Rotation.RotateVector(FVector::UpVector).Z<-.98);
            }
    }
    const FVector Origin=FVector::ZeroVector;
    TestTrue(TEXT("Cards move independently within compact deck"),!FHookShuffleMotion::Sample(.22f,Origin,0,14).Position.Equals(FHookShuffleMotion::Sample(.22f,Origin,1,14).Position,1.f));
    return true;
}
#endif
