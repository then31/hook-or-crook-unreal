#pragma once
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "InteractionState.h"
#include "HookTableController.h"

// Layout scrolls instead of shrinking an arbitrarily large hand to unreadable strips.
struct FHookFanLayout
{
    float Width, Step, Content, Offset;
    int32 Count;
    FHookFanLayout(int32 N,float W,float RequestedOffset):Width(W),Count(N)
    {
        Step=N>1?FMath::Clamp((W-230.f)/(N-1),48.f,98.f):0.f;
        Content=230.f+FMath::Max(0,N-1)*Step;
        Offset=FMath::Clamp(RequestedOffset,0.f,FMath::Max(0.f,Content-W));
    }
    float MaxOffset() const {return FMath::Max(0.f,Content-Width);}
    FVector2D Center(int32 I) const
    {
        const float X=(Content<Width?(Width-Content)*0.5f:0.f)+115.f+I*Step-Offset;
        const float Arc=FMath::Clamp((X-Width*0.5f)/FMath::Max(1.f,FMath::Min(Width-230.f,Content-230.f)*0.5f),-1.f,1.f);
        return FVector2D(X,145.f+18.f*Arc*Arc);
    }
    float Angle(int32 I) const {return FMath::DegreesToRadians(FMath::Clamp((Center(I).X-Width*0.5f)/FMath::Max(1.f,FMath::Min(Width-230.f,Content-230.f)*0.5f),-1.f,1.f)*5.f);}
};

class SHookFanHand : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SHookFanHand) {}
        SLATE_ARGUMENT(FHookInteractionState*, State)
        SLATE_ARGUMENT(AHookTableController*, Controller)
        SLATE_ARGUMENT(const TArray<FSlateBrush>*, Brushes)
        SLATE_ARGUMENT(TFunction<void(int32)>, Hover)
        SLATE_ARGUMENT(TFunction<void(int32)>, Select)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Controller=Args._Controller;State=Args._State; Brushes=Args._Brushes; Hover=Args._Hover; Select=Args._Select;
        SetClipping(EWidgetClipping::ClipToBounds);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(1080,262);}
    void Refresh(bool Reset=false)
    {
        Hovered=INDEX_NONE;Hover(INDEX_NONE);
        if(Reset)Offset=0;
        Offset=FHookFanLayout(State->Hand.Num(),1080,Offset).Offset;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    void Scroll(float Direction)
    {
        FHookFanLayout Layout(State->Hand.Num(),GetCachedGeometry().GetLocalSize().X,Offset);
        Offset=FMath::Clamp(Offset+Direction*Layout.Step*3,0.f,Layout.MaxOffset());
        Hovered=INDEX_NONE;Hover(INDEX_NONE);Invalidate(EInvalidateWidgetReason::Paint);
    }
    bool CanScroll(float Direction) const
    {
        FHookFanLayout Layout(State->Hand.Num(),1080,Offset);
        return Direction<0?Layout.Offset>0:Layout.Offset<Layout.MaxOffset();
    }
    virtual void Tick(const FGeometry& Geometry,double Time,float DeltaSeconds) override
    {
        SLeafWidget::Tick(Geometry,Time,DeltaSeconds);
        if(!Controller.IsValid())return;
        Controller->BeginHandLayout();
        FHookFanLayout Layout(State->Hand.Num(),Geometry.GetLocalSize().X,Offset);
        for(int32 I=0;I<State->Hand.Num();++I)
        {
            const int32 Id=State->Hand[I];
            FVector2D Center=Layout.Center(I);
            // Virtualize off-screen cards; this limits rendering work, not hand size.
            if(Center.X<78 || Center.X>Layout.Width-78)continue;
            const bool Raised=Id==Hovered || Id==State->SelectedCard;
            if(Raised)Center.Y-=22;
            const FVector2D Size=Raised?FVector2D(142,199):FVector2D(132,185);
            const FVector2D Absolute=Geometry.LocalToAbsolute(Center);
            const FVector2D AbsoluteSize=Geometry.LocalToAbsolute(Center+Size)-Absolute;
            Controller->DisplayPhysicalCard(Id,Absolute,AbsoluteSize,Raised?0.f:Layout.Angle(I),Raised,Id==State->SelectedCard,30-(Layout.Step>0?FMath::RoundToInt(FMath::Abs(Center.X-Layout.Width*0.5f)/Layout.Step):0));
        }
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32 Layer,const FWidgetStyle&,bool) const override {return Layer;}
    virtual FReply OnMouseMove(const FGeometry& Geometry,const FPointerEvent& Event) override
    {
        const int32 Id=Hit(Geometry,Event.GetScreenSpacePosition());
        if(Id!=Hovered){Hovered=Id;Hover(Id);Invalidate(EInvalidateWidgetReason::Paint);}
        return FReply::Handled();
    }
    virtual void OnMouseLeave(const FPointerEvent& Event) override {SLeafWidget::OnMouseLeave(Event);Hovered=INDEX_NONE;Hover(INDEX_NONE);Invalidate(EInvalidateWidgetReason::Paint);}
    virtual FReply OnMouseButtonDown(const FGeometry& Geometry,const FPointerEvent& Event) override
    {
        if(Event.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        int32 Id=Hit(Geometry,Event.GetScreenSpacePosition());
        if(Id!=INDEX_NONE){Select(Id);Invalidate(EInvalidateWidgetReason::Paint);return FReply::Handled();}
        return FReply::Unhandled();
    }
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent& Event) override {Scroll(-Event.GetWheelDelta());return FReply::Handled();}
private:
    TWeakObjectPtr<AHookTableController> Controller;
    FHookInteractionState* State=nullptr;
    const TArray<FSlateBrush>* Brushes=nullptr;
    TFunction<void(int32)> Hover,Select;
    int32 Hovered=INDEX_NONE;
    float Offset=0;
    int32 Hit(const FGeometry& Geometry,FVector2D Screen) const
    {
        return Controller.IsValid()?Controller->PickPhysicalCard(Screen):INDEX_NONE;
    }
};



