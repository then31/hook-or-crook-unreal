    // Rediseño v1, etapa 5: momentos de cámara. 22/12/2026: tu mano y el panel del duelo son los mismos mires o te defiendas.
    // Solo presentación: lee el estado del duelo y llama a las mismas acciones de siempre.
    TArray<TStrongObjectPtr<UTexture2D>> MomentTextures;
    TArray<FSlateBrush> BulletFaceBrushes,HandDimBrushes,FigureBrushes,FigureGlowBrushes;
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
        BulletFaceBrushes.SetNum(10);HandDimBrushes.SetNum(17);FigureBrushes.SetNum(5);FigureGlowBrushes.SetNum(5);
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
    bool DefenseMomentWanted() const
    {
        // 22/12/2026: sigue abierta mientras los demás responden y hasta que la bala termina contigo, no solo al elegir.
        return bDuel&&MenuScreen==0&&InDefenseFlow()&&Duel.Target==LocalPlayer&&!FHookUiAdvancePolicy::PendingMiss(Duel)
            &&!TableAiming()&&!HandChoosing()&&!HasActionChoice()&&InspectSlot==INDEX_NONE&&Controller.IsValid()&&!Controller->IsBulletRevealing()&&!RevealCovering();
    }
    bool DefenseMomentShown() const {return DefenseAlpha>.5f&&DefenseMomentWanted();}
    void TickMoments(float Delta)
    {
        TickReveal(Delta);
        const float Step=Delta/.3f;
        DefenseAlpha=FMath::Clamp(DefenseAlpha+(DefenseMomentWanted()?Step:-Step),0.f,1.f);
        RefreshHandSoon();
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
    float HandRowAlpha() const
    {
        const float Zoom=DuelEase();if(!bRevealActive)return Zoom;
        return FMath::Max(Zoom,RevealAlpha*(bRevealExit&&bRevealToDuel?1.f:RevealSceneAlpha()));
    }
    // La mano del duelo está puesta y acepta clics.
    bool DuelHandShown() const {return DefenseMomentShown()||SpectatorShown();}

    // --- Ventana de defensa: geometría ---
    FBox2D MomentCardRect(int32 I,int32 N,int32 Id) const
    {
        const float W=336,H=475,Step=N>1?FMath::Min(372.f,1660.f/(N-1)):0.f;
        const float X=1920.f-W*.5f+(I-(N-1)*.5f)*Step;
        float Y=CardPlayable(Id)?1680.f:HandSoon.Contains(Id)?1745.f:1800.f;if(Id==Hovered||Id==State.SelectedCard)Y-=40.f;
        return FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+H));
    }
    int32 MomentCardAt(FVector2D P) const
    {
        const int32 N=State.Hand.Num();
        for(int32 I=N-1;I>=0;--I)if(MomentCardRect(I,N,State.Hand[I]).IsInside(P))return State.Hand[I];
        return INDEX_NONE;
    }
    static FBox2D MomentPanelRect(){return FBox2D(FVector2D(2952,1580),FVector2D(3744,2070));}
    static FBox2D MomentMainRect(){return FBox2D(FVector2D(2990,1790),FVector2D(3706,1910));}
    static FBox2D MomentTakeRect(){return FBox2D(FVector2D(2990,1934),FVector2D(3706,2034));}
    bool MomentHasSelection() const {return State.Hand.Contains(State.SelectedCard);}
    bool MomentClickable(FVector2D P) const
    {
        if(!IsLocalDecision()||DuelPicking())return MomentTakeRect().IsInside(P);
        return MomentCardAt(P)!=INDEX_NONE||MomentMainRect().IsInside(P)||(MomentHasSelection()&&MomentTakeRect().IsInside(P));
    }
    void DefenseMomentClick(FVector2D P,const FKey& Button)
    {
        if(Button==EKeys::RightMouseButton){State.Cancel();return;}
        if(Button!=EKeys::LeftMouseButton)return;
        // Mientras deciden los demás, "Saltar" adelanta su espera.
        if(!IsLocalDecision()){if(MomentTakeRect().IsInside(P))SpectatorSkip();return;}
        const bool Selected=MomentHasSelection();
        if(Selected&&MomentMainRect().IsInside(P)){if(CardPlayable(State.SelectedCard))PlaySelected();return;}
        if((Selected?MomentTakeRect():MomentMainRect()).IsInside(P)){State.Cancel();DuelPrimary();return;}
        if(Busy())return;
        const int32 Id=MomentCardAt(P);
        if(Id!=INDEX_NONE){if(Id==State.SelectedCard)State.Cancel();else State.SelectCard(Id);}
        else if(!MomentPanelRect().IsInside(P))State.Cancel();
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
        const float Panel=FMath::Max(DefenseAlpha,SpectatorAlpha),Hand=HandRowAlpha();
        if(Panel>0)DrawDuelPanel(G,E,L+5,Panel);
        DrawChainFlights(G,E,L+14);
        if(RevealAlpha>0)DrawRevealMoment(G,E,L+30,RevealAlpha);
        if(Hand>0)DrawHandRow(G,E,RevealAlpha>0?L+34:L+5,Hand);
        if(OutShown())DrawOutPanel(G,E,L+8);
    }

    void DrawHandRow(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const float Rise=(1-DuelSmooth(Alpha))*260.f;
        const int32 N=State.Hand.Num();
        for(int32 I=0;I<N;++I)
        {
            const int32 Id=State.Hand[I],CardType=FMath::Clamp(Id/4,0,16);const bool Ok=CardPlayable(Id);
            const FBox2D R=MomentCardRect(I,N,Id).ShiftBy(FVector2D(0,Rise));const bool Focus=Id==Hovered||Id==State.SelectedCard;
            const bool Soon=!Ok&&HandSoon.Contains(Id);const int32 CL=L+(Focus?2:0);
            if(Ok)
            {
                for(int32 K=4;K>=1;--K){const FVector2D Grow(K*10.f,K*10.f);FSlateDrawElement::MakeBox(E,CL,G.ToPaintGeometry(R.GetSize()+Grow*2,FSlateLayoutTransform(R.Min-Grow)),&CardFrameBrush,ESlateDrawEffect::None,Hex(TEXT("4FB8C9"),(Focus?.16f:.1f)*Alpha));}
                FSlateDrawElement::MakeBox(E,CL,G.ToPaintGeometry(R.GetSize()+FVector2D(20,20),FSlateLayoutTransform(R.Min-FVector2D(10,10))),&CardFrameBrush,ESlateDrawEffect::None,Hex(TEXT("4FB8C9"),Alpha));
            }
            else if(Soon)FSlateDrawElement::MakeBox(E,CL,G.ToPaintGeometry(R.GetSize()+FVector2D(12,12),FSlateLayoutTransform(R.Min-FVector2D(6,6))),&CardFrameBrush,ESlateDrawEffect::None,Hex(TEXT("8A6A3E"),Alpha));
            else FSlateDrawElement::MakeBox(E,CL,G.ToPaintGeometry(R.GetSize()+FVector2D(0,28),FSlateLayoutTransform(R.Min+FVector2D(0,14))),&CardFrameBrush,ESlateDrawEffect::None,FLinearColor(0,0,0,.5f*Alpha));
            const TArray<FSlateBrush>& Faces=Ok||Soon?HandBrushes:HandDimBrushes;
            if(Faces.IsValidIndex(CardType)&&Faces[CardType].GetResourceObject())
                FSlateDrawElement::MakeBox(E,CL+1,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&Faces[CardType],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
            if(Id==State.SelectedCard)SignalLines(G,E,CL+1,{R.Min+FVector2D(-10,-10),FVector2D(R.Max.X+10,R.Min.Y-10),FVector2D(R.Max.X+10,R.Max.Y),FVector2D(R.Min.X-10,R.Max.Y),R.Min+FVector2D(-10,-10)},Hex(TEXT("FFCF6A"),Alpha),6);
        }
    }
    // Panel de la derecha: qué pasa, jugar la carta elegida, pasar o recibir, y cuánto falta para que siga solo.
    void DrawDuelPanel(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const FBox2D Panel=MomentPanelRect();MomentBox(G,E,L,Panel,MomentPanelBrush,Alpha);
        const FVector2D RingC=Panel.Min+FVector2D(38+67,38+67);
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(134,134),FSlateLayoutTransform(RingC-FVector2D(67,67))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("3A2410"),Alpha));
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(106,106),FSlateLayoutTransform(RingC-FVector2D(53,53))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("1B0D09"),Alpha));
        SignalCircle(G,E,L+2,RingC,60,Hex(TEXT("E8B84A"),Alpha),8);
        SignalIcon(G,E,L+2,RingC+FVector2D(0,-4),2,Hex(TEXT("F3E6CF"),Alpha),26);
        // Sin daño pendiente (Reload!, Shocker!… o el daño ya evitado) no se habla de "recibir el daño".
        const bool Mine=IsLocalDecision(),ToMe=Duel.Target==LocalPlayer&&InDefenseFlow(),Hurts=ToMe&&Duel.Phase==EHookDuelPhase::Defense&&DefensePendingDamage();
        const bool Selected=Mine&&MomentHasSelection();const bool SelOk=Selected&&CardPlayable(State.SelectedCard);
        const bool CanPlay=State.Hand.ContainsByPredicate([&](int32 Id){return CardPlayable(Id);});
        FString Hint=Hurts?TEXT("Elige una defensa o recibe el daño"):TEXT("Puedes jugar una carta o dejar que la bala se resuelva");
        if(DuelPicking())Hint=TEXT("Toca la carta que quieres cancelar");
        else if(!Duel.Alive(LocalPlayer))Hint=CastInfo(FMath::Clamp(LocalCast,0,4)).bFeminine?TEXT("Estás eliminada · solo miras"):TEXT("Estás eliminado · solo miras");
        else if(!Mine&&(Duel.Phase==EHookDuelPhase::Response||Duel.Phase==EHookDuelPhase::RevealResponse))Hint=TEXT("Esperando si alguien responde…");
        else if(!Mine)Hint=FString::Printf(TEXT("%s decide si responde…"),*Who(Duel.DecisionPlayer()));
        else if(Duel.Phase==EHookDuelPhase::Response)Hint=CanPlay?TEXT("Puedes cancelar la última carta con Outlawed o dejar que se resuelva"):TEXT("No puedes responder: la carta se resuelve sola");
        else if(Duel.Phase==EHookDuelPhase::RevealResponse)Hint=CanPlay?TEXT("Puedes jugar una carta rápida antes de que la bala actúe"):TEXT("No tienes cartas rápidas: la bala sigue su curso");
        else if(Duel.Phase==EHookDuelPhase::Retaliation)Hint=CanPlay?TEXT("Recibiste el daño. Puedes jugar una carta o seguir"):TEXT("Recibiste el daño");
        if(Selected&&!SelOk){const FString Reason=Duel.CardReason(LocalPlayer,State.SelectedCard);if(Mine&&!Reason.IsEmpty())Hint=Reason;}
        if(SelOk)Hint=FHookActionCardInfo::ForId(State.SelectedCard).Effect;
        // El texto entero tiene que caber entre el borde del panel y el botón: se reduce la letra antes que cortarlo
        // (Return to Sender quedaba en "En tu defensa," con el límite fijo de 3 líneas).
        const float HX=RingC.X+67+29,HW=Panel.Max.X-38-HX,HTop=Panel.Min.Y+18,HBottom=MomentMainRect().Min.Y-14;
        float HSize=41.f;FSlateFontInfo HF=Barlow(HSize,500);TArray<FString> Lines=WrapWords(Hint,HF,HW);
        while(HSize>26.f&&Lines.Num()*HSize*1.22f>HBottom-HTop){HSize-=1.f;HF=Barlow(HSize,500);Lines=WrapWords(Hint,HF,HW);}
        const float LineH=HSize*1.22f;const int32 MaxLines=FMath::Max(1,FMath::FloorToInt((HBottom-HTop)/LineH));
        if(Lines.Num()>MaxLines){Lines.SetNum(MaxLines);Lines.Last()+=TEXT("…");}
        float HY=FMath::Clamp(RingC.Y-Lines.Num()*LineH*.5f,HTop,HBottom-Lines.Num()*LineH);
        for(const FString& Line:Lines){TextAt(G,E,L+2,Line,HF,FVector2D(HX,HY),Hex(TEXT("F3E6CF"),Alpha));HY+=LineH;}
        const FString TakeLabel=Hurts?FString(TEXT("Recibir 1 herida")):PrimaryLabel();
        auto Button=[&](const FBox2D& R,const FString& Label,const FSlateBrush& Normal,const FSlateBrush& Hover,bool bEnabled,FLinearColor TextColor,bool bPirata)
        {
            const bool Over=bEnabled&&R.IsInside(AimMouse);
            MomentBox(G,E,L+1,R,Over?Hover:Normal,Alpha);
            float Px=bPirata?72.f:53.f;FSlateFontInfo F=bPirata?Pirata(Px):Barlow(Px,700);
            while(Px>34&&Measure(Label,F).X>R.GetSize().X-60){Px-=3;F=bPirata?Pirata(Px):Barlow(Px,700);}
            const FVector2D S=Measure(Label,F);TextColor.A*=Alpha;
            TextAt(G,E,L+2,Label,F,R.GetCenter()-S*.5f,TextColor);
        };
        if(DuelPicking())Button(MomentTakeRect(),TEXT("Volver"),TakeBrush,TakeHoverBrush,true,Hex(TEXT("F3E6CF")),false);
        else if(!Mine)Button(MomentTakeRect(),TEXT("Saltar"),TakeBrush,TakeHoverBrush,true,Hex(TEXT("F3E6CF")),false);
        else if(Selected)
        {
            const FString Name=FHookActionCardInfo::ForId(State.SelectedCard).Name;
            Button(MomentMainRect(),FString::Printf(TEXT("Jugar %s"),*Name),SelOk?PlayTealBrush:PlayOffBrush,PlayTealHoverBrush,SelOk,SelOk?Hex(TEXT("E6FAFD")):Hex(TEXT("7A6A58")),true);
            Button(MomentTakeRect(),TakeLabel,TakeBrush,TakeHoverBrush,true,Hex(TEXT("F3E6CF")),false);
        }
        else Button(MomentMainRect(),TakeLabel,TakeBrush,TakeHoverBrush,true,Hex(TEXT("F3E6CF")),false);
        // Lo que falta para que siga solo: el bot que decide o el avance asistido.
        float Remaining=0,Total=1;
        if(SpectatorCountdown(Remaining,Total))
        {
            const float X0=MomentTakeRect().Min.X,X1=MomentTakeRect().Max.X,Y=1922,Done=FMath::Clamp(1.f-Remaining/FMath::Max(.01f,Total),0.f,1.f);
            SignalLines(G,E,L+1,{FVector2D(X0,Y),FVector2D(X1,Y)},Hex(TEXT("5A4126"),Alpha),4.f);
            SignalLines(G,E,L+2,{FVector2D(X0,Y),FVector2D(FMath::Lerp(X0,X1,Done),Y)},Hex(TEXT("E8B84A"),Alpha),5.f);
        }
    }
