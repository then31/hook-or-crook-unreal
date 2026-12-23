    // Rediseño v1, etapa 5: momentos de cámara. 22/12/2026: tu mano y el panel del duelo son los mismos mires o te defiendas.
    // Solo presentación: lee el estado del duelo y llama a las mismas acciones de siempre.
    TArray<TStrongObjectPtr<UTexture2D>> MomentTextures;
    TArray<FSlateBrush> BulletFaceBrushes,HandDimBrushes,HandPlayBrushes,FigureBrushes,FigureGlowBrushes;
    FSlateBrush DefenseBgBrush,ImpactArtBrush,BulletBackBrush;
    float DefenseAlpha=0;
    void LoadMomentAssets()
    {
        auto Brush=[&](const FString& Path,FSlateBrush& Out)
        {
            UTexture2D* T=LoadObject<UTexture2D>(nullptr,*Path);
            if(T)MomentTextures.Emplace(T);
            Out=FSlateBrush();Out.SetResourceObject(T);Out.DrawAs=ESlateBrushDrawType::Image;
            if(T)Out.ImageSize=FVector2D(T->GetSizeX(),T->GetSizeY());
        };
        const FString M=TEXT("/Game/HookOrCrook/Textures/Redesign/Moments/");
        BulletFaceBrushes.SetNum(10);HandDimBrushes.SetNum(17);HandPlayBrushes.SetNum(17);
        for(int32 I=0;I<17;++I)Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Hand/T_Hand_%02d_Play.T_Hand_%02d_Play"),I,I),HandPlayBrushes[I]);
        FigureBrushes.SetNum(5);FigureGlowBrushes.SetNum(5);
        for(int32 I=0;I<10;++I)Brush(M+FString::Printf(TEXT("T_BulletFace_%02d.T_BulletFace_%02d"),I,I),BulletFaceBrushes[I]);
        for(int32 I=0;I<17;++I)Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Hand/T_Hand_%02d_Dim.T_Hand_%02d_Dim"),I,I),HandDimBrushes[I]);
        for(int32 C=0;C<5;++C)
        {
            const FString Key=CastInfo(C).Key;
            Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Rivals/T_Rival_%s.T_Rival_%s"),*Key,*Key),FigureBrushes[C]);
            Brush(M+FString::Printf(TEXT("T_FigureGlow_%s.T_FigureGlow_%s"),*Key,*Key),FigureGlowBrushes[C]);
        }
        Brush(M+TEXT("T_Defense_Bg.T_Defense_Bg"),DefenseBgBrush);
        Brush(M+TEXT("T_Impact_Art.T_Impact_Art"),ImpactArtBrush);
        Brush(TEXT("/Game/HookOrCrook/Textures/Cards/T_BulletBack.T_BulletBack"),BulletBackBrush);
    }

    // --- Estado ---
    // Descartes que pide una carta jugada en pleno disparo (Guns Down, Second Wind): se eligen aquí mismo, sin volver a la mesa.
    bool DuelHandChoosing() const
    {return HandChoosing()&&Duel.Phase==EHookDuelPhase::ActionChoice&&InDefenseFlow()&&(Duel.Target==LocalPlayer||DuelCamera!=1);}
    bool DefenseMomentWanted() const
    {
        // 22/12/2026: sigue abierta mientras los demás responden y hasta que la bala termina contigo, no solo al elegir.
        return bDuel&&MenuScreen==0&&InDefenseFlow()&&Duel.Target==LocalPlayer&&!FHookUiAdvancePolicy::PendingMiss(Duel)
            &&!TableAiming()&&(DuelHandChoosing()||(!HandChoosing()&&!HasActionChoice()))&&InspectSlot==INDEX_NONE&&Controller.IsValid()&&!Controller->IsBulletRevealing()&&!RevealCovering();
    }
    bool DefenseMomentShown() const {return DefenseAlpha>.5f&&DefenseMomentWanted();}
    void TickMoments(float Delta)
    {
        TickReveal(Delta);
        const float Step=Delta/.3f;
        DefenseAlpha=FMath::Clamp(DefenseAlpha+(DefenseMomentWanted()?Step:-Step),0.f,1.f);
        RefreshHandSoon();TickHandCopy(Delta);
    }

    // --- Tu mano, siempre a la vista (pedido del usuario, 22/12/2026) ---
    // Tres niveles: la que puedes jugar ahora mismo (sube y brilla), la que podrás jugar cuando te toque en este disparo
    // (a todo color) y la que no sirve contra esta bala (apagada). El segundo nivel se pregunta al motor sobre una copia.
    TSet<int32> HandSoon;uint32 HandSoonKey=0;
    void RefreshHandSoon()
    {
        if(!bDuel)return;
        const bool Flying=bRevealActive&&Duel.Phase==EHookDuelPhase::Revealing;
        uint32 Key=GetTypeHash(Duel.EventSerial);
        for(int32 V:{int32(Duel.Phase),Duel.Target,Duel.EffectSerial,Duel.BulletType,Duel.Turn,State.Hand.Num(),int32(Flying),int32(Duel.bBulletResolved)})Key=HashCombine(Key,GetTypeHash(V));
        if(Key==HandSoonKey)return;
        HandSoonKey=Key;HandSoon.Reset();if(!Duel.Alive(LocalPlayer))return;
        FHookLocalDuel Soon=Duel;Soon.Stack.Reset();
        const bool Start=Flying||RevealFlow();
        if(Flying)Soon.BulletType=FMath::Clamp(RevealType,0,9);
        if(Start){Soon.Sender=INDEX_NONE;Soon.bSecondary=Soon.bSnakeDamage=Soon.bPrevented=Soon.bBulletResolved=false;Soon.bBlocked=Soon.Shield[LocalPlayer];}
        const bool Mine=(Start||InDefenseFlow())&&Duel.Target==LocalPlayer&&Soon.BulletType!=2&&Soon.BulletType!=7;
        if(Mine)Soon.Phase=Duel.Phase==EHookDuelPhase::Retaliation?EHookDuelPhase::Retaliation:EHookDuelPhase::Defense;
        else {Soon.Phase=EHookDuelPhase::RevealResponse;Soon.Primary=LocalPlayer;Soon.RevealIndex=0;}
        for(int32 Id:State.Hand)
        {
            // Outlawed sirve en cuanto alguien juegue una carta.
            if(Id/4==4){HandSoon.Add(Id);continue;}
            if(Id/4==12&&Soon.bBulletResolved)continue;
            if(Soon.CardReason(LocalPlayer,Id).IsEmpty())HandSoon.Add(Id);
        }
    }
    // Dónde se ve tu mano (pedido del usuario, 23/12/2026): encima de toda pantalla en la que juegas o decides (mesa, duelo,
    // descartes, elegir carta). La cubren la bala que se revela y lo que ya no es jugar: pausa, ayuda, victoria y menús.
    // La mano 3D queda debajo de lo que dibuja la interfaz, así que en cuanto algo la cubre se pinta esta copia al final.
    float HandTop=0;
    bool ChoiceWindowShown() const {return HasActionChoice()&&!ChoiceIsPlayer()&&!HandChoosing();}
    // Con una ventana abierta no se juega nada: la mano baja a su sitio de reposo y la ventana termina encima de ella.
    bool HandResting() const {return InspectSlot!=INDEX_NONE||ChoiceWindowShown();}
    bool HandCovered() const {return MenuScreen==0&&!VictoryShown()&&(DuelZoom>0||DefenseAlpha>0||SpectatorAlpha>0||bRevealActive||HandResting());}
    bool HandInDuel() const {return DuelZoom>0||bRevealActive;}
    // La mano del duelo está puesta y acepta clics.
    bool DuelHandShown() const {return DefenseMomentShown()||SpectatorShown();}

    // --- Ventana de defensa: geometría ---
    // La mano es la misma de la mesa (23/12/2026): mismo abanico, mismo sitio y mismas caras. Aquí solo se vuelve a pintar
    // encima, porque el velo del duelo y la escena de la bala tapan las cartas 3D.
    TMap<int32,FHookHandFanPose> HandCopy;
    FHookHandFanPose HandPose(int32 I) const {return FHookHandFanLayout::Get(I,LayoutCount(),CardLift(State.Hand[I]));}
    void TickHandCopy(float Delta)
    {
        const bool Snap=HandTop<=0||Delta<=0;
        HandTop=FMath::Clamp(HandTop+(HandCovered()?1.f:-1.f)*Delta/.12f,0.f,1.f);
        for(auto It=HandCopy.CreateIterator();It;++It)if(!State.Hand.Contains(It.Key()))It.RemoveCurrent();
        for(int32 I=0;I<State.Hand.Num();++I)
        {
            const auto To=HandPose(I);FHookHandFanPose* P=HandCopy.Find(State.Hand[I]);
            if(!P||Snap){HandCopy.Add(State.Hand[I],To);continue;}
            const float K=1.f-FMath::Exp(-13.f*Delta);P->Center=FMath::Lerp(P->Center,To.Center,K);P->Angle=FMath::Lerp(P->Angle,To.Angle,K);P->Size=To.Size;
        }
    }
    static FVector2D PoseLocal(const FHookHandFanPose& P,FVector2D V){const float C=FMath::Cos(P.Angle),S=FMath::Sin(P.Angle);return FVector2D(V.X*C-V.Y*S,V.X*S+V.Y*C);}
    // Un punto de la carta que no tapa la siguiente (esquina de arriba a la izquierda).
    FVector2D MomentCardPoint(int32 I) const {const auto P=HandPose(I);return P.Center+PoseLocal(P,FVector2D(-P.Size.X*.36f,-P.Size.Y*.36f));}
    int32 MomentCardAt(FVector2D P) const
    {
        auto Hit=[&](int32 I)
        {
            auto Pose=HandPose(I);const FVector2D D=P-Pose.Center;Pose.Angle=-Pose.Angle;const FVector2D V=PoseLocal(Pose,D);
            return FMath::Abs(V.X)<=Pose.Size.X*.5f&&FMath::Abs(V.Y)<=Pose.Size.Y*.5f;
        };
        // La que está levantada va por encima de las demás.
        for(int32 Id:{Hovered,State.SelectedCard}){const int32 I=State.Hand.IndexOfByKey(Id);if(I!=INDEX_NONE&&Hit(I))return Id;}
        for(int32 I=State.Hand.Num()-1;I>=0;--I)if(Hit(I))return State.Hand[I];
        return INDEX_NONE;
    }
    // La ficha y los botones, también los de la mesa. La ficha empieza bajo la placa del que se defiende.
    static FBox2D MomentBandRect(){return FBox2D(FVector2D(BandLeft,1282),FVector2D(BandRight,BandBottom));}
    static FBox2D MomentMainRect(){return PrimaryRect();}
    static FBox2D MomentTakeRect(){return SecondaryRect();}
    bool MomentHasSelection() const {return State.Hand.Contains(State.SelectedCard);}
    bool MomentClickable(FVector2D P) const
    {
        if(!IsLocalDecision()||DuelPicking())return MomentTakeRect().IsInside(P);
        return MomentCardAt(P)!=INDEX_NONE||MomentMainRect().IsInside(P)||((HandChoosing()?!HandSelection.IsEmpty():MomentHasSelection())&&MomentTakeRect().IsInside(P));
    }
    void DefenseMomentClick(FVector2D P,const FKey& Button)
    {
        if(HandChoosing()){HandChoiceClick(P,FVector2D::ZeroVector,Button);return;}
        if(Button==EKeys::RightMouseButton){State.Cancel();return;}
        if(Button!=EKeys::LeftMouseButton)return;
        // Mientras deciden los demás, "Saltar" adelanta su espera.
        if(!IsLocalDecision()){if(MomentTakeRect().IsInside(P))SpectatorSkip();return;}
        const bool Selected=MomentHasSelection();
        if(Selected&&MomentMainRect().IsInside(P)){if(CardPlayable(State.SelectedCard))PlaySelected();return;}
        if(Selected&&MomentTakeRect().IsInside(P)){State.Cancel();return;} // "Cancelar", como en la mesa
        if(!Selected&&MomentMainRect().IsInside(P)){DuelPrimary();return;}
        if(Busy())return;
        const int32 Id=MomentCardAt(P);
        if(Id!=INDEX_NONE){if(Id==State.SelectedCard)State.Cancel();else State.SelectCard(Id);}
        else if(PreviewCardId()==INDEX_NONE||!MomentBandRect().IsInside(P))State.Cancel();
    }

    // --- Textos de la defensa ---
    bool DefensePendingDamage() const
    {
        if(Duel.bPrevented)return false;
        if(Duel.NormalDamage())return !Duel.bBlocked&&!Duel.Shield[LocalPlayer];
        return Duel.bSecondary||Duel.bSnakeDamage||Duel.BulletType==1;
    }
    void DefenseChips(FString& Damage,FString& Stops) const
    {
        if(Duel.bSecondary){Damage=TEXT("DAÑO DIRIGIDO");Stops=TEXT("SE EVITA: REDIRIGIR");return;}
        if(Duel.bSnakeDamage){Damage=TEXT("DAÑO DE VENENO");Stops=TEXT("SE EVITA: ESQUIVAR");return;}
        switch(Duel.BulletType)
        {
        case 0:case 3:case 4:Damage=TEXT("DAÑO NORMAL");Stops=TEXT("SE EVITA: BLOQUEAR · ESQUIVAR · REDIRIGIR");return;
        case 1:Damage=TEXT("DAÑO PERFORANTE");Stops=TEXT("SE EVITA: ESQUIVAR · REDIRIGIR");return;
        case 5:Damage=TEXT("ESTADO");break;
        case 6:Damage=TEXT("CURACIÓN");break;
        case 8:Damage=TEXT("ROBAR CARTA");break;
        case 9:Damage=TEXT("DESCARTAR CARTA");break;
        default:Damage=TEXT("SIN EFECTO");break;
        }
        Stops=TEXT("SE PUEDE REDIRIGIR");
    }

    // --- Dibujo común ---
    void DrawFigure(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 Cast,float Left,float Top,float FigureH,bool bMirror,FLinearColor Glow,float Alpha,float Bright=.95f) const
    {
        if(!FigureBrushes.IsValidIndex(Cast)||!FigureBrushes[Cast].GetResourceObject())return;
        const FHocCast& C=CastInfo(Cast);
        const float CanvasH=FigureH/C.FigureFraction,CanvasW=CanvasH*C.CanvasAspect,Pad=CanvasH*(1-C.FigureFraction)*.5f;
        const FVector2D Size(CanvasW,CanvasH),Pos(Left-Pad,Top-Pad);
        const FSlateRenderTransform Flip(TScale2<float>(bMirror?-1.f:1.f,1.f));
        if(Glow.A>0&&FigureGlowBrushes.IsValidIndex(Cast)&&FigureGlowBrushes[Cast].GetResourceObject())
            for(int32 K=0;K<2;++K)
            {
                const FVector2D Grow=Size*(.012f+K*.018f);FLinearColor T=Glow;T.A*=Alpha*(K?.55f:.8f);
                FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size+Grow*2,FSlateLayoutTransform(Pos-Grow),Flip,FVector2f(.5f,.5f)),&FigureGlowBrushes[Cast],ESlateDrawEffect::None,T);
            }
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(Size,FSlateLayoutTransform(Pos),Flip,FVector2f(.5f,.5f)),&FigureBrushes[Cast],ESlateDrawEffect::None,FLinearColor(Bright,Bright,Bright,Alpha));
    }
    // Texto centrado con sombra dura y halo de color (copias desplazadas con poca opacidad).
    void GlowText(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& T,const FSlateFontInfo& F,float CenterX,float Top,FLinearColor Color,FLinearColor Shadow,float ShadowY,FLinearColor Halo,float HaloR,float Alpha) const
    {
        const FVector2D S=Measure(T,F);const FVector2D P(CenterX-S.X*.5f,Top);
        for(int32 K=0;K<12;++K)
        {
            const float A=K*2*PI/12;FLinearColor H=Halo;H.A*=Alpha*.16f;
            TextAt(G,E,L,T,F,P+FVector2D(FMath::Cos(A),FMath::Sin(A))*HaloR,H);
        }
        Shadow.A*=Alpha;TextAt(G,E,L+1,T,F,P+FVector2D(0,ShadowY),Shadow);
        Color.A*=Alpha;TextAt(G,E,L+2,T,F,P,Color);
    }
    void MomentBox(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FBox2D& R,const FSlateBrush& B,float Alpha) const
    {FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B,Alpha));}

    FSlateRoundedBoxBrush ChipDamageBrush{Hex(TEXT("1B0D09")),10.f,Hex(TEXT("8A6A3E")),2.5f};
    FSlateRoundedBoxBrush ChipStopBrush{Hex(TEXT("0F262A")),10.f,Hex(TEXT("4FB8C9")),2.5f};
    FSlateRoundedBoxBrush MomentPanelBrush{Hex(TEXT("1B0D09"),.93f),19.f,Hex(TEXT("7A5A2E")),2.5f};
    FSlateRoundedBoxBrush TakeBrush{Hex(TEXT("2A130C")),19.f,Hex(TEXT("C9973A")),2.5f};
    FSlateRoundedBoxBrush TakeHoverBrush{Hex(TEXT("3A1C10")),19.f,Hex(TEXT("FFCF6A")),3.5f};
    FSlateRoundedBoxBrush PlayTealBrush{Hex(TEXT("0F262A")),19.f,Hex(TEXT("4FB8C9")),3.5f};
    FSlateRoundedBoxBrush PlayTealHoverBrush{Hex(TEXT("163A40")),19.f,Hex(TEXT("A6E4EE")),4.f};
    FSlateRoundedBoxBrush PlayOffBrush{Hex(TEXT("1B1410")),19.f,Hex(TEXT("4A3A2A")),2.5f};
    FSlateRoundedBoxBrush CardFrameBrush{FLinearColor::White,24.f};
    FSlateRoundedBoxBrush NoteBrush{Hex(TEXT("0D0604"),.8f),14.f,Hex(TEXT("C9973A")),2.5f};
    FSlateRoundedBoxBrush TagBrush{FLinearColor::White,14.f};

    void DrawMoments(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // La escena del duelo (DuelViewUi.inl) es la misma mires o te defiendas, y la de la bala desemboca en ella.
        if(DuelZoom>0)DrawDuelScene(G,E,L);
        if(SpectatorAlpha>0)DrawSpectatorTargets(G,E,L+5,SpectatorAlpha);
        const float Panel=FMath::Max(DefenseAlpha,SpectatorAlpha);
        if(Panel>0)DrawDuelPanel(G,E,L+8);
        DrawChainFlights(G,E,L+14);
        if(RevealAlpha>0)DrawRevealMoment(G,E,L+80,RevealAlpha);
        if(OutShown())DrawOutPanel(G,E,L+8);
    }

    void DrawHandRow(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        // Cada carta en su capa: en una misma capa Slate junta las sombras y las pinta encima de las cartas vecinas.
        int32 Z=L;
        for(int32 Pass=0;Pass<2;++Pass)for(int32 I=0;I<State.Hand.Num();++I)
        {
            const int32 Id=State.Hand[I],Type=FMath::Clamp(Id/4,0,16);const bool Raised=Id==Hovered||Id==State.SelectedCard;if(Raised!=(Pass==1))continue;
            const FHookHandFanPose* Eased=HandCopy.Find(Id);const FHookHandFanPose P=Eased?*Eased:HandPose(I);
            // Dorada: la puedes jugar ya. A todo color: servirá en este disparo. Apagada: no sirve contra esta bala.
            const bool Bright=HandInDuel()?HandSoon.Contains(Id):!CardDimmed(Id);
            const TArray<FSlateBrush>& Faces=Id==State.SelectedCard||CardPlayable(Id)?HandPlayBrushes:Bright?HandBrushes:HandDimBrushes;
            const FSlateRenderTransform Turn(TQuat2<float>(P.Angle));const FVector2D Shade=P.Size+FVector2D(26,26);
            FSlateDrawElement::MakeBox(E,Z++,G.ToPaintGeometry(Shade,FSlateLayoutTransform(P.Center-Shade*.5f+FVector2D(0,8)),Turn,FVector2f(.5f,.5f)),&CardFrameBrush,ESlateDrawEffect::None,FLinearColor(0,0,0,.4f*Alpha));
            if(Faces.IsValidIndex(Type)&&Faces[Type].GetResourceObject())
                FSlateDrawElement::MakeBox(E,Z++,G.ToPaintGeometry(P.Size,FSlateLayoutTransform(P.Center-P.Size*.5f),Turn,FVector2f(.5f,.5f)),&Faces[Type],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        }
        if(HandChoosing())DrawHandBadges(G,E,Z);
    }
    FString DuelHint(bool bMine,bool bHurts) const
    {
        if(DuelPicking())return TEXT("Toca la carta que quieres cancelar.");
        if(!Duel.Alive(LocalPlayer)||!bMine)return FString(); // el botón ya dice a quién se espera
        const bool CanPlay=State.Hand.ContainsByPredicate([&](int32 Id){return CardPlayable(Id);});
        switch(Duel.Phase)
        {
        case EHookDuelPhase::Response:return CanPlay?TEXT("Cancela la última carta con Outlawed o deja que siga."):TEXT("No puedes responder: la carta se resuelve sola.");
        case EHookDuelPhase::RevealResponse:return CanPlay?TEXT("Puedes jugar una carta rápida antes de la bala."):TEXT("No tienes cartas rápidas: la bala sigue su curso.");
        case EHookDuelPhase::Retaliation:return CanPlay?TEXT("Recibiste el daño. Puedes jugar una carta o seguir."):TEXT("Recibiste el daño.");
        default:return bHurts?TEXT("Elige una defensa o recibe el daño."):TEXT("Juega una carta o deja que la bala siga su curso.");
        }
    }
    // Lado derecho del duelo: la misma ficha y los mismos botones de la mesa, en el mismo sitio.
    void DrawDuelPanel(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(HandChoosing())
        {
            const FBox2D Band(MomentBandRect().Min,FVector2D(BandRight,ChoiceBandBottom));
            if(PreviewCardId()!=INDEX_NONE)DrawCardDetail(G,E,L,PreviewCardId(),FString(),false,&Band);
            DrawInlineHandChoice(G,E,L);return;
        }
        // Sin daño pendiente (Reload!, Shocker!… o el daño ya evitado) no se habla de "recibir el daño".
        const bool Mine=IsLocalDecision(),ToMe=Duel.Target==LocalPlayer&&InDefenseFlow(),Hurts=ToMe&&Duel.Phase==EHookDuelPhase::Defense&&DefensePendingDamage();
        const bool Selected=Mine&&!DuelPicking()&&MomentHasSelection();const int32 Look=PreviewCardId();
        if(Look!=INDEX_NONE)
        {
            const FBox2D Band=MomentBandRect();bool bOk=false;FString Head;const FString Help=CardHelp(Look,bOk,Head);
            DrawCardDetail(G,E,L,Look,Help,bOk,&Band,Head);
        }
        const FString Hint=Look==INDEX_NONE?DuelHint(Mine,Hurts):FString();
        if(DuelPicking())DrawActionPanel(G,E,L,FString(),Hint,TEXT("Elige una carta"),false,TEXT("Volver"),true);
        else if(!Mine)DrawActionPanel(G,E,L,FString(),Hint,PrimaryLabel(),false,TEXT("Saltar"),true);
        else if(Selected)DrawActionPanel(G,E,L,FString(),Hint,PlayLabel(State.SelectedCard),CardPlayable(State.SelectedCard),TEXT("Cancelar"),true);
        else DrawActionPanel(G,E,L,FString(),Hint,Hurts?FString(TEXT("Recibir 1 herida")):PrimaryLabel(),true,FString(),false);
        // Lo que falta para que siga solo: el bot que decide o el avance asistido.
        float Remaining=0,Total=1;
        if(SpectatorCountdown(Remaining,Total))
        {
            const float X0=MomentMainRect().Min.X,X1=MomentMainRect().Max.X,Y=1896,Done=FMath::Clamp(1.f-Remaining/FMath::Max(.01f,Total),0.f,1.f);
            SignalLines(G,E,L+1,{FVector2D(X0,Y),FVector2D(X1,Y)},Hex(TEXT("5A4126")),4.f);
            SignalLines(G,E,L+2,{FVector2D(X0,Y),FVector2D(FMath::Lerp(X0,X1,Done),Y)},Hex(TEXT("E8B84A")),5.f);
        }
    }
