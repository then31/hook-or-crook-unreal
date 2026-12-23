#pragma once
#include "Widgets/SLeafWidget.h"
#include "Engine/Texture2D.h"
#include "Algo/Reverse.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Fonts/CompositeFont.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "InteractionState.h"
#include "ActionCardInfo.h"
#include "BulletCardInfo.h"
#include "InitialDealState.h"
#include "LocalDuelState.h"
#include "UiAdvancePolicy.h"
#include "HandSelectionPolicy.h"
#include "HandFanLayout.h"
#include "RevealMotion.h"
#include "ShuffleMotion.h"
#include "Misc/Guid.h"
#include "HookTableController.h"
#include "HookBulletRevealFX.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Components/AudioComponent.h"
#include "HookAudio.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/StrongObjectPtr.h"
#include "TableLayout.h"
#include "Misc/ConfigCacheIni.h"

// Figma table_ui 1163:449. Design units: 3840 x 2160; no hand size cap.
class SHookFigmaTable : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SHookFigmaTable) {} SLATE_ARGUMENT(AHookTableController*, Controller) SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Controller=Args._Controller;State.Hand.Empty();State.NextCardId=68;
        Deal=FHookInitialDealState(2,GetTypeHash(FGuid::NewGuid()));
        for(auto Texture:Controller->MenuTextures){FSlateBrush B;B.SetResourceObject(Texture);B.DrawAs=ESlateBrushDrawType::Image;MenuBrushes.Add(B);}
        for(auto Texture:Controller->InspectActionTextures){FSlateBrush B;B.SetResourceObject(Texture);B.DrawAs=ESlateBrushDrawType::Image;ActionInspectBrushes.Add(B);}
        for(auto Texture:Controller->InspectBulletTextures){FSlateBrush B;B.SetResourceObject(Texture);B.DrawAs=ESlateBrushDrawType::Image;BulletInspectBrushes.Add(B);}
        for(auto Texture:Controller->BotPortraitTextures){FSlateBrush B;B.SetResourceObject(Texture);B.DrawAs=ESlateBrushDrawType::Image;BotPortraitBrushes.Add(B);}
        for(auto Texture:Controller->OpponentTextures){FSlateBrush B;B.SetResourceObject(Texture);B.DrawAs=ESlateBrushDrawType::Image;OpponentBrushes.Add(B);}
        Badge=FSlateRoundedBoxBrush(FLinearColor::White,36.f,FLinearColor(.22f,.27f,.34f,1),1.f);
        CounterFont=FSlateFontInfo(MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::ProjectContentDir()/TEXT("HookOrCrook/Fonts/InterstateBlackCompressed.otf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad),40);
        LoadRivalAssets();
        LoadDrumAssets();
        LoadPlayerAreaAssets();LoadMomentAssets();LoadScreenAssets();
        LoadDuelCamera();LoadPace();LoadLogPrefs();LoadSounds();
    }
    void StopMusic(){for(auto& Player:MusicPlayers){if(Player.IsValid())Player->Stop();Player.Reset();}}
    virtual bool SupportsKeyboardFocus() const override {return true;}
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(3840,2160);}
    int32 LayoutCount() const {return Deal.bDealing?Deal.HandBase+Deal.HandSize:State.Hand.Num();}
    float Step() const {return LayoutCount()>1?FMath::Clamp(2600.f/(LayoutCount()-1),98.f,196.876f):0;}
    float Span() const {return FMath::Max(0,LayoutCount()-1)*Step();}
    float MaxOffset() const {return FMath::Max(0.f,Span()-2600.f);}
    virtual void Tick(const FGeometry& G,double Time,float Delta) override
    {
        SLeafWidget::Tick(G,Time,Delta);if(!Controller.IsValid())return;
        AnimationTime=Time;TickPolish(Delta);TickSound(Delta);
        if(MenuScreen!=0){if(DuelZoom>0)ResetDuelView();Controller->BeginHandLayout();Controller->HideTableSignals();HideRivalFigures();HideDrum();HideVeil();return;}
        TickDuel(Delta);
        TickMoments(Delta);
        TickSpectator(Delta);
        TickDuelView(Delta);TickChain();TickTableRow(Delta);TickAimTitle();
        TickFalls();
        if(bVictoryLog&&(!bFeedExpanded||Duel.Phase!=EHookDuelPhase::Finished))bVictoryLog=false;
        FeedSlide=FMath::FInterpConstantTo(FeedSlide,bFeedExpanded?1.f:0.f,Delta,4.5f); // cajón del historial: ~0,22 s
        SyncVeil();SyncRivalFigures();
        SyncDrum();
        TickAssistance(Delta);
        Update3DSignals(G);
        DiscardRemaining=FMath::Max(0.f,DiscardRemaining-Delta*(bAutoPlay?AutoPlaySpeed:FMath::Min(1.5f,TableSpeed())));
        if(Deal.bRestocking)
        {
            RestockElapsed+=Delta;
            if(!bActionShuffling&&RestockElapsed>=RewindEnd){bActionShuffling=true;Controller->ShuffleActions();}
            if(RestockElapsed>=RewindEnd+FHookShuffleMotion::Duration+.08f)
            {Controller->FinishActionRestock();Deal.FinishRestock();bActionShuffling=false;}
        }
        Controller->SetActionDeckVisible(!Deal.DrawPile.IsEmpty()&&!Deal.bRestocking&&!bDuelRecycling);
        AnimationTime=Time;const int32 Before=State.Hand.Num();Deal.Advance(Delta,State.Hand);
        for(int32 I=Before;I<State.Hand.Num();++I)Controller->RemovePhysicalCard(State.Hand[I]);Controller->BeginHandLayout();Offset=FMath::Clamp(Offset,0.f,MaxOffset());
        const float Start=1920.f-FMath::Min(2600.f,Span())*.5f-Offset;
        for(int32 I=0;I<State.Hand.Num();++I)
        {
            const int32 Id=State.Hand[I];
            const bool Raised=!Deal.bDealing&&(Id==Hovered||Id==State.SelectedCard||HandSelection.Contains(Id));
            const auto Pose=FHookHandFanLayout::Get(I,LayoutCount(),CardLift(Id));
            const FVector2D Center=Pose.Center,Size=Pose.Size,Absolute=G.LocalToAbsolute(Center);
            const float Angle=Pose.Angle;
            Controller->DisplayPhysicalCard(Id,Absolute,G.LocalToAbsolute(Center+Size)-Absolute,Angle,Raised,HandChoosing()?HandSelection.Contains(Id):Id==State.SelectedCard,I,false,CardPlayable(Id),CardDimmed(Id));
        }
    }
    // Todo lo que va sobre la mesa en la vista normal; con el duelo abierto se acerca con ella y luego se retira.
    void DrawTableLayers(const FGeometry& G,FSlateWindowElementList& Elements,int32 Layer) const
    {
        DrawRivals(G,Elements,Layer);
        FSlateFontInfo DiscardFont=CounterFont;DiscardFont.Size=30;
        for(int32 Slot=0;Slot<2;++Slot)
        {
            const bool Occupied=Slot==0?(!Controller->GetBulletDiscard().IsEmpty()||Controller->IsBulletRevealing()):!Deal.Discard.IsEmpty();
            const FVector2D SlotCenter=Slot==0?FHookTableLayout::BulletDiscardCenter():FHookTableLayout::ActionDiscardCenter();
            const FVector2D SlotSize=Slot==0?FHookTableLayout::BulletDiscardSize():FHookTableLayout::ActionDiscardSize();
            if(!Occupied)
            {DrawDiscardAnchor(G,Elements,Layer,SlotCenter-SlotSize*.5f,SlotSize);DrawDiscardGuide(G,Elements,Layer,SlotCenter-SlotSize*.5f,SlotSize);}
            // La última bala se nombra debajo (DrawTableCenter); el descarte de acciones lleva su contador.
            // Rediseño v1, etapa 4: sin contadores sobre los mazos.

        }
        if(Controller.IsValid() && (bDieHovered||Controller->IsDieRolling()||(Controller->HasDieResult()&&AnimationTime-DieFxTime<2)))
        {
            FSlateFontInfo LabelFont=CounterFont;LabelFont.Size=36;
            const FString Status=Controller->DieStatus();
            const FVector2D Size=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Status,LabelFont);
            FSlateDrawElement::MakeText(Elements,Layer+1,G.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2D(FHookTableLayout::DieCenter().X-Size.X*.5f,FHookTableLayout::DieCenter().Y-FHookTableLayout::DieWidth*.5f-Size.Y-14))),Status,LabelFont,ESlateDrawEffect::None,FLinearColor::FromSRGBColor(FColor(255,188,45)));
        }
        for(int32 ReloadSlot=0;ReloadSlot<2;++ReloadSlot)
        if(ReloadSlot==1&&Deal.CanRestock()&&DiscardRemaining<=0)
        {
            const FVector2D Center=FHookTableLayout::ActionDeckCenter();
            const FLinearColor Gold=FLinearColor::FromSRGBColor(FColor(255,188,45));
            FSlateDrawElement::MakeBox(Elements,Layer,G.ToPaintGeometry(FVector2D(180,180),FSlateLayoutTransform(Center-FVector2D(90,90))),&ReloadCircle,ESlateDrawEffect::None,FLinearColor(.025f,.022f,.015f,1));
            for(int32 Arc=0;Arc<2;++Arc)
            {
                TArray<FVector2D> Points;
                const float Start=float(FMath::Fmod(AnimationTime,100.0))*.85f+Arc*PI;
                for(int32 J=0;J<=24;++J)
                {
                    const float A=Start+J/24.f*2.35f;
                    Points.Add(Center+FVector2D(FMath::Cos(A),FMath::Sin(A))*56.f);
                }
                FSlateDrawElement::MakeLines(Elements,Layer+1,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,Gold,true,7.f);
                const float A=Start+2.35f;
                const FVector2D Tip=Points.Last(),Tangent(-FMath::Sin(A),FMath::Cos(A)),Radial(FMath::Cos(A),FMath::Sin(A));
                TArray<FVector2D> Arrow{Tip-Tangent*19.f+Radial*16.f,Tip,Tip-Tangent*19.f-Radial*16.f};
                FSlateDrawElement::MakeLines(Elements,Layer+1,G.ToPaintGeometry(),Arrow,ESlateDrawEffect::None,Gold,true,7.f);
            }
        }
        FSlateFontInfo ButtonFont=CounterFont;ButtonFont.Size=30;
        const float Impact=(Controller->BulletRevealAge()-.87f)/.42f;
        if(Controller->CurrentBulletType()!=2&&Impact>0.f&&Impact<1.f)
        {
            const float Expand=14.f*Impact,Alpha=.6f*FMath::Sin(PI*Impact);
            FSlateDrawElement::MakeBox(Elements,Layer+2,G.ToPaintGeometry(FHookTableLayout::BulletDiscardSize()+FVector2D(Expand*2,Expand*2),FSlateLayoutTransform(FHookTableLayout::BulletDiscardCenter()-FHookTableLayout::BulletDiscardSize()*.5f-FVector2D(Expand,Expand))),&LandingOutline,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        }
        DrawTableCenter(G,Elements,Layer+2);
        DrawPolishSurface(G,Elements,Layer+4);
        DrawDuelControls(G,Elements,Layer+6);
        DrawTargetArrow(G,Elements,Layer+5);
        DrawTableMotion(G,Elements,Layer+7);
        DrawPolishEffects(G,Elements,Layer+8);
        DrawTableAim(G,Elements,Layer+9);
        DrawTableRow(G,Elements,Layer+10);DrawRecap(G,Elements,Layer+8);
        if(HandChoosing()&&FMath::Max(DefenseAlpha,SpectatorAlpha)<=0)DrawInlineHandChoice(G,Elements,Layer+15);
        if(bDuel)DrawFlowTools(G,Elements,Layer+16);
    }
    void DrawInspectWindow(const FGeometry& Screen,FSlateWindowElementList& Elements,int32 Layer) const
    {
        // Estilo de las pantallas principales (16/12/2026); las zonas de clic no cambian (ver OnMouseButtonDown).
        DrawModalFrame(Screen,Elements,Layer+10,ModalBox(),.85f);
        const FGeometry G=ModalGeometry(Screen);const FVector2D Mouse=ModalPoint(AimMouse);
        const int32 Count=InspectCards.Num(),First=InspectIndex*4;
        TextAt(G,Elements,Layer+12,TEXT("DESCARTES"),SpacedBarlow(32,700),FVector2D(640,236),UiGold());
        TextAt(G,Elements,Layer+12,InspectSlot==0?TEXT("Balas usadas"):TEXT("Acciones jugadas"),Pirata(84),FVector2D(640,282),UiCream());
        TextAt(G,Elements,Layer+12,FString::Printf(TEXT("%d %s · más recientes primero"),Count,Count==1?TEXT("carta"):TEXT("cartas")),Barlow(36,500),FVector2D(640,404),UiMuted());
        {const FBox2D C(FVector2D(2930,236),FVector2D(3220,330));DrawSecondaryButton(G,Elements,Layer+12,C,TEXT("Cerrar · Esc"),C.IsInside(Mouse),38.f);}
        for(int32 I=First;I<FMath::Min(Count,First+8);++I)
        {
            const int32 Cell=I-First,Id=InspectCards[I],Type=InspectSlot==0?FHookBulletDeckState::TypeOf(Id):Id/4;
            const FVector2D Pos(640+(Cell%4)*390,510+(Cell/4)*570);const FBox2D Tile(Pos,Pos+FVector2D(360,535));
            const bool Picked=I==InspectSelected,Over=Tile.IsInside(Mouse);const FSlateBrush& TB=Picked||Over?MenuSecondaryHoverBrush:MenuSecondaryBrush;
            FSlateDrawElement::MakeBox(Elements,Layer+12,G.ToPaintGeometry(Tile.GetSize(),FSlateLayoutTransform(Pos)),&TB,ESlateDrawEffect::None,Picked?Hex(TEXT("3A2210")):Fill(TB));
            DrawCardArt(G,Elements,Layer+13,InspectSlot==0,Type,Pos+FVector2D(50,26),FVector2D(260,358));
            const FString Name=InspectSlot==0?FString(FHookBulletCardInfo::ForType(Type).Name):FString(FHookActionCardInfo::ForId(Id).Name);
            TextWrapped(G,Elements,Layer+13,Name,Barlow(32,600),Pos+FVector2D(20,406),320,38,Picked?UiCream():UiBody(),true);
            TextCentered(G,Elements,Layer+13,FString::Printf(TEXT("#%02d"),I+1),Barlow(26,500),Pos+FVector2D(180,500),UiMuted());
        }
        if(Count==0)TextCentered(G,Elements,Layer+13,TEXT("Esta pila está vacía"),Pirata(64),FVector2D(1420,1060),UiMuted());
        else TextCentered(G,Elements,Layer+13,FString::Printf(TEXT("%d–%d de %d"),First+1,FMath::Min(Count,First+8),Count),Barlow(30,500),FVector2D(1420,1700),UiMuted());
        if(MaxInspectRow()>0)
        {
            const float ThumbHeight=1140.f*2.f/(MaxInspectRow()+2);
            const float ThumbY=510+(1140-ThumbHeight)*InspectIndex/MaxInspectRow();
            FSlateDrawElement::MakeBox(Elements,Layer+12,G.ToPaintGeometry(FVector2D(14,1140),FSlateLayoutTransform(FVector2D(2220,510))),&PanelFill,ESlateDrawEffect::None,Hex(TEXT("2A160E")));
            FSlateDrawElement::MakeBox(Elements,Layer+13,G.ToPaintGeometry(FVector2D(14,ThumbHeight),FSlateLayoutTransform(FVector2D(2220,ThumbY))),&PanelFill,ESlateDrawEffect::None,Hex(TEXT("B8862E")));
            const FBox2D Up(FVector2D(640,1770),FVector2D(1080,1890)),Down(FVector2D(1820,1770),FVector2D(2260,1890));
            DrawSecondaryButton(G,Elements,Layer+12,Up,TEXT("Subir"),Up.IsInside(Mouse),38.f,InspectIndex>0);
            DrawSecondaryButton(G,Elements,Layer+12,Down,TEXT("Bajar"),Down.IsInside(Mouse),38.f,InspectIndex<MaxInspectRow());
            TextCentered(G,Elements,Layer+13,TEXT("Rueda o flechas para desplazarte"),Barlow(30,500),FVector2D(1450,1830),UiMuted());
        }
        DrawDiscardDetails(G,Elements,Layer+12);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Elements,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const int32 Last=PaintScreens(G,Elements,Layer);
        if(MenuScreen!=0||VictoryShown()||HandTop<=0)return Last;
        // Tu mano, encima del juego (hasta Layer+49) y debajo de la bala que se revela (Layer+100) y de pausa y ayuda (Layer+120).
        DrawHandRow(G,Elements,Layer+50,HandTop);
        return FMath::Max(Last,Layer+60+State.Hand.Num()*2);
    }
    int32 PaintScreens(const FGeometry& G,FSlateWindowElementList& Elements,int32 Layer) const
    {
        if(MenuScreen!=0){DrawMenu(G,Elements,Layer);if(bShowHelp){DrawFlowHelp(G,Elements,Layer+30);return Layer+34;}return Layer+20;}
        if(DuelViewCovers())DrawTableCenter(TableGeometry(G),Elements,Layer+2);
        else DrawTableLayers(TableGeometry(G),Elements,Layer);
        // Ficha y botones no se mueven con la cámara: en el duelo siguen en el mismo sitio (los pinta DrawDuelPanel).
        if(!bDuel||FMath::Max(DefenseAlpha,SpectatorAlpha)<=0){DrawMainAction(G,Elements,Layer+6);DrawCardPanel(G,Elements,Layer+8);}
        if(bDuel)DrawMoments(G,Elements,Layer+20);
        if(VictoryShown())DrawVictoryScreen(G,Elements,Layer+20);
        if(bPauseMenu&&!bShowHelp){DrawPauseMenu(G,Elements,Layer+120);return Layer+124;}
        if(bShowHelp){DrawFlowHelp(G,Elements,Layer+120);return Layer+124;}
        if(InspectSlot!=INDEX_NONE)
        {
            DrawInspectWindow(G,Elements,Layer);
            return Layer+15;
        }
        if(HasActionChoice()&&!ChoiceIsPlayer()&&!HandChoosing()){DrawActionChoice(G,Elements,Layer+20);DrawPauseButton(G,Elements,Layer+29);return Layer+30;}
        return Layer+18;
    }
    virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
    {AimMouse=G.AbsoluteToLocal(E.GetScreenSpacePosition());if(bPauseMenu||bShowHelp){Hovered=INDEX_NONE;if(bPauseMenu)PauseFocus=PauseAt(AimMouse);SetCursor(EMouseCursor::Hand);return FReply::Handled();}if(OutHit(AimMouse)!=INDEX_NONE){Hovered=INDEX_NONE;SetCursor(EMouseCursor::Hand);return FReply::Handled();}if(DuelPicking()){Hovered=INDEX_NONE;SetCursor(DuelPickAt(AimMouse)!=INDEX_NONE||MomentTakeRect().IsInside(AimMouse)||OverPauseButton(AimMouse)?EMouseCursor::Hand:EMouseCursor::Crosshairs);return FReply::Handled();}if(DuelHandShown()){Hovered=MomentCardAt(AimMouse);if(!DefenseMomentShown()&&IsLocalDecision()&&!CardPlayable(Hovered))Hovered=INDEX_NONE;SetCursor(MomentClickable(AimMouse)||OverPauseButton(AimMouse)?EMouseCursor::Hand:EMouseCursor::Default);return FReply::Handled();}if(VictoryShown()){Hovered=INDEX_NONE;SetCursor(VictoryHit(AimMouse)!=INDEX_NONE||OverPauseButton(AimMouse)?EMouseCursor::Hand:EMouseCursor::Default);return FReply::Handled();}if(MenuScreen==0&&InspectSlot==INDEX_NONE&&(OverStack(AimMouse)||OverPauseButton(AimMouse)||OverHistoryButton(AimMouse)||OverLogControl(AimMouse))){Hovered=INDEX_NONE;SetCursor(EMouseCursor::Hand);return FReply::Handled();}if(TableAiming()){Hovered=INDEX_NONE;SetCursor(AimAt(AimMouse)!=INDEX_NONE?EMouseCursor::Hand:EMouseCursor::Crosshairs);return FReply::Handled();}if(MenuScreen!=0){MenuFocus=MenuHit(G.AbsoluteToLocal(E.GetScreenSpacePosition()));SetCursor(MenuFocus>=0?EMouseCursor::Hand:EMouseCursor::Default);return FReply::Handled();}if(InspectSlot!=INDEX_NONE){const FVector2D P=ModalPoint(AimMouse);SetCursor(InspectCardAt(P)!=INDEX_NONE||(P.X>2910&&P.Y<390)?EMouseCursor::Hand:EMouseCursor::Default);return FReply::Handled();}if(HasCardPanel()&&OverCardPanel(G.AbsoluteToLocal(E.GetScreenSpacePosition()))){Hovered=INDEX_NONE;SetCursor(EMouseCursor::Hand);return FReply::Handled();}bDieHovered=OverDie(G.AbsoluteToLocal(E.GetScreenSpacePosition()));bBulletHovered=OverBullet(G.AbsoluteToLocal(E.GetScreenSpacePosition()));SetCursor((OpponentAt(G.AbsoluteToLocal(E.GetScreenSpacePosition()))!=INDEX_NONE||DiscardSlotAt(G.AbsoluteToLocal(E.GetScreenSpacePosition()))!=INDEX_NONE||bDieHovered||bBulletHovered||((!Deal.bStarted||Deal.CanRestock())&&OverActions(G.AbsoluteToLocal(E.GetScreenSpacePosition()))))?EMouseCursor::Hand:EMouseCursor::Default);Hovered=Controller->PickPhysicalCard(E.GetScreenSpacePosition());return FReply::Handled();}
    virtual void OnMouseLeave(const FPointerEvent& E) override {SLeafWidget::OnMouseLeave(E);Hovered=INDEX_NONE;AimMouse=FVector2D(-1000,-1000);bDieHovered=false;bBulletHovered=false;}
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        const FVector2D Point=G.AbsoluteToLocal(E.GetScreenSpacePosition());
        if(MenuScreen!=0){if(bShowHelp){bShowHelp=false;return FReply::Handled();}if(E.GetEffectingButton()==EKeys::LeftMouseButton)MenuActivate(MenuHit(Point));return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(E.GetEffectingButton()==EKeys::LeftMouseButton&&FlowClick(Point))return FReply::Handled().SetUserFocus(SharedThis(this));
        if(bShowHelp||bPauseMenu)return FReply::Handled();
        if(RevealShown()){SkipReveal();return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(const int32 Out=OutHit(Point);Out!=INDEX_NONE&&E.GetEffectingButton()==EKeys::LeftMouseButton){OutClick(Out);return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(DuelPicking())
        {if(E.GetEffectingButton()==EKeys::RightMouseButton||MomentTakeRect().IsInside(Point))CancelDuelPick();else DuelPick(DuelPickAt(Point));return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(DuelHandShown()){DefenseMomentClick(Point,E.GetEffectingButton());return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(DuelViewCovers())return FReply::Handled();
        if(VictoryShown()){VictoryClick(Point,E.GetEffectingButton());return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(bDuel&&InspectSlot==INDEX_NONE&&OverHistoryButton(Point)&&E.GetEffectingButton()==EKeys::LeftMouseButton){if(bVictoryLog){bFeedExpanded=false;FeedOffset=0;}else ToggleLog();return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(E.GetEffectingButton()==EKeys::LeftMouseButton&&LogClick(Point))return FReply::Handled().SetUserFocus(SharedThis(this));
        if(InspectSlot==INDEX_NONE&&OverFeed(Point)&&E.GetEffectingButton()==EKeys::LeftMouseButton)return FReply::Handled().SetUserFocus(SharedThis(this));
        if(HandChoosing()){HandChoiceClick(Point,E.GetScreenSpacePosition(),E.GetEffectingButton());return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(TableAiming()){TableAimClick(Point,E.GetEffectingButton());return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(HasActionChoice()){ActionChoiceClick(ModalPoint(Point),E.GetEffectingButton());return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(InspectSlot!=INDEX_NONE)
        {
            const FVector2D Q=ModalPoint(Point);
            if(E.GetEffectingButton()==EKeys::RightMouseButton||Q.X<520||Q.X>3320||Q.Y<180||Q.Y>1980||(Q.X>2910&&Q.Y<390))InspectSlot=INDEX_NONE;
            else if(E.GetEffectingButton()==EKeys::LeftMouseButton)
            {
                const int32 Clicked=InspectCardAt(Q);
                if(Clicked!=INDEX_NONE)InspectSelected=Clicked;
                else if(Q.Y>1760&&Q.Y<1900&&Q.X<2280){if(Q.X<1100)InspectStep(-1);else if(Q.X>1900)InspectStep(1);}
                else if(Q.X>=2200&&Q.X<=2260&&Q.Y>=510&&Q.Y<=1650)InspectIndex=FMath::Clamp(FMath::RoundToInt((Q.Y-510)/1140*MaxInspectRow()),0,MaxInspectRow());
            }
            return FReply::Handled().SetUserFocus(SharedThis(this));
        }
        if(E.GetEffectingButton()==EKeys::RightMouseButton){State.Cancel();return FReply::Handled();}
        if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        if(HasCardPanel()&&OverCardPanel(Point))
        {
            if(OverPrimary(Point))PlaySelected();
            else if(OverSecondary(Point))State.Cancel();
            return FReply::Handled().SetUserFocus(SharedThis(this));
        }
        if(!HasCardPanel()&&OverPrimary(Point)){DuelPrimary();return FReply::Handled().SetUserFocus(SharedThis(this));}
        const int32 Seat=OpponentAt(Point);
        if(Seat!=INDEX_NONE)
        {
            if(!Busy()){if(bDuel){if(Seat<=Duel.PlayerCount-1&&Duel.ChooseTarget(LocalPlayer,Seat))SyncDuel();}else State.SelectTarget(Seat);}
            return FReply::Handled().SetUserFocus(SharedThis(this));
        }
        const int32 Slot=DiscardSlotAt(Point);
        if(Slot!=INDEX_NONE)
        {
            if(!Busy()&&!Controller->IsBulletRevealing()&&!Controller->IsBulletRestocking())
            {
                InspectSlot=Slot;InspectIndex=0;InspectSelected=INDEX_NONE;InspectCards=Slot==0?Controller->GetBulletDiscard():Deal.Discard;
                Algo::Reverse(InspectCards);Hovered=INDEX_NONE;State.Cancel();
            }
            return FReply::Handled().SetUserFocus(SharedThis(this));
        }
        if(OverBullet(G.AbsoluteToLocal(E.GetScreenSpacePosition())))
        {if(bDuel){if(Duel.Phase==EHookDuelPhase::Attack)DuelPrimary();}else if(Controller->CanRestockBullets())Controller->RestockBullets();else Controller->RevealBullet();return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(OverDie(G.AbsoluteToLocal(E.GetScreenSpacePosition())))
        {if(!bDuel)Controller->RollDie();return FReply::Handled().SetUserFocus(SharedThis(this));}
        if(OverActions(Point))return FReply::Handled();
        if(Busy())return FReply::Handled();
        const int32 Id=Controller->PickPhysicalCard(E.GetScreenSpacePosition());
        if(Id!=INDEX_NONE)State.SelectCard(Id);else State.Cancel();
        return FReply::Handled().SetUserFocus(SharedThis(this));
    }
    virtual FReply OnMouseWheel(const FGeometry& G,const FPointerEvent& E) override
    {if(MenuScreen!=0||bShowHelp||bPauseMenu)return FReply::Handled();if(HandChoosing()&&!OverFeed(G.AbsoluteToLocal(E.GetScreenSpacePosition()))){FocusHandChoice(E.GetWheelDelta()>0?-1:1);return FReply::Handled();}if(HasActionChoice()&&!HandChoosing()){ChoicePage=FMath::Clamp(ChoicePage+(E.GetWheelDelta()>0?-1:1),0,ChoiceMaxPage());return FReply::Handled();}if(InspectSlot!=INDEX_NONE){InspectStep(E.GetWheelDelta()>0?-1:1);return FReply::Handled();}if(OverFeed(G.AbsoluteToLocal(E.GetScreenSpacePosition()))){bFeedExpanded=true;FeedOffset=FMath::Clamp(FeedOffset+(E.GetWheelDelta()>0?1:-1),0,FMath::Max(0,Duel.Events.Num()-1));return FReply::Handled();}FocusNext(E.GetWheelDelta()>0?-1:1);return FReply::Handled();}
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
    {
        const FKey K=E.GetKey();
        if(MenuScreen!=0){MenuKey(K);return FReply::Handled();}
        if(E.IsRepeat())return FReply::Handled();
        if(K==EKeys::F1){bShowHelp=!bShowHelp;return FReply::Handled();}
        if(bShowHelp){if(K==EKeys::Escape)bShowHelp=false;return FReply::Handled();}
        if(bPauseMenu)
        {if(K==EKeys::Escape||K==EKeys::P)SetPause(false);else if(K==EKeys::F)ToggleManual();else if(K==EKeys::Down||K==EKeys::Tab)PauseFocus=(PauseFocus+1)%PauseRows;else if(K==EKeys::Up)PauseFocus=(PauseFocus+PauseRows-1)%PauseRows;else if(K==EKeys::Enter||K==EKeys::SpaceBar)PauseActivate(PauseFocus);return FReply::Handled();}
        if(K==EKeys::P){SetPause(true);return FReply::Handled();}
        // Escena de bala: cualquier tecla la salta (Esc abre la pausa; F, el avance asistido).
        if(RevealShown()){if(K==EKeys::Escape)SetPause(true);else if(K==EKeys::F)ToggleManual();else SkipReveal();return FReply::Handled();}
        if(DuelPicking()){if(K==EKeys::Escape)CancelDuelPick();else if(K==EKeys::Enter)DuelPick(Duel.ChoiceOptions.Last());return FReply::Handled();}
        // Mientras deciden otros, cualquier tecla equivale a "Saltar" (Esc sigue abriendo la pausa; F, el avance asistido).
        if(DuelHandShown()&&!IsLocalDecision()){if(K==EKeys::Escape)SetPause(true);else if(K==EKeys::F)ToggleManual();else SpectatorSkip();return FReply::Handled();}
        if(K==EKeys::Escape&&bFeedExpanded&&(bVictoryLog||FeedShown())){bFeedExpanded=false;FeedOffset=0;bLogHidden=true;return FReply::Handled();}
        if(K==EKeys::L&&bDuel&&LogColumnAllowed()){ToggleLog();return FReply::Handled();}
        if(K==EKeys::F){ToggleManual();return FReply::Handled();}
        if(HandChoosing())
        {if(K==EKeys::Enter)ConfirmHandChoice();else if(K==EKeys::SpaceBar)ToggleHandChoice(Hovered);else if(K==EKeys::Left)FocusHandChoice(-1);else if(K==EKeys::Right)FocusHandChoice(1);else if(K==EKeys::Escape){if(HandSelection.IsEmpty())SetPause(true);else HandSelection.Reset();}return FReply::Handled();}
        if(TableAiming())
        {
            if(K==EKeys::Enter)ConfirmTableAim();
            else if(K==EKeys::Escape)TableAimClick(AimMouse,EKeys::RightMouseButton);
            else {const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};for(int32 I=0;I<5;++I)if(K==Keys[I])PickAim(I+1);}
            return FReply::Handled();
        }
        if(HasActionChoice())
        {if(K==EKeys::Escape){if(Duel.CancelChoice(LocalPlayer))SyncDuel();}else if(K==EKeys::Enter)ConfirmActionChoice();else if(K==EKeys::Left||K==EKeys::PageUp)ChoicePage=FMath::Max(0,ChoicePage-1);else if(K==EKeys::Right||K==EKeys::PageDown)ChoicePage=FMath::Min(ChoiceMaxPage(),ChoicePage+1);return FReply::Handled();}
        if(InspectSlot!=INDEX_NONE){if(K==EKeys::Escape)InspectSlot=INDEX_NONE;else if(K==EKeys::Left||K==EKeys::Up)InspectStep(-1);else if(K==EKeys::Right||K==EKeys::Down)InspectStep(1);else if(K==EKeys::PageUp)InspectStep(-2);else if(K==EKeys::PageDown)InspectStep(2);else if(K==EKeys::Home)InspectIndex=0;else if(K==EKeys::End)InspectIndex=MaxInspectRow();return FReply::Handled();}
        if(bDuel&&(K==EKeys::One||K==EKeys::Two||K==EKeys::Three||K==EKeys::Four||K==EKeys::Five))
        {if(!Busy()&&Duel.ChooseTarget(LocalPlayer,K==EKeys::One?1:K==EKeys::Two?2:K==EKeys::Three?3:K==EKeys::Four?4:5))SyncDuel();return FReply::Handled();}
        if(K==EKeys::Escape&&!HasCardPanel()){SetPause(true);return FReply::Handled();}
        if(Busy()&&K!=EKeys::SpaceBar)return FReply::Handled();
        if(K==EKeys::SpaceBar){if(!bDuel)Controller->RollDie();else if(!HasCardPanel()&&CanUseDuelPrimary())DuelPrimary();}
        else if(K==EKeys::Escape)State.Cancel();
        else if(K==EKeys::Left)FocusNext(-1);
        else if(K==EKeys::Right)FocusNext(1);
        else if(K==EKeys::One)State.SelectTarget(1);
        else if(K==EKeys::Two)State.SelectTarget(2);
        else if(K==EKeys::Three)State.SelectTarget(3);
        else if(K==EKeys::Four)State.SelectTarget(4);
        else if(K==EKeys::Five)State.SelectTarget(5);
        else if(K==EKeys::Enter)PlaySelected();
        else return FReply::Unhandled();return FReply::Handled();
    }
#if WITH_DEV_AUTOMATION_TESTS
    // Engine-driven UI smoke scenarios; no debug controls are exposed in the game.
    void PlayLocalSeat(float Speed){bAutoPlay=true;AutoPlaySpeed=Speed;}
    bool RunActionUiSmoke(const FString& Scenario)
    {
        bAutoPlay=false;AutoPlaySpeed=6;PaceStep=0;bEndRequested=false;bManualControl=true;BotCount=3;BotDifficulty=2;LocalCast=0;RivalShuffle.Reset();bShowHelp=false;DefenseAlpha=0;
        SetDuelCamera(0,false);SetLogHidden(false,false);SpectatorAlpha=0;SpectatorHold=0;StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);
        if(Scenario==TEXT("window_defense")||Scenario==TEXT("window_blocked")||Scenario==TEXT("window_quick"))
        {
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{4,8,48,56,20}){Duel.Draw.Remove(Id);Duel.Hands[0].Add(Id);}
            auto& B=Controller->GetBulletRulesState();B.DrawPile.Remove(5);B.Current=5;B.Discard={5};
            Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.Phase=EHookDuelPhase::Defense;Duel.BulletType=1;Duel.Wounds[0]=2;
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            if(Scenario==TEXT("window_blocked"))State.SelectCard(56);
            if(Scenario==TEXT("window_quick"))State.SelectCard(8);
            return Duel.CardReason(0,8).IsEmpty()&&Duel.CardReason(0,48).IsEmpty()&&!Duel.CardReason(0,56).IsEmpty();
        }
        if(Scenario==TEXT("rounded_discards"))
        {
            for(int32 I=0;I<3;++I){const int32 Id=Duel.Hands[1].Pop();Duel.Discard.Add(Id);}
            Controller->ReconcileActionDiscard(Duel.Discard);
            auto& B=Controller->GetBulletRulesState();for(int32 I=0;I<3;++I)B.Discard.Add(B.DrawPile.Pop());B.Current=B.Discard.Last();
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            return Duel.ConservesCards()&&Duel.Discard.Num()==3&&B.Discard.Num()==3;
        }
        if(Scenario==TEXT("explosion")){SyncDuel();DiscardRemaining=0;return true;}
        if(Scenario==TEXT("fx_motion")){SyncDuel();DiscardRemaining=0;return true;}
        if(Scenario.StartsWith(TEXT("autoplay")))
        {SetDuelCamera(2,false);BotCount=FMath::Clamp(FCString::Atoi(*Scenario.Mid(8)),1,5);StartDuel();bAutoPlay=true;for(int32 P=0;P<Duel.PlayerCount;++P)Heard.Wounds[P]=Duel.Wounds[P]=2;return true;}
        if(Scenario==TEXT("duel_chain")||Scenario==TEXT("duel_chain5"))
        {
            // Una cadena de cartas en tu defensa: dos ya resueltas, tu Steel Shield y el Outlawed que lo va a cancelar.
            BotCount=Scenario==TEXT("duel_chain5")?5:3;StartDuel();
            auto Take=[&](int32 Card){Duel.Draw.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);};
            for(int32 Id:{8,4,56,16})Take(Id);Duel.Discard={8,4};
            auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
            for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==0){Lead=Id;break;}
            if(Lead==INDEX_NONE)return false;
            B.DrawPile.Remove(Lead);B.Current=Lead;B.Discard={Lead};
            Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.BulletType=0;Duel.Wounds[0]=1;
            Duel.WindowPhase=EHookDuelPhase::Defense;Duel.WindowOwner=0;Duel.Phase=EHookDuelPhase::Response;Duel.Priority=2;Duel.Passes=0;Duel.Serial=204;
            Duel.Stack={{203,0,56,{},Duel.EffectSerial},{204,1,16,{203},Duel.EffectSerial}};
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;bManualControl=false;
            TickSpectator(0);DuelRowTurn=Duel.Turn;DuelRowTarget=0;
            for(int32 K=0;K<2;++K){FDuelCard C;C.Serial=201+K;C.Actor=2+K;C.Card=K?4:8;C.State=1;C.Born=C.Changed=AnimationTime-5;C.Pos=FVector2D(-1,-1);DuelRow.Add(C);}
            TickDuelView(0);
            return DefenseMomentWanted()&&DuelRow.Num()==4&&DuelDef==0&&DuelAtt==1&&Duel.ConservesCards();
        }
        if(Scenario==TEXT("duel_hit")||Scenario==TEXT("duel_block")||Scenario==TEXT("duel_pick"))
        {
            // hit: la bala te hiere; block: FILO la bloquea; pick: eliges en la mesa qué carta cancela tu Outlawed.
            const bool Hit=Scenario==TEXT("duel_hit"),Pick=Scenario==TEXT("duel_pick");const int32 Def=Hit||Pick?0:2;
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            auto Give=[&](int32 P,int32 Card){Duel.Draw.Remove(Card);if(P>=0)Duel.Hands[P].Add(Card);};
            if(Hit)Give(0,12);else if(!Pick)Give(2,56);
            auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
            for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==0){Lead=Id;break;}
            if(Lead==INDEX_NONE)return false;
            B.DrawPile.Remove(Lead);B.Current=Lead;B.Discard={Lead};
            Duel.Active=1;Duel.Primary=Duel.Target=Def;Duel.Targets={Def};Duel.BulletType=0;Duel.Phase=EHookDuelPhase::AwaitDefense;
            if(Pick)
            {
                for(int32 Id:{56,17,16,4})Give(-1,Id);Duel.Hands[0]={16,4};Duel.Serial=302;Duel.Priority=0;Duel.Passes=0;
                Duel.WindowPhase=EHookDuelPhase::Defense;Duel.WindowOwner=0;Duel.Phase=EHookDuelPhase::Response;
                Duel.Stack={{301,0,56,{},Duel.EffectSerial},{302,1,17,{301},Duel.EffectSerial}};
            }
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;bManualControl=false;
            TickSpectator(0);TickDuelView(0);
            if(!Pick)return Duel.ConservesCards()&&(Hit?DefenseMomentWanted():SpectatorWanted());
            State.SelectCard(16);PlaySelected();
            const bool Asking=DuelPicking()&&!HasActionChoice()&&DefenseMomentWanted()&&Duel.ChoiceOptions.Num()==2;
            DuelZoom=1;TickDuelView(0);DiscardRemaining=0;DuelPick(DuelPickAt(DuelRow[1].Pos));
            const bool Chosen=Duel.Stack.Num()==3&&Duel.Stack.Last().Targets.Contains(302)&&!DuelPicking();
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY duel_pick asking=%d chosen=%d"),Asking,Chosen);
            if(!Chosen)return false;
            // Con una sola carta en juego se cancela sin preguntar.
            {
                const auto Stack=Duel.Stack;Duel.Stack.SetNum(1);Duel.Hands[0].Add(16);Duel.Draw.Add(17);Duel.Phase=EHookDuelPhase::Response;Duel.Priority=0;SyncDuel();DiscardRemaining=0;
                State.SelectCard(16);PlaySelected();
                const bool Single=!DuelPicking()&&Duel.Stack.Num()==2&&Duel.Stack.Last().Targets.Contains(301);
                UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY duel_pick single=%d"),Single);if(!Single)return false;
                Duel.Stack=Stack;Duel.Draw.Remove(17);
            }
            // Para la foto: otra vez en el momento de elegir, con el ratón sobre el Outlawed de Lecler.
            Duel.Stack.Pop();Duel.Hands[0].Add(16);Duel.Phase=EHookDuelPhase::Response;Duel.Priority=0;DuelRow.Reset();SyncDuel();DiscardRemaining=0;
            State.SelectCard(16);PlaySelected();TickDuelView(0);AimMouse=DuelRow[1].Pos;
            return Asking&&Chosen&&DuelPicking()&&Duel.ConservesCards();
        }
        if(Scenario==TEXT("sounds"))
        {
            // Los que una partida entre bots no asegura: estados, barajar, elegir carta con el ratón y cerrar un panel.
            StartDuel();SetPause(true);ObserveScreenSounds();SetPause(false);ObserveScreenSounds();
            Hovered=0;State.SelectedCard=0;ObserveTableSounds();
            Duel.Poison[1]=1;Duel.NoTarget[2]=true;ObserveTableSounds();
            ++Duel.Recycles;SyncDuel();
            auto Queued=[&](const TCHAR* Name){return SoundQueue.ContainsByPredicate([&](const FQueuedSound& Q){return Q.Name==FName(Name);});};
            return Queued(TEXT("UiBack"))&&Queued(TEXT("CardHover"))&&Queued(TEXT("CardSelect"))&&Queued(TEXT("Poison"))&&Queued(TEXT("Token"))&&bDuelRecycling;
        }
        if(Scenario==TEXT("options")){ExitDuel();MenuActivate(4);return MenuScreen==3;}
        if(Scenario==TEXT("pause_volume"))
        {const int32 Was=EffectsStep();SetEffectsStep(4,false);SyncDuel();DiscardRemaining=0;SetPause(true);PauseFocus=4;const bool Hit=PauseAt(FVector2D(1920,PauseRowTop(4)+50))==4&&PauseAt(FVector2D(1920,PauseRowTop(8)+50))==8;SetEffectsStep(0,false);const bool Mute=FHookAudio::Effects==0;SetEffectsStep(Was,false);return Hit&&Mute;}
        if(Scenario==TEXT("pace_card"))
        {
            // Una carta sin respuesta, de que se juega a que se resuelve, a cada velocidad (antes, 5,5 s con cuatro jugadores).
            float Took[3]={};bool Good=true;const bool Was=bManualControl;bManualControl=false;
            for(int32 Speed=0;Speed<3;++Speed)
            {
                StartDuel();PaceStep=Speed;
                for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
                Duel.Draw.Remove(12);Duel.Hands[1]={12};Duel.Active=1;Duel.Primary=Duel.Target=2;Duel.Targets={2};Duel.Phase=EHookDuelPhase::Attack;
                Good&=Duel.Play(1,12);SyncDuel();
                while(!Duel.Stack.IsEmpty()&&Took[Speed]<20){TickDuel(.02f);TickAssistance(.02f);DiscardRemaining=FMath::Max(0.f,DiscardRemaining-.02f*FMath::Min(1.5f,TableSpeed()));Took[Speed]+=.02f;}
                Good&=Duel.ConservesCards();
            }
            bManualControl=Was;PaceStep=0;
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY pace_card normal=%.2f fast=%.2f faster=%.2f good=%d"),Took[0],Took[1],Took[2],Good);
            return Good&&Took[0]>1.5f&&Took[0]<2.6f&&Took[1]<Took[0]&&Took[2]<Took[1]&&Took[2]>.6f;
        }
        if(Scenario==TEXT("pace_answer"))
        {
            // Con Outlawed en la mano la ronda rápida se para en ti y espera lo que haga falta.
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{12,16})Duel.Draw.Remove(Id);
            Duel.Hands[1]={12};Duel.Hands[0]={16};Duel.Active=1;Duel.Primary=Duel.Target=2;Duel.Targets={2};Duel.Phase=EHookDuelPhase::Attack;
            bool Good=Duel.Play(1,12);bManualControl=false;SyncDuel();
            for(int32 N=0;N<1000;++N){TickDuel(.02f);TickAssistance(.02f);DiscardRemaining=FMath::Max(0.f,DiscardRemaining-.02f);}
            Good&=IsLocalDecision()&&Duel.Phase==EHookDuelPhase::Response&&Duel.Stack.Num()==1;
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY pace_answer waits=%d"),Good);return Good;
        }
        if(Scenario==TEXT("out")||Scenario==TEXT("out_end"))
        {
            // Caes y siguen tres rivales: el panel aparece y "Ir al final" termina la partida de una vez.
            Duel.Discard.Append(Duel.Hands[0]);Duel.Hands[0].Reset();Duel.Wounds[0]=4;TickFalls();
            Duel.Active=1;Duel.Primary=Duel.Target=INDEX_NONE;Duel.Targets.Reset();Duel.Phase=EHookDuelPhase::AwaitTurn;SyncDuel();DiscardRemaining=0;bManualControl=false;
            const bool Shown=OutShown()&&OutHit(OutRect(0).GetCenter())==0&&OutHit(OutRect(1).GetCenter())==1;
            if(Scenario==TEXT("out"))return Shown;
            const double T0=FPlatformTime::Seconds();OutClick(0);TickDuel(.02f);const double Ms=(FPlatformTime::Seconds()-T0)*1000;
            const bool End=Duel.Phase==EHookDuelPhase::Finished&&Duel.Valid(Duel.Winner)&&Duel.Winner!=0&&!OutShown()&&Falls.Num()==Duel.PlayerCount-1&&Duel.ConservesCards();
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY out_end shown=%d end=%d winner=%d falls=%d turn=%d ms=%.1f"),Shown,End,Duel.Winner,Falls.Num(),Duel.Turn,Ms);
            return Shown&&End;
        }
        if(Scenario==TEXT("music_flow"))
        {
            // Menú -> partida -> menú, con sus apartados y el volumen a cero.
            const int32 Was=MusicStep();SetMusicStep(2,false);
            auto Run=[&](float S){for(int32 N=0;N<int32(S*20);++N)TickMusic(.05f);};
            ExitDuel();Run(3);const bool Menu=MusicPlaying(MusicMenu)&&!MusicPlaying(MusicMatch)&&MusicFade[MusicMenu]==1;
            StartDuel();Run(.6f);const bool Cross=MusicPlaying(MusicMenu)&&MusicPlaying(MusicMatch);
            Run(3);const bool Match=!MusicPlaying(MusicMenu)&&MusicPlaying(MusicMatch)&&MusicDuck>.95f;
            SetPause(true);Run(1);const bool Duck=MusicDuck<.45f;SetPause(false);Run(4);const bool Back=MusicDuck>.95f;
            SetMusicStep(0,false);Run(.5f);const bool Mute=MusicPlaying(MusicMatch)&&FHookAudio::Music==0;SetMusicStep(Was,false);
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY music_flow menu=%d cross=%d match=%d duck=%d back=%d mute=%d"),Menu,Cross,Match,Duck,Back,Mute);
            return Menu&&Cross&&Match&&Duck&&Back&&Mute;
        }
        if(Scenario==TEXT("menu")){ExitDuel();return MenuScreen==1;}
        if(Scenario==TEXT("setup")){ExitDuel();MenuScreen=2;BotCount=4;return true;}
        if(Scenario==TEXT("effects"))
        {Duel.Wounds[1]=2;Duel.Poison[2]=true;Duel.Frozen[3]=2;Duel.Shield[0]=true;SyncDuel();WoundDelta[0]=-1;bPolishFxCapture=true;return true;}
        if(Scenario==TEXT("victory")){Duel.Winner=0;Duel.Phase=EHookDuelPhase::Finished;Duel.Message=TEXT("¡Ganaste la partida!");SyncDuel();return true;}
        if(Scenario==TEXT("hover"))
        {SyncDuel();DiscardRemaining=0;State.Cancel();Hovered=State.Hand[0];PreviousHover=Hovered;HoverReadTime=1;return PreviewCardId()==Hovered&&!HasCardPanel();}
        if(Scenario==TEXT("six_players")){BotCount=5;StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);SyncDuel();DiscardRemaining=0;return Duel.PlayerCount==6&&PlayerView.CardCounts.Num()==6;}
        if(Scenario==TEXT("pause")){SetPause(true);return bPauseMenu;}
        if(Scenario==TEXT("pause_flow")){
            auto Key=[&](FKey K){OnKeyDown(FGeometry(),FKeyEvent(K,FModifierKeysState(),0,false,0,0));};
            Duel.Active=1;Duel.Phase=EHookDuelPhase::AwaitTurn;SyncDuel();DiscardRemaining=0;RivalDelay=0;
            Key(EKeys::P);TickDuel(5);if(!bPauseMenu||Duel.Phase!=EHookDuelPhase::AwaitTurn)return false;
            Key(EKeys::F);if(bManualControl)return false;Key(EKeys::F1);if(!bShowHelp)return false;Key(EKeys::Escape);if(bShowHelp||!bPauseMenu)return false;
            Key(EKeys::Escape);TickDuel(5);if(bPauseMenu||Duel.Phase==EHookDuelPhase::AwaitTurn)return false;
            Duel.Phase=EHookDuelPhase::Response;Duel.Stack={{101,1,12,{},0}};Duel.Priority=0;Duel.WindowOwner=1;Duel.WindowPhase=EHookDuelPhase::Attack;Duel.Hands[0]={56};SyncDuel();DiscardRemaining=0;
            SetPause(true);TickAssistance(5);if(Duel.Priority!=0)return false;SetPause(false);TickAssistance(1);const bool Passed=Duel.Priority!=0;bManualControl=true;return Passed;
        }
        if(Scenario==TEXT("hand_confirm"))
        {
            const int32 Id=44;Duel.Draw.Remove(Id);Duel.Discard.Remove(Id);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Id);Duel.Hands[0].Add(Id);
            Duel.Play(0,Id);for(int32 N=0;N<30&&Duel.Phase==EHookDuelPhase::Response;++N)Duel.PassResponse(Duel.DecisionPlayer());
            SyncDuel();DiscardRemaining=0;if(!HandChoosing())return false;
            const int32 A=State.Hand[0],B=State.Hand[1];ToggleHandChoice(A);if(HandChoiceReady())return false;ToggleHandChoice(A);if(!HandSelection.IsEmpty())return false;ToggleHandChoice(A);ToggleHandChoice(B);if(!HandChoiceReady())return false;
            ConfirmHandChoice();return !HandChoosing()&&Duel.Discard.Contains(A)&&Duel.Discard.Contains(B)&&Duel.ConservesCards()&&HandSelection.IsEmpty();
        }
        if(Scenario==TEXT("help")){bShowHelp=true;return true;}
        // Log siempre visible y cara del objetivo junto a la carta jugada: una carta dirigida a ti y otra a un rival.
        // Historial siempre visible a la izquierda (15/12/2026): un solo botón (arriba a la derecha) y L; sin tapar placas (1, 3 y 5 rivales) ni tu retrato.
        if(Scenario==TEXT("log_left")||Scenario==TEXT("log_hidden"))
        {
            // Cajón del historial (16/12/2026): cerrado al empezar, la pestaña lo abre y lo cierra, L y Esc también.
            bLogPrefsLocked=true;
            const FGeometry Root=FGeometry::MakeRoot(FVector2D(3840,2160),FSlateLayoutTransform());
            auto ClickTab=[&](){const FVector2D HB=HistoryButtonRect().GetCenter();OnMouseButtonDown(Root,FPointerEvent(0,HB,HB,TSet<FKey>({EKeys::LeftMouseButton}),EKeys::LeftMouseButton,0,FModifierKeysState()));FeedSlide=bFeedExpanded?1.f:0.f;};
            auto Clear=[&](int32 Bots)->bool
            {
                BotCount=Bots;StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);SyncDuel();DiscardRemaining=0;bFeedExpanded=true;FeedSlide=1;
                const FBox2D A=FeedRect();if(A.Max.Y>=PortraitCenter().Y-PortraitRadius)return false;
                for(int32 P=1;P<Duel.PlayerCount;++P)if(A.Intersect(RivalPlateRect(P)))return false;
                return true;
            };
            const bool Room=Clear(1)&&Clear(3); // con 5 rivales el cajón se superpone a propósito mientras está abierto
            StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);SyncDuel();DiscardRemaining=0;
            const bool Shown=!bFeedExpanded&&!FeedShown()&&FeedTabShown()&&FMath::IsNearlyZero(HistoryButtonRect().Min.X)&&!LogTabsShown()&&!EventStripShown();
            ClickTab();const bool Back=FeedShown()&&FMath::IsNearlyEqual(HistoryButtonRect().Min.X,FeedW)&&FMath::IsNearlyZero(FeedRect().Min.X);
            const bool Full=OverFeed(FVector2D(260,900))&&!OverFeed(FVector2D(FeedW+FeedTabW+40,900));
            ClickTab();const bool Hidden=!FeedShown()&&!bFeedExpanded;
            const bool Closed=!OverFeed(FVector2D(260,900));
            ToggleLog();FeedSlide=1;const bool KeyShow=FeedShown();
            OnKeyDown(Root,FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0));FeedSlide=bFeedExpanded?1.f:0.f;const bool KeyHide=!bFeedExpanded&&!FeedShown()&&!bPauseMenu;
            ToggleLog();FeedSlide=1;const bool KeyClose=FeedShown()&&!OverFeed(FVector2D(1920,1000));
            const bool Waiting=PanelInstruction().Len()>0&&PrimaryLabel()==TEXT("¡Disparar!");
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY log_left room=%d shown=%d hidden=%d back=%d full=%d closed=%d keys=%d%d%d turn=%d"),Room,Shown,Hidden,Back,Full,Closed,KeyHide,KeyShow,KeyClose,Waiting);
            bLogPrefsLocked=false;
            if(Scenario==TEXT("log_hidden")){bFeedExpanded=false;FeedSlide=0;bLogHidden=true;}
            return Room&&Shown&&Hidden&&Back&&Full&&Closed&&KeyHide&&KeyShow&&KeyClose&&Waiting;
        }
        // Ventana de elección (cancelar una acción o elegir jugador): comprueba que se abre con la opción elegida; la captura enseña las cartas y caras nuevas.
        // Miras de objetivo (16/12/2026): roja en el objetivo 1 y amarilla en el 2, como tras un Bullseyes.
        if(Scenario==TEXT("target_marks"))
        {
            BotCount=3;SetDuelCamera(0,false);StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);Duel.Targets={1,2};SyncDuel();DiscardRemaining=0;AimChanged=AnimationTime-1;
            return ShowTargetMarks()&&Duel.Primary==1&&Duel.Targets.Contains(2);
        }
        // Escena de cada bala (16/12/2026): reveal_0..reveal_9 la abren a mitad; reveal_skip la salta con una tecla; reveal_live dispara de verdad.
        if(Scenario.StartsWith(TEXT("reveal_me")))
        {
            // Lecler te dispara de verdad (reveal_meN = la bala N): escena de la bala, vuelo al duelo y tu mano siempre a la vista.
            const int32 Want=FCString::Atoi(*Scenario.Mid(9));
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{12,56,60,8,20}){Duel.Draw.Remove(Id);Duel.Hands[0].Add(Id);}
            auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
            for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==Want){Lead=Id;break;}
            if(Lead==INDEX_NONE)return false;
            B.DrawPile.Remove(Lead);B.DrawPile.Add(Lead);
            Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.Phase=EHookDuelPhase::Attack;
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;bManualControl=false;
            AdvanceDuel(1);
            return Duel.Phase==EHookDuelPhase::Revealing&&Controller->CurrentBulletType()==Want&&Duel.ConservesCards();
        }
        if(Scenario==TEXT("chain_recycle"))
        {
            // El mazo se agota con una carta resuelta todavía retenida en la cadena: vuelve al mazo con las demás y nada queda suelto.
            const double Was=AnimationTime;bManualControl=false;
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{0,12,16})Duel.Draw.Remove(Id);
            Duel.Active=1;Duel.Primary=Duel.Target=2;Duel.Targets={2};Duel.Serial=103;Duel.WindowPhase=EHookDuelPhase::Attack;Duel.WindowOwner=1;Duel.Phase=EHookDuelPhase::Response;Duel.Priority=2;Duel.Passes=0;
            Duel.Stack={{101,1,12,{},0},{102,1,0,{3},0},{103,2,16,{102},0}};SyncDuel();DiscardRemaining=0;
            auto Run=[&](float Seconds,TFunctionRef<bool()> Until)
            {for(float T=0;T<Seconds&&!Until();T+=.02f){AnimationTime+=.02;TickDuel(.02f);TickAssistance(.02f);TickDuelView(.02f);TickChain();DiscardRemaining=FMath::Max(0.f,DiscardRemaining-.02f);}};
            Run(20,[&]{return Duel.Stack.Num()==1;});const bool Held=HeldDiscards.Num()==2;
            Duel.Discard.Append(Duel.Draw);Duel.Draw.Reset();Duel.DrawOne(0);SyncDuel();const bool Rewinding=bDuelRecycling&&HeldDiscards.IsEmpty();
            Run(20,[&]{return Duel.Stack.IsEmpty()&&!bDuelRecycling&&HeldDiscards.IsEmpty()&&ChainFlights.IsEmpty();});
            const bool Good=Held&&Rewinding&&!bDuelRecycling&&Controller->ActionDiscardIds==Duel.Discard&&Deal.Discard==Duel.Discard&&Duel.ConservesCards();
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY chain_recycle held=%d rewinding=%d pile=%d/%d good=%d"),Held,Rewinding,Controller->ActionDiscardIds.Num(),Duel.Discard.Num(),Good);
            AnimationTime=Was;DropChain();return Good;
        }
        if(Scenario==TEXT("chain_hold"))
        {
            // Outlawed anula una carta de ataque: ninguna toca la pila hasta que acaba la cadena; después llegan las dos y en orden.
            const double Was=AnimationTime;bManualControl=false;
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{0,12,16})Duel.Draw.Remove(Id);
            Duel.Active=1;Duel.Primary=Duel.Target=2;Duel.Targets={2};Duel.Serial=103;Duel.WindowPhase=EHookDuelPhase::Attack;Duel.WindowOwner=1;Duel.Phase=EHookDuelPhase::Response;Duel.Priority=2;Duel.Passes=0;
            Duel.Stack={{101,1,12,{},0},{102,1,0,{3},0},{103,2,16,{102},0}};SyncDuel();DiscardRemaining=0;
            bool Early=false,Launched=false,Pile=false;float Took=0,Ended=-1;int32 Seen=0;
            for(;Took<20&&!Pile;Took+=.02f)
            {
                AnimationTime+=.02;TickDuel(.02f);TickAssistance(.02f);TickDuelView(.02f);TickChain();DiscardRemaining=FMath::Max(0.f,DiscardRemaining-.02f);
                if(!Duel.Stack.IsEmpty()){Early|=!Controller->ActionDiscardIds.IsEmpty();Seen=FMath::Max(Seen,StackView().Num());}
                else if(Ended<0)Ended=Took;
                Launched|=ChainFlights.Num()==3;Pile=Controller->ActionDiscardIds.Num()==3;
            }
            const bool Good=!Early&&Launched&&Pile&&Seen==3&&HeldDiscards.IsEmpty()&&Deal.Discard==Duel.Discard&&Duel.ConservesCards();
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY chain_hold early=%d kept=%d launched=%d landed=%d after=%.2f good=%d"),Early,Seen,Launched,Pile,Took-Ended,Good);
            AnimationTime=Was;DropChain();return Good;
        }
        if(Scenario==TEXT("stack_cut"))
        {
            // Bullseyes, Outlawed contra él y otro Outlawed que anula al primero: el anulado se queda en la lista, en gris.
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{0,16,17})Duel.Draw.Remove(Id);
            Duel.Active=1;Duel.Primary=Duel.Target=2;Duel.Targets={2};Duel.Serial=103;Duel.WindowPhase=EHookDuelPhase::Attack;Duel.WindowOwner=1;Duel.Phase=EHookDuelPhase::Response;Duel.Priority=0;Duel.Passes=0;
            Duel.Stack={{101,1,0,{3},0},{102,2,16,{101},0},{103,1,17,{102},0}};SyncDuel();DiscardRemaining=0;
            const bool Before=StackView().Num()==3;
            for(int32 N=0;N<4;++N)Duel.PassResponse(Duel.DecisionPlayer());
            Duel.Priority=0;SyncDuel();DiscardRemaining=0;
            const auto View=StackView();
            const bool Kept=View.Num()==3&&!View[0].bCut&&!View[0].bDone&&View[1].bCut&&View[1].Entry.Card==16&&View[2].bDone&&!Controller->ActionDiscardIds.Contains(17)&&!Controller->ActionDiscardIds.Contains(16);
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY stack_cut before=%d kept=%d"),Before,Kept);
            return Before&&Kept&&Duel.ConservesCards();
        }
        if(Scenario.StartsWith(TEXT("reveal_")))
        {
            BotCount=3;SetDuelCamera(0,false);StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);SyncDuel();DiscardRemaining=0;
            const FString Arg=Scenario.Mid(7);
            if(Arg.StartsWith(TEXT("live")))
            {
                // reveal_live = Eat Lead!; reveal_liveN = la bala N.
                const int32 Want=Arg.Len()>4?FCString::Atoi(*Arg.Mid(4)):0;
                auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
                for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==Want){Lead=Id;break;}
                if(Lead==INDEX_NONE)return false;
                B.DrawPile.Remove(Lead);B.DrawPile.Add(Lead);Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
                DuelPrimary();
                return Duel.Phase==EHookDuelPhase::Revealing&&Controller->CurrentBulletType()==Want;
            }
            if(Arg==TEXT("skip"))
            {
                ArmReveal(4,1,0,0);TickReveal(.02f);RevealAlpha=1;const bool Held=RevealHolding()&&RevealShown()&&ReadingTable();
                OnKeyDown(FGeometry(),FKeyEvent(EKeys::SpaceBar,FModifierKeysState(),0,false,0,0));
                UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY reveal_skip held=%d after=%d"),Held,RevealHolding());
                return Held&&RevealDropping();
            }
            if(!Arg.IsNumeric())return false;
            const int32 Type=FCString::Atoi(*Arg);if(Type<0||Type>9)return false;
            ArmReveal(Type,1,0,0);TickReveal(.02f);
            return RevealHolding()&&ReadingTable()&&!LogColumnAllowed();
        }
        if(Scenario==TEXT("notarget_lost"))
        {
            BotCount=3;StartDuel();Duel.NoTarget[2]=true;SyncDuel();Duel.Continue(0);SyncDuel();
            const bool Chosen=Duel.ChooseTarget(0,1);SyncDuel();
            const FString Line=Duel.Events.IsEmpty()?FString():EventLine(Duel.Events.Num()-1);
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY notarget_lost chosen=%d holder=%d line=%s"),Chosen,Duel.NoTarget[2],*Line);
            return Chosen&&!Duel.NoTarget[2]&&Line.Contains(TEXT("pierde No Target (apuntas a"));
        }
        if(Scenario==TEXT("choice_cards")||Scenario==TEXT("choice_players"))
        {
            BotCount=3;StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);SyncDuel();DiscardRemaining=0;ChoicePage=0;
            if(Scenario==TEXT("choice_cards"))
            {
                Duel.Stack={{101,1,60,{0},0},{102,2,24,{0},0}};
                Duel.OpenChoice(FHookLocalDuel::EChoice::CancelAction,0,TEXT("Outlawed · elige la acción que quieres cancelar"),{101,102});ChoiceSelected=101;
            }
            else {Duel.OpenChoice(FHookLocalDuel::EChoice::Target,0,TEXT("Snakebite · elige objetivo"),{1,2,3});ChoiceSelected=2;}
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY %s open=%d label=%s"),*Scenario,HasActionChoice(),*ChoiceLabel(ChoiceSelected));
            return HasActionChoice()&&!ChoiceLabel(ChoiceSelected).IsEmpty();
        }
        if(Scenario==TEXT("log_target"))
        {
            auto ToDiscard=[&](int32 Card){Duel.Draw.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);if(!Duel.Discard.Contains(Card))Duel.Discard.Add(Card);};
            const int32 First=24,Second=60;ToDiscard(First);ToDiscard(Second);
            Duel.Log(TEXT("ACCIÓN"),FString(TEXT("Bot 2 juega "))+FHookActionCardInfo::ForId(First).Name+TEXT(" → Tú · pendiente de respuesta."));
            Duel.Log(TEXT("RESPUESTA"),TEXT("Nadie responde."));
            Duel.Log(TEXT("ACCIÓN"),FString(TEXT("Tu personaje juega "))+FHookActionCardInfo::ForId(Second).Name+TEXT(" → Bot 1 · pendiente de respuesta."));
            Controller->ReconcileActionDiscard(Duel.Discard);SyncDuel();DiscardRemaining=0;
            const TArray<int32> To=LastPlayedTargets();
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY log_target top=%s targets=%d first=%d strip=%d"),FHookActionCardInfo::ForId(Deal.Discard.IsEmpty()?0:Deal.Discard.Last()).Name,To.Num(),To.IsEmpty()?-1:To[0],FeedShown());
            return To.Num()==1&&To[0]==1&&!FeedShown()&&Duel.ConservesCards(); // el historial empieza cerrado (cajón, 16/12/2026)
        }
        if(Scenario==TEXT("stack")||Scenario==TEXT("stack_targets")||Scenario==TEXT("stack5"))
        {if(Scenario==TEXT("stack5")){BotCount=5;StartDuel();}Duel.Play(0,Duel.Hands[0][0]);Duel.Phase=EHookDuelPhase::Response;Duel.Stack={{101,1,0,{2,3},0},{102,2,16,{101},0},{103,3,16,{102},0}};Duel.Priority=0;SyncDuel();DiscardRemaining=0;const bool Targets=Scenario==TEXT("stack_targets");TickTableRow(0);for(auto& C:TableRow)C.Born=AnimationTime-1;
            // La cadena está sobre el botón, sin recuadro; al pasar por la primera carta se ve a quién apunta.
            if(TableRow.Num()!=3)return false;
            AimMouse=TableRow[Targets?0:2].Pos-FVector2D(Targets?TableCardSize().X*.4f:0,0);return StackShown()&&TableCardAt(AimMouse)==(Targets?0:2)&&OverStack(AimMouse)&&TableRow[2].Pos.Y+TableCardSize().Y*.5f<BandBottom&&TableRow[0].Pos.X>BandLeft;}
        if(Scenario==TEXT("stack_hand"))
        {
            // Mirando una carta de tu mano la cadena sigue a la vista: se encoge y se aparta de la ficha.
            Duel.Phase=EHookDuelPhase::Response;Duel.WindowPhase=EHookDuelPhase::Attack;Duel.WindowOwner=1;Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};
            for(int32 Id:{12,16}){Duel.Draw.Remove(Id);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Id);}
            Duel.Hands[0].Add(16);Duel.Stack={{101,1,12,{},0}};Duel.Priority=0;SyncDuel();DiscardRemaining=0;bManualControl=false;
            Hovered=PreviousHover=16;HoverReadTime=1;TickTableRow(0);for(auto& C:TableRow)C.Born=AnimationTime-1;
            return StackShown()&&TableRow.Num()==1&&TableRow[0].Pos.X+TableCardSize().X*.5f<BandLeft&&PreviewCardId()==16;}
        if(Scenario.StartsWith(TEXT("help_")))
        {
            // help_yes / help_no / help_wait / help_all: el pie de la ficha explica qué pasa o por qué no.
            const bool No=Scenario==TEXT("help_no"),Wait=Scenario==TEXT("help_wait");const int32 Card=No?56:Scenario==TEXT("help_five")?36:12;
            BotCount=Scenario==TEXT("help_five")?5:3;StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);
            if(Wait){Duel.Active=1;Duel.Primary=Duel.Target=2;Duel.Targets={2};}
            for(int32 Id=0;Id<68;Id+=4){Duel.Draw.Remove(Id);Duel.Discard.Remove(Id);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Id);}
            if(Scenario==TEXT("help_all"))for(int32 Id=0;Id<68;Id+=4)Duel.Hands[0].Add(Id);else Duel.Hands[0]={0,12,36,56,16,28};
            SyncDuel();DiscardRemaining=0;bManualControl=false;Hovered=PreviousHover=Card;HoverReadTime=1;if(Scenario!=TEXT("help_all"))State.SelectedCard=Card;
            if(Scenario!=TEXT("help_all")){bool bOk=false;FString Head;const FString Help=CardHelp(Card,bOk,Head);UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY %s ok=%d text=%s"),*Scenario,bOk,*Help);return PreviewCardId()==Card&&!Help.IsEmpty()&&bOk==(!No&&!Wait);}
            // Las 17 cartas en cada pausa: siempre hay texto, coincide con lo que permite el reglamento y cabe en el pie.
            int32 Bad=0,Checked=0;
            for(const EHookDuelPhase Phase:{EHookDuelPhase::Attack,EHookDuelPhase::Defense,EHookDuelPhase::RevealResponse,EHookDuelPhase::Retaliation,EHookDuelPhase::GlobalResponse,EHookDuelPhase::Response,EHookDuelPhase::StartStates})
            {
                Duel.Phase=Phase;Duel.bInitial=true;Duel.BulletType=0;Duel.Stack.Reset();Duel.Wounds[0]=2;Duel.Wounds[2]=3;Duel.Poison[0]=true;
                const bool Own=Phase==EHookDuelPhase::Attack||Phase==EHookDuelPhase::StartStates;Duel.Active=Own?0:1;Duel.Primary=Own?1:0;Duel.Target=Own?1:0;Duel.Targets={Duel.Primary};Duel.Priority=0;
                if(Phase==EHookDuelPhase::Response){Duel.WindowPhase=EHookDuelPhase::Attack;Duel.WindowOwner=1;Duel.Stack={{901,1,13,{},0}};}
                for(int32 Id=0;Id<68;Id+=4)
                {
                    bool bOk=false;FString Head;const FString Help=CardHelp(Id,bOk,Head);const bool Rule=Duel.CardReason(0,Id).IsEmpty();const int32 Lines=WrapWords(Help,Barlow(36,600),716).Num();++Checked;
                    const bool Fine=!Help.IsEmpty()&&bOk==Rule&&Lines<=3&&!Help.Contains(TEXT("Bot "));if(!Fine)++Bad;
                    UE_LOG(LogTemp,Display,TEXT("HOC_HELP phase=%d %s ok=%d lines=%d%s | %s"),int32(Phase),FHookActionCardInfo::ForId(Id).Name,bOk,Lines,Fine?TEXT(""):TEXT(" MAL"),*Help);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY help_all checked=%d bad=%d"),Checked,Bad);return Bad==0&&Checked==119;
        }
        if(Scenario.StartsWith(TEXT("recap")))
        {
            // Turno del rival que te hiere y, al pasar el turno, el resumen sobre el botón.
            BotCount=Scenario==TEXT("recap5")?5:3;StartDuel();const int32 Last=Duel.PlayerCount-1;Duel.Active=Last;SyncDuel();ResetRecap();ObserveTurn();
            Duel.Continue(Last);const bool Shot=Duel.ChooseTarget(Last,0);Duel.Primary=Duel.Target=0;Duel.Targets={0};ObserveTurn();
            Duel.Log(TEXT("ACCIÓN"),Duel.Subject(Last)+TEXT(" juega High Noon · pendiente de respuesta."));
            Duel.Log(TEXT("BALA"),Duel.Subject(Last)+TEXT(" revela Rattlesnake!."));Duel.Wound(0);Duel.Poison[0]=true;
            if(Scenario!=TEXT("recap_one")){Duel.Log(TEXT("BALA"),Duel.Subject(Last)+TEXT(" revela Eat Lead!."));Duel.Wounds[1]=3;Duel.Wound(1);}
            Duel.EndTurn();SyncDuel();DiscardRemaining=0;RecapAt=AnimationTime-2;
            for(const auto& Line:Recap.Lines)UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY %s line=%s"),*Scenario,*Line.Key);
            const bool Shown=RecapShown()&&Recap.Actor==Last&&Recap.Target==0&&Recap.Cards==1&&Recap.Bullets.Num()==(Scenario==TEXT("recap_one")?1:2)&&Recap.Lines.Num()==(Scenario==TEXT("recap_one")?2:3);
            // Con la primera carta del turno nuevo deja de verse.
            const auto Keep=Duel.Stack;Duel.Stack={{901,0,12,{},0}};ObserveTurn();const bool Gone=!RecapShown();Duel.Stack=Keep;bRecapDone=false;
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY %s shot=%d shown=%d gone=%d"),*Scenario,Shot,Shown,Gone);return Shown&&Gone;
        }
        if(Scenario==TEXT("assist"))
        {Duel.Phase=EHookDuelPhase::Response;Duel.Stack={{101,1,12,{},0}};Duel.Priority=0;Duel.WindowOwner=1;Duel.WindowPhase=EHookDuelPhase::Attack;Duel.Hands[0]={56};SyncDuel();DiscardRemaining=0;bManualControl=false;AimMouse=FVector2D::ZeroVector;Hovered=INDEX_NONE;TickAssistance(.4f);if(Duel.Priority!=0)return false;TickAssistance(.5f);const bool Passed=Duel.Priority!=0;bManualControl=true;return Passed;}
        if(Scenario==TEXT("clean")||Scenario==TEXT("history")||Scenario==TEXT("feed"))
        {SyncDuel();DiscardRemaining=0;bFeedExpanded=Scenario==TEXT("history");FeedSlide=bFeedExpanded?1.f:0.f;bCleanFeedCapture=Scenario==TEXT("feed");return !HasCardPanel();}
        if(Scenario==TEXT("aim"))
        {
            Duel.Phase=EHookDuelPhase::ChooseTarget;Duel.Target=Duel.Primary=INDEX_NONE;SyncDuel();DiscardRemaining=0;
            AimMouse=SeatCenter(1);TableAimClick(AimMouse,EKeys::LeftMouseButton);
            return TableAiming()&&AimSelected==1&&Duel.Target==INDEX_NONE;
        }
        if(Scenario==TEXT("aim_flow"))
        {
            Duel.Phase=EHookDuelPhase::ChooseTarget;Duel.Target=Duel.Primary=INDEX_NONE;Duel.NoTarget[2]=true;SyncDuel();DiscardRemaining=0;
            PickAim(2);if(AimSelected!=INDEX_NONE)return false;
            PickAim(1);if(AimSelected!=1||Duel.Target!=INDEX_NONE)return false;
            TableAimClick(SeatCenter(1),EKeys::RightMouseButton);if(AimSelected!=INDEX_NONE)return false;
            PickAim(1);ConfirmTableAim();if(Duel.Phase!=EHookDuelPhase::Attack||Duel.Primary!=1)return false;
            const int32 Card=0;Duel.Draw.Remove(Card);Duel.Discard.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);Duel.Hands[0].Add(Card);
            SyncDuel();DiscardRemaining=0;State.SelectCard(Card);PlaySelected();DiscardRemaining=0;
            if(!TableAiming()||!Duel.Hands[0].Contains(Card))return false;
            TableAimClick(SeatCenter(2),EKeys::RightMouseButton);DiscardRemaining=0;
            if(HasActionChoice()||!Duel.Hands[0].Contains(Card))return false;
            // v0.8: No Target does not protect from Bullseyes, and Bullseyes adds exactly one target.
            State.SelectCard(Card);PlaySelected();DiscardRemaining=0;if(!AimAllowed(2))return false;PickAim(2);ConfirmTableAim();DiscardRemaining=0;
            return Duel.Phase==EHookDuelPhase::Response&&!Duel.Hands[0].Contains(Card)&&Duel.Stack.Last().Targets.Num()==1&&Duel.Stack.Last().Targets[0]==2;
        }
        // Rediseño v1, etapa 2: escenas de rivales para capturas.
        if(Scenario==TEXT("rivals3"))
        {
            Duel.Phase=EHookDuelPhase::Attack;Duel.Target=Duel.Primary=2;Duel.Targets={2};
            Duel.Wounds[0]=1;Duel.Wounds[1]=1;Duel.Wounds[2]=2;Duel.Poison[3]=true;SyncDuel();DiscardRemaining=0;
            return RivalCount()==3&&IsMarkedTarget(2)&&RivalAt(SeatCenter(2))==2&&Who(3)==TEXT("Feliciti");
        }
        // Rediseño v1, etapa 3: centro de la mesa con descartes de balas y de acciones.
        if(Scenario==TEXT("center"))
        {
            Duel.Phase=EHookDuelPhase::Attack;Duel.Target=Duel.Primary=2;Duel.Targets={2};Duel.Wounds[2]=1;
            for(int32 I=0;I<3;++I){const int32 Id=Duel.Hands[1].Pop();Duel.Discard.Add(Id);}
            Controller->ReconcileActionDiscard(Duel.Discard);
            auto& B=Controller->GetBulletRulesState();for(int32 I=0;I<4;++I)B.Discard.Add(B.DrawPile.Pop());B.Current=B.Discard.Last();
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            return DiscardSlotAt(FHookTableLayout::BulletDiscardCenter())==0&&DiscardSlotAt(FHookTableLayout::ActionDiscardCenter())==1
                &&OverDrum(FHookTableLayout::DrumCenter())&&OverDie(FHookTableLayout::DieCenter())&&OverActions(FHookTableLayout::ActionDeckCenter())
                &&!OverDrum(FHookTableLayout::BulletDiscardCenter())&&Duel.ConservesCards();
        }
        // Rediseño v1, etapa 4: tu lugar, la mano y el panel de acción.
        if(Scenario==TEXT("player")||Scenario==TEXT("player_defense"))
        {
            auto Give=[&](int32 Card){Duel.Draw.Remove(Card);Duel.Discard.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);Duel.Hands[0].Add(Card);};
            if(Scenario==TEXT("player"))
            {
                Give(12);Give(56);
                Duel.Phase=EHookDuelPhase::Attack;Duel.Target=Duel.Primary=2;Duel.Targets={2};Duel.Wounds[0]=1;Duel.Wounds[2]=2;Duel.Poison[3]=true;
                SyncDuel();DiscardRemaining=0;
                return CardPlayable(12)&&CardLift(12)>=FHookHandFanLayout::MinPlayableLift&&!CardPlayable(56)&&!CardDimmed(56)&&PrimaryLabel()==TEXT("¡Disparar!")
                    &&OverPrimary(PrimaryRect().GetCenter())&&!OverPrimary(SecondaryRect().GetCenter())&&OverHistoryButton(HistoryButtonRect().GetCenter())
                    &&OverPauseButton(MenuButtonRect().GetCenter())&&AimAnchor(0)==PortraitCenter();
            }
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{4,8,48,56,20})Give(Id);
            auto& B=Controller->GetBulletRulesState();B.DrawPile.Remove(5);B.Current=5;B.Discard={5};
            Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.Phase=EHookDuelPhase::Defense;Duel.BulletType=1;Duel.Wounds[0]=2;
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            return CardPlayable(8)&&!CardDimmed(8)&&CardDimmed(56)&&CardLift(56)==0.f;
        }
        // Rediseño v1, etapa 6: pantallas fuera de la mesa.
        if(Scenario==TEXT("screen_home"))
        {
            ExitDuel();MenuFocus=0;
            return MenuScreen==1&&MenuHit(HomeButtonRect(0).GetCenter())==0&&MenuHit(HomeButtonRect(1).GetCenter())==INDEX_NONE&&MenuHit(HomeButtonRect(3).GetCenter())==3;
        }
        if(Scenario==TEXT("screen_setup"))
        {
            ExitDuel();MenuActivate(2);if(MenuScreen!=2)return false;
            MenuActivate(4);MenuActivate(13);MenuActivate(21);MenuFocus=30;
            if(LocalCast!=4||BotCount!=4||BotDifficulty!=1||MenuHit(SetupRect(30).GetCenter())!=30)return false;
            // Sentarse: los bots sortean entre los otros cuatro personajes y nunca repiten el tuyo.
            MenuActivate(30);if(MenuScreen!=0||!bDuel||Duel.PlayerCount!=5)return false;
            for(int32 P=1;P<5;++P)if(CastOf(P)==LocalCast)return false;
            TSet<int32> Seen;for(int32 P=1;P<5;++P)Seen.Add(CastOf(P));
            const bool Ok=Seen.Num()==4;
            ExitDuel();MenuActivate(2);MenuFocus=30;
            return Ok&&MenuScreen==2;
        }
        if(Scenario==TEXT("screen_victory")||Scenario==TEXT("screen_draw"))
        {
            // Tres caídas con su causa tomada del registro, como en una partida real.
            SyncDuel();DiscardRemaining=0;TickFalls();
            Duel.Log(TEXT("TURNO"),TEXT("Turno de Bot 1."));Duel.Log(TEXT("BALA"),TEXT("Bot 1 revela Bite the Dust!."));Duel.Wounds[2]=4;TickFalls();
            Duel.Log(TEXT("TURNO"),TEXT("Turno de Bot 2."));Duel.Log(TEXT("BALA"),TEXT("Bot 2 revela @#$%!."));Duel.Wounds[0]=4;TickFalls();
            // Una carta sin daño (Switcheroo) no se lleva la caída; Purrfect Payback jugado después de la bala, sí.
            Duel.Log(TEXT("TURNO"),TEXT("Turno de Bot 3."));Duel.Log(TEXT("BALA"),TEXT("Bot 3 revela Eat Lead!."));Duel.Log(TEXT("ACCIÓN"),TEXT("Bot 1 juega Switcheroo → Bot 3 · pendiente de respuesta."));Duel.Log(TEXT("ACCIÓN"),TEXT("Bot 3 juega Purrfect Payback · pendiente de respuesta."));Duel.Wounds[1]=4;TickFalls();
            if(Scenario==TEXT("screen_draw")){Duel.Wounds[3]=4;TickFalls();Duel.Winner=INDEX_NONE;}else Duel.Winner=3;
            Duel.Phase=EHookDuelPhase::Finished;Duel.Message=TEXT("Fin de la partida.");SyncDuel();DiscardRemaining=0;
            return Falls.Num()==(Scenario==TEXT("screen_draw")?4:3)&&Falls[0].Player==2&&Falls[0].Cause==TEXT("Bite the Dust! de Lecler")
                &&Falls[1].Cause==TEXT("@#$%!")&&Falls[2].Cause==TEXT("Purrfect Payback de Feliciti")&&VictoryShown()&&VictoryHit(VictoryButtonRect(2).GetCenter())==2;
        }
        // Verificación de las etapas 3 a 5 (11/12/2026).
        if(Scenario==TEXT("verify_drum"))
        {
            // Revelar una bala gira el tambor una recámara (60° en 0,35 s); la carta vuela hasta "Última".
            SyncDuel();DiscardRemaining=0;SyncDrum();const float Before=DrumTo;const int32 Left=Controller->RemainingBullets();
            DuelPrimary();SyncDrum();
            const bool Ok=Controller->IsBulletRevealing()&&Controller->RemainingBullets()==Left-1&&FMath::IsNearlyEqual(DrumTo-Before,60.f)&&FMath::IsNearlyEqual(DrumSpinTime,.35f);
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY drum spin=%.1f time=%.2f remaining=%d->%d"),DrumTo-Before,DrumSpinTime,Left,Controller->RemainingBullets());
            return Ok;
        }
        if(Scenario==TEXT("verify_restock"))
        {
            // Tambor vacío: la recarga da una vuelta completa (360° en 0,9 s).
            auto& B=Controller->GetBulletRulesState();B.Discard.Append(B.DrawPile);B.DrawPile.Reset();B.Current=B.Discard.Last();
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;SyncDrum();
            DrumFrom=DrumTo;DrumSpinStart=-100; // vaciar el mazo de golpe también gira: se mide solo la recarga
            const float Before=DrumTo;const bool Could=Controller->CanRestockBullets();
            const bool Started=Controller->RestockBullets();SyncDrum();
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY restock could=%d started=%d spin=%.1f time=%.2f"),Could,Started,DrumTo-Before,DrumSpinTime);
            return Could&&Started&&FMath::IsNearlyEqual(DrumTo-Before,360.f)&&FMath::IsNearlyEqual(DrumSpinTime,.9f);
        }
        if(Scenario==TEXT("verify_wall")||Scenario==TEXT("verify_wall7")||Scenario==TEXT("verify_defense_big"))
        {
            // Mano grande: diez cartas jugables y dos que no.
            auto Give=[&](int32 Card){Duel.Draw.Remove(Card);Duel.Discard.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);Duel.Hands[0].Add(Card);};
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            const bool Defense=Scenario==TEXT("verify_defense_big");
            if(Defense)
            {
                auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
                for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==0){Lead=Id;break;}
                if(Lead==INDEX_NONE)return false;
                B.DrawPile.Remove(Lead);B.Current=Lead;B.Discard={Lead};
                Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.Phase=EHookDuelPhase::Defense;Duel.BulletType=0;Duel.Wounds[0]=1;
                Controller->RefreshBulletRulesPresentation();
            }
            else {Duel.Phase=EHookDuelPhase::Attack;Duel.Target=Duel.Primary=2;Duel.Targets={2};}
            const int32 Want=Scenario==TEXT("verify_wall7")?7:10;int32 Playable=0,Other=0;
            for(int32 Id=0;Id<68&&(Playable<Want||Other<2);++Id)
            {
                if(!Duel.Draw.Contains(Id))continue;
                Give(Id);const bool Ok=Duel.CardReason(0,Id).IsEmpty();
                if(Ok&&Playable<Want)++Playable;else if(!Ok&&Other<2)++Other;else{Duel.Hands[0].Remove(Id);Duel.Draw.Add(Id);}
            }
            SyncDuel();DiscardRemaining=0;if(Defense)DefenseAlpha=1;
            int32 Lifted=0;float MinLift=10000,MaxLift=0,Clearance=10000;
            for(int32 I=0;I<State.Hand.Num();++I)
            {
                const int32 Id=State.Hand[I];if(!CardPlayable(Id))continue;++Lifted;
                const float Lift=CardLift(Id);MinLift=FMath::Min(MinLift,Lift);MaxLift=FMath::Max(MaxLift,Lift);
                Clearance=FMath::Min(Clearance,FHookHandFanLayout::SafeLift(I,State.Hand.Num())-Lift);
            }
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY %s hand=%d playable=%d lift=%.0f-%.0f clearance=%.0f"),*Scenario,State.Hand.Num(),Lifted,MinLift,MaxLift,Clearance);
            return State.Hand.Num()==Want+2&&Lifted==Want&&MinLift>=FHookHandFanLayout::MinPlayableLift&&Clearance>=-5.f&&Duel.ConservesCards()&&(!Defense||DefenseMomentWanted());
        }
        if(Scenario==TEXT("verify_explorer_actions")||Scenario==TEXT("verify_explorer_bullets"))
        {
            // Explorador de descartes abierto como lo abre el clic sobre la pila en partida.
            for(int32 I=0;I<6;++I){const int32 Id=Duel.Hands[1+I%3].Pop();Duel.Discard.Add(Id);}
            Controller->ReconcileActionDiscard(Duel.Discard);
            auto& B=Controller->GetBulletRulesState();for(int32 I=0;I<5;++I)B.Discard.Add(B.DrawPile.Pop());B.Current=B.Discard.Last();
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            const bool Bullets=Scenario==TEXT("verify_explorer_bullets");
            const int32 Slot=DiscardSlotAt(Bullets?FHookTableLayout::BulletDiscardCenter():FHookTableLayout::ActionDiscardCenter());
            if(Slot==INDEX_NONE)return false;
            InspectSlot=Slot;InspectIndex=0;InspectSelected=INDEX_NONE;InspectCards=Slot==0?Controller->GetBulletDiscard():Deal.Discard;
            Algo::Reverse(InspectCards);Hovered=INDEX_NONE;State.Cancel();
            // Clics de verdad en la ventana encogida: segunda carta, clic en tu mano (cierra), abrir otra vez y botón Cerrar.
            const FGeometry G=GetCachedGeometry();
            auto Click=[&](FVector2D P){const FVector2D At=G.LocalToAbsolute(P);OnMouseButtonDown(G,FPointerEvent(0,At,At,TSet<FKey>(),EKeys::LeftMouseButton,0,FModifierKeysState()));};
            auto Win=[&](FVector2D P){Click(ModalOffset()+P*ModalScale);};
            const int32 Total=InspectCards.Num();
            Win(FVector2D(1210,777));const bool Card=InspectSelected==1&&InspectSlot==Slot;
            Click(FVector2D(1920,1900));const bool Hand=InspectSlot==INDEX_NONE;
            InspectSlot=Slot;Win(FVector2D(3075,283));const bool Close=InspectSlot==INDEX_NONE;
            InspectSlot=Slot;InspectSelected=1;
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY explorer_clicks card=%d hand=%d close=%d"),Card,Hand,Close);
            return Card&&Hand&&Close&&InspectSlot==(Bullets?0:1)&&Total==(Bullets?5:6);
        }
        if(Scenario.StartsWith(TEXT("moment_discard")))
        {
            // Guns Down en plena defensa: los descartes se eligen en la misma mano, sin volver a la mesa.
            auto Give=[&](int32 Card){Duel.Draw.Remove(Card);Duel.Discard.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);Duel.Hands[0].Add(Card);};
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{12,56,60,8,20})Give(Id);
            auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
            for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==0){Lead=Id;break;}
            if(Lead==INDEX_NONE)return false;
            B.DrawPile.Remove(Lead);B.Current=Lead;B.Discard={Lead};
            Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.Phase=EHookDuelPhase::Defense;Duel.BulletType=0;Duel.Wounds[0]=1;
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;DefenseAlpha=1;
            auto Click=[&](FVector2D P){DefenseMomentClick(P,EKeys::LeftMouseButton);};
            auto Card=[&](int32 Id){Click(MomentCardPoint(State.Hand.IndexOfByKey(Id)));};
            Card(8);Click(MomentMainRect().GetCenter());DiscardRemaining=0;
            for(int32 N=0;N<30&&Duel.Phase==EHookDuelPhase::Response;++N)Duel.PassResponse(Duel.DecisionPlayer());
            SyncDuel();DiscardRemaining=0;
            const bool Stay=DuelHandChoosing()&&DefenseMomentShown();if(!Stay)return false;
            Card(12);const bool One=HandSelection.Num()==1&&HandSelection.Contains(12);
            Card(12);const bool Off=HandSelection.IsEmpty();Card(12);
            const FHookLocalDuel Saved=Duel;const TArray<int32> Picked=HandSelection;
            Click(MomentMainRect().GetCenter());
            const bool Done=Duel.Discard.Contains(12)&&!Duel.Hands[0].Contains(12)&&Duel.ConservesCards();
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY moment_discard stay=%d one=%d off=%d done=%d phase=%d"),Stay,One,Off,Done,int32(Duel.Phase));
            // Para la captura: la elección con una carta marcada, antes de confirmar.
            Duel=Saved;SyncDuel();DiscardRemaining=0;HandSelection=Picked;State.SelectedCard=INDEX_NONE;bCleanHandHoverCapture=true;
            const bool Kept=DefenseMomentShown();if(Scenario.EndsWith(TEXT("_pause")))SetPause(true);
            return One&&Off&&Done&&Kept;
        }
        if(Scenario==TEXT("verify_defense_flow"))
        {
            // Ventana de defensa jugada con clics de punta a punta: elegir Steel Shield, jugarla, resolver y volver a la mesa.
            auto Give=[&](int32 Card){Duel.Draw.Remove(Card);Duel.Discard.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);Duel.Hands[0].Add(Card);};
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{12,56,60,8,20})Give(Id);
            auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
            for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==0){Lead=Id;break;}
            if(Lead==INDEX_NONE)return false;
            B.DrawPile.Remove(Lead);B.Current=Lead;B.Discard={Lead};
            Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.Phase=EHookDuelPhase::Defense;Duel.BulletType=0;Duel.Wounds[0]=1;
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;DefenseAlpha=1;
            if(!DefenseMomentShown())return false;
            const int32 I=State.Hand.IndexOfByKey(56);
            DefenseMomentClick(MomentCardPoint(I),EKeys::LeftMouseButton);
            const bool Picked=State.SelectedCard==56;
            DefenseMomentClick(MomentMainRect().GetCenter(),EKeys::LeftMouseButton);DiscardRemaining=0;
            const bool Played=!Duel.Hands[0].Contains(56);
            for(int32 N=0;N<30&&Duel.Phase==EHookDuelPhase::Response;++N)Duel.PassResponse(Duel.DecisionPlayer());
            SyncDuel();DiscardRemaining=0;
            const bool Blocked=Duel.bBlocked||Duel.bPrevented||Duel.Shield[0];
            if(DefenseMomentWanted()){DefenseAlpha=1;DefenseMomentClick(MomentMainRect().GetCenter(),EKeys::LeftMouseButton);DiscardRemaining=0;}
            TickMoments(.5f);
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY defense_flow picked=%d played=%d blocked=%d phase=%d wounds=%d moment=%d"),Picked,Played,Blocked,int32(Duel.Phase),Duel.Wounds[0],DefenseMomentWanted());
            return Picked&&Played&&Blocked&&Duel.Wounds[0]==1&&!DefenseMomentWanted()&&Duel.ConservesCards();
        }
        // Rediseño v1, etapa 5: momentos de cámara.
        if(Scenario==TEXT("moment_defense")||Scenario==TEXT("moment_defense_pick")||Scenario==TEXT("moment_defense_no"))
        {
            auto Give=[&](int32 Card){Duel.Draw.Remove(Card);Duel.Discard.Remove(Card);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Card);Duel.Hands[0].Add(Card);};
            for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            for(int32 Id:{12,56,60,8,20})Give(Id);
            auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
            for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==0){Lead=Id;break;}
            if(Lead==INDEX_NONE)return false;
            B.DrawPile.Remove(Lead);B.Current=Lead;B.Discard={Lead};
            Duel.Active=1;Duel.Primary=Duel.Target=0;Duel.Targets={0};Duel.Phase=EHookDuelPhase::Defense;Duel.BulletType=0;Duel.Wounds[0]=1;
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            if(Scenario!=TEXT("moment_defense"))State.SelectCard(Scenario==TEXT("moment_defense_no")?12:56);
            DefenseAlpha=1;
            const int32 I=State.Hand.IndexOfByKey(56);
            return DefenseMomentWanted()&&CardPlayable(56)&&!CardPlayable(12)&&I!=INDEX_NONE&&MomentCardAt(MomentCardPoint(I))==56
                &&DefensePendingDamage()&&!OverStack(FVector2D(3000,1000));
        }
        if(Scenario==TEXT("blast_live"))
        {
            // Camino real: @#$%! arriba del tambor y disparo desde tu ataque: escena, respuestas, explosión y heridas a todos.
            auto& B=Controller->GetBulletRulesState();int32 Boom=INDEX_NONE;
            for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==2){Boom=Id;break;}
            if(Boom==INDEX_NONE)return false;
            B.DrawPile.Remove(Boom);B.DrawPile.Add(Boom);Duel.Frozen[2]=2;Duel.Wounds[1]=3;
            for(int32 P=1;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
            Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            DuelPrimary();
            return Duel.Phase==EHookDuelPhase::Revealing&&Controller->CurrentBulletType()==2;
        }
        if(Scenario==TEXT("blast"))
        {
            // La explosión recién ocurrida: Lecler cae, FILO (congelado) se libra y la partida sigue.
            auto& B=Controller->GetBulletRulesState();B.DrawPile.Remove(6);B.Current=6;B.Discard={6};
            Duel.Active=0;Duel.Primary=Duel.Target=1;Duel.Targets={1};Duel.BulletType=2;Duel.Wounds[1]=3;Duel.Frozen[2]=2;Duel.Noon=0;
            Duel.Phase=EHookDuelPhase::RevealResponse;Duel.RevealIndex=0;Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
            const bool Table=!DefenseMomentWanted()&&!SpectatorWanted()&&!InDefenseFlow();
            for(int32 N=0;N<8&&Duel.Phase==EHookDuelPhase::RevealResponse;++N)Duel.Continue(Duel.DecisionPlayer());
            SyncDuel();DiscardRemaining=0;
            const bool Hit=Duel.Blasts==1&&Duel.Wounds[0]==1&&!Duel.Alive(1)&&Duel.Wounds[2]==0&&Duel.Wounds[3]==1;
            const bool Kept=Controller->GetBulletRulesState().Discard.Contains(6);
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY blast table=%d hit=%d kept=%d holding=%d phase=%d"),Table,Hit,Kept,BlastHolding(),int32(Duel.Phase));
            return Table&&Hit&&Kept&&BlastHolding()&&ReadingTable()&&Controller->IsBulletRevealing()&&Duel.ConservesCards();
        }
        // Rediseño v1, etapa 7: duelo como espectador (Bot 1 dispara a Bot 2).
        if(Scenario.StartsWith(TEXT("spectator_")))
        {
            auto Setup=[&](const TArray<int32>& LocalHand,EHookDuelPhase Phase)->bool
            {
                for(int32 P=0;P<Duel.PlayerCount;++P){Duel.Draw.Append(Duel.Hands[P]);Duel.Hands[P].Reset();}
                for(const auto& A:Duel.Stack)Duel.Draw.Add(A.Card);
                // Una carta que la escena anterior dejó a medio resolver vuelve al mazo (si no, ConservesCards falla según el orden).
                if(Duel.ResolvingCard!=INDEX_NONE){Duel.Draw.Add(Duel.ResolvingCard);Duel.ResolvingCard=INDEX_NONE;}
                Duel.Draw.Append(Duel.Discard);Duel.Discard.Reset();Duel.Stack.Reset();Duel.Effects.Reset();ResetSpectatorShot();
                for(int32 Id:LocalHand){Duel.Draw.Remove(Id);Duel.Hands[0].Add(Id);}
                for(int32 P=1;P<Duel.PlayerCount;++P)for(int32 K=0;K<3;++K)Duel.Hands[P].Add(Duel.Draw.Pop());
                auto& B=Controller->GetBulletRulesState();int32 Lead=INDEX_NONE;
                for(int32 Id:B.DrawPile)if(FHookBulletDeckState::TypeOf(Id)==0){Lead=Id;break;}
                if(Lead==INDEX_NONE)return false;
                B.DrawPile.Remove(Lead);B.Current=Lead;B.Discard={Lead};
                Duel.Active=1;Duel.Primary=Duel.Target=2;Duel.Targets={2};Duel.BulletType=0;Duel.Sender=INDEX_NONE;Duel.bSecondary=Duel.bSnakeDamage=false;Duel.bBlocked=Duel.bPrevented=false;
                Duel.Wounds[2]=1;Duel.Phase=Phase;
                if(Phase==EHookDuelPhase::Response){Duel.Draw.Remove(56);Duel.Stack={{101,2,56,{},Duel.EffectSerial}};Duel.WindowPhase=EHookDuelPhase::Defense;Duel.WindowOwner=2;Duel.Priority=0;}
                Controller->RefreshBulletRulesPresentation();SyncDuel();DiscardRemaining=0;
                TickSpectator(0);SpectatorAlpha=1;return true;
            };
            if(Scenario==TEXT("spectator_basic"))
            {
                // Sin cartas para responder: "Saltar" pasa la respuesta y, con el bot decidiendo, adelanta su turno.
                if(!Setup({4,8,12,44},EHookDuelPhase::Response))return false;
                auto Playable=[&]{return State.Hand.ContainsByPredicate([&](int32 Id){return CardPlayable(Id);});};
                const bool Pass=SpectatorShown()&&!Playable()&&!DefenseMomentWanted();
                SpectatorSkip();const bool Passed=Duel.Priority!=0||Duel.Phase!=EHookDuelPhase::Response;
                if(!Setup({4,8,12,44},EHookDuelPhase::Defense))return false;
                const bool Shown=SpectatorShown()&&SpectatorRows().Num()<2&&RivalDelay>=SpectatorBeat()-.01f;
                SpectatorSkip();const bool BotSkip=RivalDelay<=0.f;
                RivalDelay=SpectatorBeat();
                UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY spectator_basic pass=%d passed=%d shown=%d botskip=%d"),Pass,Passed,Shown,BotSkip);
                return Pass&&Passed&&Shown&&BotSkip&&Duel.ConservesCards();
            }
            if(Scenario==TEXT("spectator_respond"))
            {
                // Bot 2 bloquea con Steel Shield y te llega la prioridad: juegas Outlawed desde tu mano, sin salir del duelo.
                if(!Setup({16,12,44,4,8},EHookDuelPhase::Response))return false;
                const int32 At=State.Hand.IndexOfByKey(16);
                const bool Offer=SpectatorShown()&&CardPlayable(16)&&!CardPlayable(12)&&At!=INDEX_NONE;
                DefenseMomentClick(MomentCardPoint(At),EKeys::LeftMouseButton);
                const bool Table=SpectatorWanted()&&State.SelectedCard==16&&MomentClickable(MomentMainRect().GetCenter());
                PlaySelected();DiscardRemaining=0;
                if(Duel.Phase==EHookDuelPhase::ActionChoice)Duel.ChooseAction(0,101);
                SyncDuel();DiscardRemaining=0;TickSpectator(.016f);
                const bool Played=Duel.Stack.Num()==2&&Duel.Stack.Last().Card==16&&Duel.Stack.Last().Targets.Contains(101);
                const bool Back=SpectatorWanted();
                UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY spectator_respond offer=%d table=%d played=%d back=%d"),Offer,Table,Played,Back);
                const bool Ok=Offer&&Table&&Played&&Back&&Duel.ConservesCards();
                // Para la captura: tu mano con Outlawed listo, antes de jugarlo.
                Setup({16,12,44,4,8},EHookDuelPhase::Response);
                return Ok;
            }
            if(Scenario==TEXT("spectator_multi"))
            {
                // Bullseyes: Bot 2 (principal) y Bot 3 (por Bullseyes). El duelo no se cierra entre objetivos.
                if(!Setup({4,8,12,44},EHookDuelPhase::Defense))return false;
                Duel.Targets={2,3};Duel.Effects={{3,0,0}};Duel.Log(TEXT("RESUELVE"),FHookActionCardInfo::ForId(0).Name);
                SyncDuel();DiscardRemaining=0;TickSpectator(0);SpectatorAlpha=1;
                const TArray<FSpectatorRow> Before=SpectatorRows();
                const bool Queue=Before.Num()==2&&Before[0].Player==2&&Before[0].Step==1&&Before[1].Player==3&&Before[1].Step==2&&Before[1].Note.Contains(TEXT("Bullseyes"));
                Duel.Resolve(2);if(Duel.Phase==EHookDuelPhase::Retaliation)Duel.Continue(2);
                if(Duel.Phase==EHookDuelPhase::AwaitDefense)Duel.Continue(3);
                SyncDuel();DiscardRemaining=0;TickSpectator(.016f);
                const TArray<FSpectatorRow> After=SpectatorRows();
                const bool Advanced=Duel.Target==3&&After.Num()==2&&After[0].Player==2&&After[0].Step==0&&After[0].Note==TEXT("−1")&&After[1].Player==3&&After[1].Step==1;
                const bool StillOpen=SpectatorShown()&&SpectatorFigureAge<.2f;
                UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY spectator_multi queue=%d advanced=%d open=%d note=%s"),Queue,Advanced,StillOpen,After.Num()?*After[0].Note:TEXT("-"));
                return Queue&&Advanced&&StillOpen&&Duel.ConservesCards();
            }
            if(Scenario==TEXT("spectator_setting"))
            {
                // "Solo cuando me afecta": la misma bala entre bots no abre el duelo (no se guarda: es una prueba).
                SetDuelCamera(1,false);
                if(!Setup({4,8,12,44},EHookDuelPhase::Defense))return false;
                TickSpectator(.5f);
                const bool Hidden=!SpectatorWanted()&&!SpectatorShown()&&SpectatorAlpha==0.f&&!DefenseMomentWanted();
                UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY spectator_setting hidden=%d camera=%s"),Hidden,DuelCameraLabel(DuelCamera));
                return Hidden;
            }
            return false;
        }
        if(Scenario==TEXT("rivals1")){BotCount=1;StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);SyncDuel();DiscardRemaining=0;return RivalCount()==1&&RivalAt(SeatCenter(1))==1;}
        if(Scenario==TEXT("rivals5"))
        {
            BotCount=5;StartDuel();Duel.Continue(0);Duel.ChooseTarget(0,1);
            Duel.Active=3;Duel.Phase=EHookDuelPhase::Attack;Duel.Target=Duel.Primary=1;Duel.Targets={1};
            Duel.Wounds[2]=4;Duel.Frozen[4]=1;Duel.NoTarget[5]=true;Duel.Wounds[1]=3;
            // El log cuenta el turno que se ve (antes quedaban las líneas de tu turno 1: "Tu personaje tiene el turno").
            Duel.Events.Reset();Duel.Log(TEXT("TURNO"),TEXT("Bot 3 tiene el turno."));Duel.Log(TEXT("ROBO"),TEXT("Bot 3 roba 1 acción."));Duel.Log(TEXT("OBJETIVO"),TEXT("Bot 3 apunta a Bot 1."));
            for(int32 P=0;P<6;++P){PreviousWounds[P]=Duel.Wounds[P];PreviousNoTarget[P]=Duel.NoTarget[P];}
            SyncDuel();DiscardRemaining=0;
            bool Hits=true;for(int32 P=1;P<=5;++P)Hits&=RivalAt(SeatCenter(P))==P;
            // Panel limpio: esperando a otro, el botón nombra a quien decide y no hay texto encima.
            return RivalCount()==5&&Hits&&IsMarkedTarget(1)&&!IsMarkedTarget(2)&&PrimaryLabel()==FString::Printf(TEXT("Esperando a %s…"),*Who(3));
        }
        if(Scenario==TEXT("poison"))
        {
            Duel.Phase=EHookDuelPhase::AwaitTurn;Duel.Poison[0]=true;Duel.Wounds[0]=3;
            Duel.Continue(0);Duel.Continue(0);SyncDuel();DiscardRemaining=0;
            // Clics de verdad en la ventana encogida: elegir "omitir robo" y confirmar.
            const FGeometry G=GetCachedGeometry();
            auto Win=[&](FVector2D P){const FVector2D At=G.LocalToAbsolute(ModalOffset()+P*ModalScale);OnMouseButtonDown(G,FPointerEvent(0,At,At,TSet<FKey>(),EKeys::LeftMouseButton,0,FModifierKeysState()));};
            Win(FVector2D(1210,750));const bool Second=ChoiceSelected==1;Win(FVector2D(800,750));
            const FHookLocalDuel Saved=Duel;const int32 Was=ChoiceSelected;
            Win(FVector2D(2760,1805));const bool Confirmed=!HasActionChoice()&&Duel.Wounds[0]==3;
            UE_LOG(LogTemp,Display,TEXT("HOC_VERIFY choice_clicks second=%d first=%d confirmed=%d"),Second,Was==0,Confirmed);
            Duel=Saved;SyncDuel();DiscardRemaining=0;ChoiceSelected=Was;if(!Second||!Confirmed)return false;
            return HasActionChoice()&&Duel.Choice==FHookLocalDuel::EChoice::PoisonDraw&&ChoiceSelected==0;
        }
        const int32 Id=Scenario==TEXT("target")?0:(Scenario==TEXT("hand")||Scenario==TEXT("hand_hover"))?44:Scenario==TEXT("guns_hand")?8:12;
        Duel.Draw.Remove(Id);Duel.Discard.Remove(Id);for(int32 P=0;P<Duel.PlayerCount;++P)Duel.Hands[P].Remove(Id);Duel.Hands[0].Add(Id);
        SyncDuel();DiscardRemaining=0;State.SelectCard(Id);
        if(Scenario==TEXT("attack"))return HasCardPanel()&&Duel.CardReason(0,Id).IsEmpty();
        PlaySelected();
        if(Scenario==TEXT("target"))
        {
            if(!HasActionChoice())return false;DiscardRemaining=0;
            AimMouse=SeatCenter(Duel.ChoiceOptions[0]);TableAimClick(AimMouse,EKeys::LeftMouseButton);
            return ChoiceSelected!=INDEX_NONE&&Duel.Hands[0].Contains(Id);
        }
        if(Scenario==TEXT("hand")||Scenario==TEXT("hand_hover")||Scenario==TEXT("guns_hand"))
        {
            for(int32 N=0;N<30&&Duel.Phase==EHookDuelPhase::Response;++N)Duel.PassResponse(Duel.DecisionPlayer());
            SyncDuel();DiscardRemaining=0;ToggleHandChoice(State.Hand[0]);
            if(Scenario==TEXT("hand_hover")){bCleanHandHoverCapture=true;ToggleHandChoice(State.Hand[1]);Hovered=State.Hand[1];PreviousHover=Hovered;HoverReadTime=1;return HandChoosing()&&HandChoiceReady()&&HandSelection.Num()==2;}
            return HandChoosing()&&HandSelection.Num()==1;
        }
        return Duel.Phase==EHookDuelPhase::Response&&!Duel.Stack.IsEmpty();
    }
#endif
private:
#include "BetaMenu.inl"
#include "LocalDuelUi.inl"
#include "DuelChoiceUi.inl"
#include "VisualSignals.inl"
#include "ContextualTableUi.inl"
#include "ArenaFlowUi.inl"
#include "PolishUi.inl"
#include "CleanTableUi.inl"
#include "RivalsUi.inl"
#include "CenterTableUi.inl"
#include "PlayerAreaUi.inl"
#include "MomentsUi.inl"
#include "BulletMomentsUi.inl"
#include "ScreensUi.inl"
#include "SpectatorUi.inl"
#include "DuelViewUi.inl"
#include "ChainUi.inl"
#include "TableRowUi.inl"
#include "HelpUi.inl"
#include "RecapUi.inl"
#include "PaceUi.inl"
#include "MusicUi.inl"
#include "AudioUi.inl"
    // Rediseño v1, etapa 4: las cartas jugables suben y brillan en latón; en defensa o respuesta las demás se apagan.
    bool CardPlayable(int32 Id) const
    {
        if(!bDuel||Deal.bDealing)return false;
        return HandChoosing()?FHookHandSelectionPolicy::Allowed(Duel,LocalPlayer,Id):IsLocalDecision()&&Duel.CardReason(LocalPlayer,Id).IsEmpty();
    }
    bool CardDimmed(int32 Id) const
    {
        if(!bDuel||HandChoosing()||!IsLocalDecision()||CardPlayable(Id))return false;
        switch(Duel.Phase){case EHookDuelPhase::Defense:case EHookDuelPhase::Response:case EHookDuelPhase::RevealResponse:case EHookDuelPhase::Retaliation:case EHookDuelPhase::GlobalResponse:return true;default:return false;}
    }
    float CardLift(int32 Id) const
    {
        if(Deal.bDealing||HandResting())return 0.f;
        const bool Focus=Id==Hovered||Id==State.SelectedCard;
        const bool Up=HandChoosing()?HandSelection.Contains(Id):CardPlayable(Id);
        const float Lift=(Up?FHookHandFanLayout::PlayableLift(LayoutCount()):0.f)+(Focus?40.f:0.f);
        // Rediseño v1 (verificación): ninguna carta levantada tapa los rótulos del tambor ni "Última"; mínimo 90.
        const int32 Index=State.Hand.IndexOfByKey(Id);
        if(Index==INDEX_NONE||Lift<=FHookHandFanLayout::MinPlayableLift)return Lift;
        return FMath::Min(Lift,FMath::Max(FHookHandFanLayout::MinPlayableLift,FHookHandFanLayout::SafeLift(Index,LayoutCount())));
    }
    bool HasCardPanel() const {return !TableAiming()&&!HandChoosing()&&!HasActionChoice()&&State.Hand.Contains(State.SelectedCard);}
    bool OverCardPanel(FVector2D P) const {return P.X>=BandLeft-20&&P.X<=BandRight+20&&P.Y>=RightBandTop()&&P.Y<=2010;}
    void PlaySelected()
    {
        if(bDuel)
        {
            const int32 Id=State.SelectedCard;
            if(!Busy()&&Duel.Play(LocalPlayer,Id))
            {
                // Outlawed con una sola carta que cancelar no tiene nada que elegir (antes de SyncDuel, que deja la mesa ocupada un momento).
                if(DuelPicking()&&Duel.ChoiceOptions.Num()==1)Duel.ChooseAction(LocalPlayer,Duel.ChoiceOptions[0]);
                SyncDuel();
            }
            return;
        }
        if(!Busy()&&State.Play())
        {Controller->PlayPhysicalCard(State.LastPlayed);DiscardRemaining=.6f;Deal.Discard.Add(State.LastPlayed);Hovered=INDEX_NONE;}
    }
    FString PlayLabel(int32 Id) const
    {
        if(!bDuel)return TEXT("Jugar carta");
        if(Duel.Phase==EHookDuelPhase::DiscardChoice)return TEXT("Descartar por Shocker!");
        switch(Id/4){case 14:return TEXT("Bloquear daño");case 1:return TEXT("Curar y quitar estados");case 12:return TEXT("Cambiar bala revelada");case 4:return TEXT("Elegir acción a cancelar");default:return TEXT("Jugar carta");}
    }
    void DrawCardPanel(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // Rediseño v1, etapa 4: detalle de la carta arriba y, si está seleccionada, el panel de acción para jugarla.
        const int32 CardId=PreviewCardId();if(CardId==INDEX_NONE)return;
        bool bHelpOk=false;FString Head;const FString Help=CardHelp(CardId,bHelpOk,Head);
        // Eligiendo descartes, la ficha termina encima de la instrucción.
        if(HandChoosing()){const FBox2D Band(FVector2D(BandLeft,RightBandTop()),FVector2D(BandRight,ChoiceBandBottom));DrawCardDetail(G,E,L,CardId,FString(),false,&Band);return;}
        if(!HasCardPanel()){DrawCardDetail(G,E,L,CardId,Help,bHelpOk,nullptr,Head);return;}
        const FString Reason=bDuel&&!HandChoosing()?(Busy()?FString(TEXT("Espera a que termine la animación.")):Duel.CardReason(LocalPlayer,CardId)):FString();
        const FString Status=bDuel?(Help.IsEmpty()?Reason:Help):(State.Target==INDEX_NONE?FString(TEXT("Selecciona un rival en la mesa.")):FString::Printf(TEXT("Objetivo: %s"),*Who(State.Target)));
        const bool Enabled=!Busy()&&(bDuel?Reason.IsEmpty():State.CanPlay());
        // Rediseño v1 (verificación): el detalle ocupa la franja derecha y lleva el estado al pie.
        DrawCardDetail(G,E,L,CardId,Status,bDuel?bHelpOk:Enabled,nullptr,Head);
        DrawActionPanel(G,E,L,FString(),FString(),PlayLabel(CardId),Enabled,TEXT("Cancelar"),true);
    }
    FSlateRoundedBoxBrush PanelBox{FLinearColor::White,22.f,FLinearColor(.26f,.19f,.075f,.7f),1.f};
    FSlateRoundedBoxBrush PanelFill{FLinearColor::White,16.f};
    TArray<FSlateBrush> OpponentBrushes, BotPortraitBrushes;
    FSlateRoundedBoxBrush OpponentName{FLinearColor::White,10.f};
    FSlateRoundedBoxBrush OpponentCircle{FLinearColor::White,50.f};
    FSlateRoundedBoxBrush TargetRing{FLinearColor::Transparent,180.f,FLinearColor(1,.74f,.18f,1),5.f};
    int32 SeatPositionIndex(int32 I) const {const int32 N=Duel.PlayerCount-1;return N==1?2:N==2?(I==0?1:3):N==3?I+1:N==4?(I<2?I:I+1):I;}
    static FVector2D OpponentPosition(int32 Index)
    {
        const FVector2D Positions[]={FVector2D(453,340),FVector2D(1090,254),FVector2D(1727,174),FVector2D(2364,254),FVector2D(3001,340)};
        return Positions[FMath::Clamp(Index,0,4)];
    }
    int32 OpponentAt(FVector2D P) const
    {
        return RivalAt(P); // rediseño v1: figura y placa de cada rival (RivalsUi.inl)
    }
    // Retratos previos al rediseño v1; ya no se dibujan (ver DrawRivals). Se conservan como respaldo.
    void DrawOpponents(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(OpponentBrushes.Num()!=3)return;
        FSlateFontInfo NameFont=FCoreStyle::GetDefaultFontStyle("Regular",32);
        FSlateFontInfo CountFont=FCoreStyle::GetDefaultFontStyle("Regular",34);
        for(int32 I=0;I<5;++I)
        {
            if(I>=Duel.PlayerCount-1)continue;
            const FVector2D P=OpponentPosition(SeatPositionIndex(I));
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(372,372),FSlateLayoutTransform(P+FVector2D(-11,-7))),BotPortraitBrushes.IsValidIndex(I)&&BotPortraitBrushes[I].GetResourceObject()?&BotPortraitBrushes[I]:&OpponentBrushes[0],ESlateDrawEffect::NoGamma,TableAiming()&&!AimAllowed(I+1)?FLinearColor(.35f,.35f,.35f,1):FLinearColor::White);
            if(!bDuel&&State.Target==I+1)FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(360,360),FSlateLayoutTransform(P-FVector2D(5,5))),&TargetRing,ESlateDrawEffect::None,FLinearColor::Transparent);
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(122,165),FSlateLayoutTransform(P+FVector2D(239,150))),&OpponentBrushes[1],ESlateDrawEffect::NoGamma,FLinearColor::White);
            FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(FVector2D(153,184),FSlateLayoutTransform(P+FVector2D(243,142))),&OpponentBrushes[2],ESlateDrawEffect::NoGamma,FLinearColor::White);
            const FVector2D NamePos=P+FVector2D(23,-45),NameSize(306,90);
            FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(NameSize,FSlateLayoutTransform(NamePos+FVector2D(0,4))),&OpponentName,ESlateDrawEffect::None,FLinearColor(0,0,0,.25));
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(NameSize,FSlateLayoutTransform(NamePos)),&OpponentName,ESlateDrawEffect::None,FLinearColor(.035f,.035f,.04f,.92f));
            const int32 Other=I+1;
            const FString Name=FString::Printf(TEXT("Bot %d"),Other);
            const FVector2D TextSize=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Name,NameFont);
            FSlateDrawElement::MakeText(E,L+5,G.ToPaintGeometry(TextSize,FSlateLayoutTransform(NamePos+(NameSize-TextSize)*.5)),Name,NameFont,ESlateDrawEffect::None,FLinearColor(.95f,.88f,.71f,1));
            DrawSeatSignals(G,E,L+6,P+FVector2D(175,175),Other);
            const FVector2D BadgePos=P+FVector2D(250,250),BadgeSize(100,100);
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(BadgeSize,FSlateLayoutTransform(BadgePos)),&OpponentCircle,ESlateDrawEffect::None,FLinearColor(.016f,.025f,.04f,1));
            const FString Count=bDuel?FString::FromInt(PlayerView.CardCounts.IsValidIndex(Other)?PlayerView.CardCounts[Other]:0):FString(TEXT("5"));
            const FVector2D NumberSize=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Count,CountFont);
            FSlateDrawElement::MakeText(E,L+5,G.ToPaintGeometry(NumberSize,FSlateLayoutTransform(BadgePos+(BadgeSize-NumberSize)*.5)),Count,CountFont,ESlateDrawEffect::None,FLinearColor(.84f,.88f,.95f,1));
        }
    }
    void DrawCountBadge(const FGeometry& G,FSlateWindowElementList& Elements,int32 Layer,FVector2D P,int32 Count) const
    {
        const FVector2D CircleSize(72,72.321);
        FSlateDrawElement::MakeBox(Elements,Layer,G.ToPaintGeometry(CircleSize,FSlateLayoutTransform(P)),&Badge,ESlateDrawEffect::None,FLinearColor(.012f,.021f,.032f,1));
        const FString Number=FString::FromInt(Count);
        FSlateFontInfo Font=FCoreStyle::GetDefaultFontStyle("Regular",Count<100?31:25);
        const FVector2D TextSize=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Number,Font);
        FSlateDrawElement::MakeText(Elements,Layer+1,G.ToPaintGeometry(TextSize,FSlateLayoutTransform(P+(CircleSize-TextSize)*.5f)),Number,Font,ESlateDrawEffect::None,Count?FLinearColor(.84f,.88f,.95f,1):FLinearColor(.45f,.5f,.56f,1));
    }
    int32 InspectCardAt(FVector2D P) const
    {
        for(int32 Cell=0;Cell<8;++Cell)
        {
            const int32 Index=InspectIndex*4+Cell;
            if(!InspectCards.IsValidIndex(Index))break;
            const FVector2D Q=P-FVector2D(640+(Cell%4)*390,510+(Cell/4)*570);
            if(Q.X>=0&&Q.X<=360&&Q.Y>=0&&Q.Y<=535)return Index;
        }
        return INDEX_NONE;
    }
    void DrawDiscardDetails(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const FBox2D R(FVector2D(2330,510),FVector2D(3200,1880));
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&MenuSecondaryBrush,ESlateDrawEffect::None,Fill(MenuSecondaryBrush));
        TextCentered(G,E,L+1,TEXT("INFORMACIÓN DE LA CARTA"),SpacedBarlow(28,700),FVector2D(2765,570),UiGold());
        if(!InspectCards.IsValidIndex(InspectSelected))
        {
            TextCentered(G,E,L+1,InspectCards.IsEmpty()?TEXT("No hay cartas en esta pila"):TEXT("Selecciona una carta del listado"),Barlow(38,500),FVector2D(2765,1150),UiMuted());
            return;
        }
        const int32 Id=InspectCards[InspectSelected];
        const bool Bullet=InspectSlot==0;
        const int32 Type=Bullet?FHookBulletDeckState::TypeOf(Id):FMath::Clamp(Id/4,0,16);
        DrawCardArt(G,E,L+1,Bullet,Type,FVector2D(2620,630),FVector2D(290,399));
        const FString Name=Bullet?FHookBulletCardInfo::ForType(Type).Name:FHookActionCardInfo::ForId(Id).Name;
        const FString Kind=Bullet?FHookBulletCardInfo::ForType(Type).Type:FHookActionCardInfo::ForId(Id).Timing;
        const FString Effect=Bullet?FHookBulletCardInfo::ForType(Type).Effect:FHookActionCardInfo::ForId(Id).Effect;
        float Y=TextWrapped(G,E,L+2,Name,Pirata(66),FVector2D(2410,1080),710,72,UiCream());
        Y=TextWrapped(G,E,L+2,UpperEs(Kind),SpacedBarlow(28,700),FVector2D(2410,Y+8),710,40,UiGold());
        TextWrapped(G,E,L+2,Effect,Barlow(36,500),FVector2D(2410,Y+18),710,48,UiBody());
        TextCentered(G,E,L+2,FString::Printf(TEXT("Carta %d de %d en el descarte"),InspectSelected+1,InspectCards.Num()),Barlow(30,500),FVector2D(2765,1830),UiMuted());
    }
    int32 InspectSlot=INDEX_NONE,InspectIndex=0,InspectSelected=INDEX_NONE;
    TArray<int32> InspectCards;
    TArray<FSlateBrush> ActionInspectBrushes,BulletInspectBrushes;
    FSlateRoundedBoxBrush GridTile{FLinearColor::White,16.f};
    int32 MaxInspectRow() const {return FMath::Max(0,FMath::DivideAndRoundUp(InspectCards.Num(),4)-2);}
    void InspectStep(int32 Direction){InspectIndex=FMath::Clamp(InspectIndex+Direction,0,MaxInspectRow());}
    static int32 DiscardSlotAt(FVector2D P){if(FHookTableLayout::Inside(FHookTableLayout::BulletDiscardCenter(),FHookTableLayout::BulletDiscardSize(),P))return 0;if(FHookTableLayout::Inside(FHookTableLayout::ActionDiscardCenter(),FHookTableLayout::ActionDiscardSize(),P))return 1;return INDEX_NONE;}
    static void DrawCentered(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& Text,const FSlateFontInfo& Font,FVector2D Center)
    {
        const FVector2D Size=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font);
        FSlateDrawElement::MakeText(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(Center-Size*.5)),Text,Font,ESlateDrawEffect::None,FLinearColor(1,.74f,.18f,1));
    }
    static void DrawDiscardAnchor(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D P,FVector2D Size)
    {
        // Permanent corner marks sit OUTSIDE the card, never behind its transparent art.
        for(int32 I=0;I<4;++I)
        {
            const bool Right=I%2!=0,Bottom=I>=2;
            const FVector2D C=P+FVector2D(Right?Size.X+12:-12,Bottom?Size.Y+12:-12);
            TArray<FVector2D> Points{C+FVector2D(Right?-34:34,0),C,C+FVector2D(0,Bottom?-34:34)};
            FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,FLinearColor(.3f,.33f,.38f,.22f),true,2.f);
        }
    }
    static void DrawDiscardGuide(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D P,FVector2D Size)
    {
        for(int32 Side=0;Side<4;++Side)
        {
            const bool Horizontal=Side<2;const float Length=Horizontal?Size.X:Size.Y;
            for(float D=20;D<Length-20;D+=40)
            {
                const FVector2D A=Horizontal?P+FVector2D(D,Side==0?0:Size.Y):P+FVector2D(Side==2?0:Size.X,D);
                const FVector2D B=A+(Horizontal?FVector2D(FMath::Min(20.f,Length-20-D),0):FVector2D(0,FMath::Min(20.f,Length-20-D)));
                TArray<FVector2D> Line{A,B};FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),Line,ESlateDrawEffect::None,FLinearColor(.4f,.45f,.52f,.09f),true,1);
            }
        }
    }
    TWeakObjectPtr<AHookTableController> Controller;
    FHookInteractionState State;
    FHookInitialDealState Deal;
    FSlateRoundedBoxBrush ModalBorder{FLinearColor(.025f,.022f,.015f,1),14.f,FLinearColor(.65f,.44f,.14f,1),2.f};
    void FocusNext(int32 Direction)
    {
        if(Busy()||State.Hand.IsEmpty())return;
        int32 I=State.Hand.IndexOfByKey(Hovered);
        if(I==INDEX_NONE)I=State.Hand.IndexOfByKey(State.SelectedCard);
        I=I==INDEX_NONE?(Direction>0?0:State.Hand.Num()-1):(I+Direction+State.Hand.Num())%State.Hand.Num();
        Hovered=State.Hand[I];State.SelectedCard=Hovered;State.Target=INDEX_NONE;
    }
    static bool OverActions(FVector2D P){return FHookTableLayout::Inside(FHookTableLayout::ActionDeckCenter(),FHookTableLayout::ActionDeckSize(),P);}
    bool bDieHovered=false,bBulletHovered=false;
    bool OverBullet(FVector2D P) const
    {
        return OverDrum(P); // revelar y recargar: clic en el tambor
    }
    static bool OverDie(FVector2D P){return FHookTableLayout::Inside(FHookTableLayout::DieCenter(),FVector2D(FHookTableLayout::DieWidth,FHookTableLayout::DieWidth),P);}
    int32 Hovered=INDEX_NONE;
    float Offset=0,DiscardRemaining=0,RestockElapsed=0,RewindEnd=0;
    bool bActionShuffling=false;
    bool Busy() const {return Deal.bDealing||Deal.bRestocking||DiscardRemaining>0||DuelBusy();}
    double AnimationTime=0;
    FSlateRoundedBoxBrush ReloadCircle{FLinearColor(.025f,.022f,.015f,1),90.f,FLinearColor::FromSRGBColor(FColor(255,188,45)),3.f};
    FSlateRoundedBoxBrush Badge{FLinearColor::Transparent,36.f};
    FSlateRoundedBoxBrush LandingOutline{FLinearColor::Transparent,24.f,FLinearColor::FromSRGBColor(FColor(255,188,45)),3.f};
    FSlateFontInfo CounterFont;
};

