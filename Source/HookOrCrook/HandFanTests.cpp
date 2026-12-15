#include "HandFanLayout.h"
#include "InitialDealState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookBoundedFanTest,"HookOrCrook.Hand.BoundedFanAndTestDeck",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookBoundedFanTest::RunTest(const FString&)
{
    for(int32 Count:{1,2,5,10,68,120,500})for(int32 I=0;I<Count;++I)for(bool Raised:{false,true})
    {
        const auto P=FHookHandFanLayout::Get(I,Count,Raised?240.f:0.f);
        const float W=(FMath::Abs(FMath::Cos(P.Angle))*P.Size.X+FMath::Abs(FMath::Sin(P.Angle))*P.Size.Y)*.5f;
        const float H=(FMath::Abs(FMath::Sin(P.Angle))*P.Size.X+FMath::Abs(FMath::Cos(P.Angle))*P.Size.Y)*.5f;
        TestTrue(TEXT("Rotated corners stay inside hand region"),P.Center.X-W>=1181.9&&P.Center.X+W<=2658.5&&P.Center.Y-H>=1469.9&&P.Center.Y+H<=2392.5);
    }
    for(int32 Count:{5,10,68})for(int32 I=0;I<Count;++I)
    {
        const auto P=FHookHandFanLayout::Get(I,Count,0.f);
        const FVector2D TowardPivot=FVector2D(1920.2015f,FHookHandFanLayout::BaseY+940.f)-P.Center;
        TestTrue(TEXT("Cards share one pivot"),FMath::Abs(TowardPivot.Size()-940.f)<.01f);
        TestTrue(TEXT("Rotation follows the radial axis"),
            TowardPivot.GetSafeNormal().Equals(FVector2D(-FMath::Sin(P.Angle),FMath::Cos(P.Angle)),.001));
    }
    // Rediseño v1, etapa 4: cartas de 360 x 509 que asoman desde y 1733 (antes 412 x 589 de Figma).
    const auto Middle=FHookHandFanLayout::Get(2,5,0.f);
    TestTrue(TEXT("Redesign card dimensions"),Middle.Size.Equals(FVector2D(360.f,509.f),.01));
    TestTrue(TEXT("Redesign central position"),Middle.Center.Equals(FVector2D(1920.2015f,1987.5f),.01));
    TestTrue(TEXT("Playable cards rise"),FHookHandFanLayout::Get(2,5,200.f).Center.Y<Middle.Center.Y-199.f);
    TestTrue(TEXT("Bottom is clipped like Figma"),Middle.Center.Y+Middle.Size.Y*.5>2160);
    FHookInitialDealState D;TArray<int32> Hand;
    TestTrue(TEXT("Deal five"),D.BeginBatch(5,0));D.Advance(5,Hand);
    TestTrue(TEXT("Add ten"),D.BeginBatch(10,Hand.Num()));D.Advance(5,Hand);
    TestEqual(TEXT("Fifteen in hand"),Hand.Num(),15);
    D.Discard.Append(Hand);Hand.Reset();
    TestFalse(TEXT("Cannot recycle a nonempty draw pile"),D.BeginRestock());
    for(int32 Round=0;Round<20;++Round)
    {
        if(D.DrawPile.IsEmpty())
        {
            TestFalse(TEXT("Empty deck does not auto recycle"),D.BeginBatch(10,0));
            const int32 Saved=D.Discard.Num();
            TestTrue(TEXT("Manual restock starts"),D.BeginRestock());
            TestFalse(TEXT("Cannot draw during animation"),D.BeginBatch(5,0));
            TestFalse(TEXT("No duplicate restock"),D.BeginRestock());
            TestEqual(TEXT("Discard stays until animation finishes"),D.Discard.Num(),Saved);
            TestTrue(TEXT("Complete restock"),D.FinishRestock());
        }
        const int32 DiscardBefore=D.Discard.Num(),Available=D.DrawPile.Num();
        TestTrue(TEXT("Draw available cards"),D.BeginBatch(10,0));D.Advance(5,Hand);
        TestEqual(TEXT("Partial batch stops at empty deck"),Hand.Num(),FMath::Min(10,Available));
        TestEqual(TEXT("Drawing never touches discard"),D.Discard.Num(),DiscardBefore);
        D.Discard.Append(Hand);Hand.Reset();
    }
    TestEqual(TEXT("Conserve full deck across repeated testing"),D.DrawPile.Num()+D.Discard.Num(),68);
    return true;
}
#endif
