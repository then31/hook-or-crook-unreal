    // Rediseño v1, etapa 4: tu retrato, la barra de turno, los botones de arriba a la derecha y el panel de acción.
    // Solo presentación: lee el estado del duelo y llama a las mismas acciones de siempre.
    TArray<TStrongObjectPtr<UTexture2D>> PlayerAreaTextures;
    TArray<FSlateBrush> PortraitBrushes,GrayPortraitBrushes,HandBrushes;
    // Iconos de SignalIcon por tipo (SourceArt/Redesign/Icons, Scripts/apply_icons.py); vacío = se dibuja con líneas.
    TArray<FSlateBrush> IconBrushes;
    FSlateBrush PrimaryBrush,PrimaryHoverBrush,PrimaryOffBrush,WoundTokenBrush;
    // Retrato en gris para eliminados (Scripts/generate_gray_portraits.py); si falta, el de color.
    const FSlateBrush& PortraitFor(int32 Cast,bool bGray) const
    {return bGray&&GrayPortraitBrushes.IsValidIndex(Cast)&&GrayPortraitBrushes[Cast].GetResourceObject()?GrayPortraitBrushes[Cast]:PortraitBrushes[Cast];}
    void LoadPlayerAreaAssets()
    {
        auto Brush=[&](const FString& Path,FSlateBrush& Out)
        {
            UTexture2D* T=LoadObject<UTexture2D>(nullptr,*Path);
            if(T)PlayerAreaTextures.Emplace(T);
            Out=FSlateBrush();Out.SetResourceObject(T);Out.DrawAs=ESlateBrushDrawType::Image;
            if(T)Out.ImageSize=FVector2D(T->GetSizeX(),T->GetSizeY());
        };
        PortraitBrushes.SetNum(5);GrayPortraitBrushes.SetNum(5);HandBrushes.SetNum(17);
        for(int32 C=0;C<5;++C){const FString Key=CastInfo(C).Key;Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/UI/T_Portrait_%s.T_Portrait_%s"),*Key,*Key),PortraitBrushes[C]);Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/UI/T_Portrait_%s_Gray.T_Portrait_%s_Gray"),*Key,*Key),GrayPortraitBrushes[C]);}
        for(int32 I=0;I<17;++I)Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Hand/T_Hand_%02d.T_Hand_%02d"),I,I),HandBrushes[I]);
        Brush(TEXT("/Game/HookOrCrook/Textures/Redesign/UI/T_Button_Primary.T_Button_Primary"),PrimaryBrush);
        Brush(TEXT("/Game/HookOrCrook/Textures/Redesign/UI/T_Button_PrimaryHover.T_Button_PrimaryHover"),PrimaryHoverBrush);
        Brush(TEXT("/Game/HookOrCrook/Textures/Redesign/UI/T_Button_PrimaryOff.T_Button_PrimaryOff"),PrimaryOffBrush);
        Brush(TEXT("/Game/HookOrCrook/Textures/Tokens/T_wound_token.T_wound_token"),WoundTokenBrush);
        // 0 objetivo (se queda la mira de líneas), 1 congelado, 2 escudo, 3 no target, 4 veneno, 5 rápida.
        static const TCHAR* IconNames[]={nullptr,TEXT("State_Frozen"),TEXT("Type_Defense"),TEXT("State_NoTarget"),TEXT("Dmg_Poison"),TEXT("Type_Quick")};
        IconBrushes.SetNum(UE_ARRAY_COUNT(IconNames));
        for(int32 I=0;I<UE_ARRAY_COUNT(IconNames);++I)if(IconNames[I])Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Icons/T_Icon_%s.T_Icon_%s"),IconNames[I],IconNames[I]),IconBrushes[I]);
    }

    // --- Geometría (unidades de diseño 3840 x 2160) ---
    static FVector2D PortraitCenter(){return FVector2D(86+240,1536+240);}
    static constexpr float PortraitRadius=240.f;
    // Pegado al borde inferior y compactado (pedido del usuario): el panel tapa menos el lado derecho de la mesa.
    static FBox2D PrimaryRect(){return FBox2D(FVector2D(2976,1904),FVector2D(3744,2054));}
    static FBox2D SecondaryRect(){return FBox2D(FVector2D(2976,2068),FVector2D(3744,2142));}
    static bool OverPrimary(FVector2D P){return PrimaryRect().IsInside(P);}
    static bool OverSecondary(FVector2D P){return SecondaryRect().IsInside(P);}
    static FBox2D MenuButtonRect(){return FBox2D(FVector2D(3658,58),FVector2D(3773,173));}
    // Historial como cajón lateral (pedido del usuario, 16/12/2026): cerrado al empezar, pegado al borde izquierdo;
    // solo asoma la pestaña. Al pulsarla (o L) entra deslizándose y la pestaña viaja con su borde.
    static constexpr float FeedW=520.f,FeedTop=330.f,FeedBottom=1500.f,FeedTabW=72.f,FeedTabTop=340.f,FeedTabH=200.f;
    float FeedSlide=0; // 0 = fuera de la vista, 1 = dentro
    float FeedEase() const {const float S=FMath::Clamp(FeedSlide,0.f,1.f);return 1-FMath::Pow(1-S,3.f);}
    float FeedX() const {return -FeedW*(1-FeedEase());}
    bool FeedTabShown() const {return bDuel&&LogColumnAllowed();}
    FBox2D HistoryButtonRect() const {const float X=FeedX()+FeedW;return FBox2D(FVector2D(X,FeedTabTop),FVector2D(X+FeedTabW,FeedTabTop+FeedTabH));}
    bool OverHistoryButton(FVector2D P) const {return FeedTabShown()&&HistoryButtonRect().IsInside(P);}
    // Rediseño v1 (verificación): nada tapa a los rivales. El historial va en la columna izquierda,
    // entre la cabecera del turno y tu retrato; el detalle de carta y la pila, en la franja derecha bajo las placas.
    FBox2D FeedRect() const {return FBox2D(FVector2D(FeedX(),FeedTop),FVector2D(FeedX()+FeedW,FeedBottom));}
    static constexpr float BandLeft=2976.f,BandRight=3776.f,BandBottom=1888.f,ChoiceBandBottom=1756.f;
    float RightBandTop() const
    {
        float Top=1180.f;
        if(bDuel)for(int32 P=1;P<Duel.PlayerCount;++P)
        {const FBox2D R=RivalPlateRect(P);if(R.Max.X>=BandLeft-20&&R.Min.X<=BandRight+20)Top=FMath::Max(Top,R.Max.Y+28);}
        return FMath::Min(Top,1340.f);
    }
    FBox2D RightBandRect() const {return FBox2D(FVector2D(BandLeft,RightBandTop()),FVector2D(BandRight,BandBottom));}

    FSlateRoundedBoxBrush CircleBrush{FLinearColor::White,512.f};
    FSlateRoundedBoxBrush TopButtonBrush{Hex(TEXT("1B0D09"),.8f),19.f,Hex(TEXT("7A5A2E")),2.5f};
    FSlateRoundedBoxBrush TopButtonHoverBrush{Hex(TEXT("2A160E"),.92f),19.f,Hex(TEXT("E8B84A")),3.f};
    FSlateRoundedBoxBrush PhasePillBrush{Hex(TEXT("1B0D09")),10.f};
    FSlateRoundedBoxBrush SecondaryBrush{Hex(TEXT("1B0D09")),19.f,Hex(TEXT("8A6A3E")),2.5f};
    FSlateRoundedBoxBrush SecondaryHoverBrush{Hex(TEXT("2A160E")),19.f,Hex(TEXT("E8B84A")),3.f};
    FSlateRoundedBoxBrush DetailBrush{Hex(TEXT("1B0D09"),.94f),24.f,Hex(TEXT("7A5A2E")),2.5f};
    FSlateRoundedBoxBrush PillShieldBrush{Hex(TEXT("0B2230")),28.f,Hex(TEXT("4FB8C9")),3.f};

    // --- Tu lugar ---
    void DrawPlayerArea(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const FVector2D C=PortraitCenter();const float R=PortraitRadius;
        auto Disc=[&](int32 Layer,float Radius,FLinearColor Color,FVector2D Offset=FVector2D::ZeroVector)
        {FSlateDrawElement::MakeBox(E,Layer,G.ToPaintGeometry(FVector2D(Radius*2,Radius*2),FSlateLayoutTransform(C+Offset-FVector2D(Radius,Radius))),&CircleBrush,ESlateDrawEffect::None,Color);};
        const bool Alive=!bDuel||Duel.Alive(0);
        const bool MyTurn=bDuel&&Alive&&Duel.Phase!=EHookDuelPhase::Finished&&Duel.DecisionPlayer()==0;
        const bool Target=bDuel&&ShowTargetMarks()&&Duel.Target==0&&Alive;
        // Sombra, aro exterior oscuro, borde latón de 14 y el busto.
        for(int32 K=4;K>=1;--K)Disc(L,R+7+K*9,FLinearColor(0,0,0,.12f),FVector2D(0,38));
        if(MyTurn||Target)
        {
            const float Pulse=.75f+.25f*FMath::Sin(float(AnimationTime)*3.f);
            for(int32 K=5;K>=1;--K){FLinearColor Glow=Target?Hex(TEXT("FF3B2E")):Hex(TEXT("FFCF6A"));Glow.A=.07f*Pulse;Disc(L,R+7+K*11,Glow);}
        }
        Disc(L+1,R+7,Hex(TEXT("3A2410")));
        Disc(L+1,R,Hex(TEXT("C9973A")));
        const int32 Cast=FMath::Clamp(LocalCast,0,4);
        if(PortraitBrushes.IsValidIndex(Cast)&&PortraitBrushes[Cast].GetResourceObject())
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(R-14,R-14)*2,FSlateLayoutTransform(C-FVector2D(R-14,R-14))),&PortraitFor(Cast,!Alive),ESlateDrawEffect::None,Alive?FLinearColor::White:FLinearColor(.8f,.8f,.8f,1));
        // MakeBox rellena con el tinte: los aros se trazan como círculos de línea.
        if(Target)SignalCircle(G,E,L+3,C,R+14,Hex(TEXT("FF4A32")),8.f);
        else if(MyTurn)SignalCircle(G,E,L+3,C,R+14,Hex(TEXT("FFCF6A"),.9f),5.f);
        // Nombre (Pirata One de 62) y "· TÚ" en latón, centrados bajo el retrato.
        const FString Name=CastInfo(Cast).Name;const FSlateFontInfo NameFont=Pirata(62),YouFont=SpacedBarlow(36,700);
        const FVector2D NS=Measure(Name,NameFont),YS=Measure(TEXT("· TÚ"),YouFont);
        const float RowW=NS.X+19+YS.X,Top=C.Y+R+22;
        TextAt(G,E,L+2,Name,NameFont,FVector2D(C.X-RowW*.5f,Top),Hex(TEXT("F3E6CF")));
        TextAt(G,E,L+2,TEXT("· TÚ"),YouFont,FVector2D(C.X-RowW*.5f+NS.X+19,Top+NS.Y*.5f-YS.Y*.5f),Hex(TEXT("E8B84A")));
        // Heridas a la derecha (x 600, y 1896) y "N de 4 heridas".
        const FVector2D W(600,1896);const int32 Wounds=bDuel?Duel.Wounds[0]:0;
        DrawWoundRow(G,E,L+2,W,Wounds,43.f,14.f);
        if(Alive)TextAt(G,E,L+2,FString::Printf(TEXT("%d de 4 heridas"),Wounds),Barlow(38,600),W+FVector2D(0,57),Hex(TEXT("E8D6B8")));
        else TextAt(G,E,L+2,OutLabel(LocalPlayer),SpacedBarlow(41,700),W+FVector2D(0,57),Hex(TEXT("C2321F")));
        // Estados sobre las heridas.
        TArray<FPill> Pills=RivalPills(0);
        if(bDuel&&Alive&&Duel.Shield[0])Pills.Add({TEXT("ESCUDO"),2,&PillShieldBrush,Hex(TEXT("8FE3EE"))});
        const FSlateFontInfo PillFont=SpacedBarlow(34,700);float X=W.X;
        for(const FPill& Pill:Pills)
        {
            const float PW=Measure(Pill.Label,PillFont).X+38+48;const float Y=W.Y-80;
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(PW,58),FSlateLayoutTransform(FVector2D(X,Y))),Pill.Brush,ESlateDrawEffect::None,Fill(*Pill.Brush));
            SignalIcon(G,E,L+3,FVector2D(X+24+19,Y+29),Pill.Icon,Pill.Color,13);
            TextAt(G,E,L+3,Pill.Label,PillFont,FVector2D(X+24+38+10,Y+(58-Measure(Pill.Label,PillFont).Y)*.5f),Pill.Color);
            X+=PW+14;
        }
    }

    // --- Barra de turno ---
    void DrawTurnBar(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const FVector2D O(77,58);
        const FString Turn=FString::Printf(TEXT("Turno %d"),FMath::Max(1,Duel.Turn));
        const FString Who2=Duel.Phase==EHookDuelPhase::Finished?FString(TEXT("Fin de la partida")):Duel.Active==0?FString(TEXT("Tu ataque")):FString::Printf(TEXT("Turno de %s"),*Who(Duel.Active));
        const FSlateFontInfo TurnFont=Pirata(106),SubFont=Barlow(48,600);
        const FVector2D TS=Measure(Turn,TurnFont),SS=Measure(Who2,SubFont);
        TextAt(G,E,L,Turn,TurnFont,O,Hex(TEXT("F3E6CF")));
        TextAt(G,E,L,Who2,SubFont,FVector2D(O.X+TS.X+34,O.Y+TS.Y*.78f-SS.Y*.82f),Hex(TEXT("E8B84A")));
        const TCHAR* Labels[]={TEXT("INICIO"),TEXT("OBJETIVO"),TEXT("PREPARAR"),TEXT("DISPARO"),TEXT("DEFENSA")};
        const int32 Active=Duel.Phase==EHookDuelPhase::Finished?INDEX_NONE:VisualPhase();
        const FSlateFontInfo PillFont=SpacedBarlow(36,600);float X=O.X;const float Y=O.Y+TS.Y+14;
        for(int32 I=0;I<5;++I)
        {
            const FVector2D S=Measure(Labels[I],PillFont),Size(S.X+48,S.Y+20);const bool On=I==Active;
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2D(X,Y))),&PhasePillBrush,ESlateDrawEffect::None,On?Hex(TEXT("E8B84A")):Hex(TEXT("1B0D09"),.9f));
            TextAt(G,E,L+1,Labels[I],PillFont,FVector2D(X+24,Y+10),On?Hex(TEXT("1B0D09")):Hex(TEXT("A8957A")));
            X+=Size.X+14;
        }
    }

    // --- Botones de arriba a la derecha (115 x 115, icono de trazo) ---
    void DrawTopButtons(const FGeometry& G,FSlateWindowElementList& E,int32 L,bool bHistory=true) const
    {
        const FLinearColor Stroke=Hex(TEXT("E8C98A"));
        for(int32 B=1;B<2;++B) // el historial ya no va arriba: es la pestaña del cajón izquierdo
        {
            const FBox2D R=B==0?HistoryButtonRect():MenuButtonRect();const bool Hover=R.IsInside(AimMouse)||(B==0&&bFeedExpanded);
            const FSlateBrush& Brush=Hover?TopButtonHoverBrush:TopButtonBrush;
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&Brush,ESlateDrawEffect::None,Fill(Brush));
            const FVector2D C=R.GetCenter();
            if(B==0)
            {
                SignalLines(G,E,L+1,{C+FVector2D(-19,-17),C+FVector2D(19,-17)},Stroke,4.8f);
                SignalLines(G,E,L+1,{C+FVector2D(-19,0),C+FVector2D(19,0)},Stroke,4.8f);
                SignalLines(G,E,L+1,{C+FVector2D(-19,17),C+FVector2D(5,17)},Stroke,4.8f);
            }
            else
            {
                SignalCircle(G,E,L+1,C,7.2f,Stroke,4.8f);
                for(int32 I=0;I<8;++I){const float A=I*PI/4;const FVector2D D(FMath::Cos(A),FMath::Sin(A));const float In=I%2?17.f:19.f,Out=I%2?22.f:26.f;SignalLines(G,E,L+1,{C+D*In,C+D*Out},Stroke,4.8f);}
            }
            if(R.IsInside(AimMouse))
            {
                const FString Tip=B==0?TEXT("Historial"):TEXT("Pausa · Esc");const FSlateFontInfo F=Barlow(36,600);const FVector2D S=Measure(Tip,F);
                TextAt(G,E,L+1,Tip,F,FVector2D(FMath::Min(C.X-S.X*.5f,3800-S.X),R.Max.Y+12),Hex(TEXT("E8D6B8")));
            }
        }
    }

    // --- Panel de acción (x 2976, y 1536, ancho 768) ---
    static TArray<FString> WrapWords(const FString& Text,const FSlateFontInfo& Font,float Width)
    {
        TArray<FString> Words,Lines;Text.ParseIntoArrayWS(Words);FString Line;
        for(const FString& Word:Words){const FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;if(!Line.IsEmpty()&&Measure(Next,Font).X>Width){Lines.Add(Line);Line=Word;}else Line=Next;}
        if(!Line.IsEmpty())Lines.Add(Line);
        return Lines;
    }
    void DrawActionPanel(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& Phase,const FString& Instruction,const FString& Primary,bool bPrimary,const FString& Secondary,bool bSecondary) const
    {
        const float X=2976,Width=768,InstructionBottom=1886;
        const FSlateFontInfo InstructionFont=Barlow(48,500);
        TArray<FString> Lines=WrapWords(Instruction,InstructionFont,Width);if(Lines.Num()>2)Lines.SetNum(2);
        float Y=InstructionBottom-Lines.Num()*56;
        if(!Phase.IsEmpty())TextAt(G,E,L,Phase,SpacedBarlow(36,700),FVector2D(X,Y-50),Hex(TEXT("E8B84A")));
        for(const FString& Line:Lines){TextAt(G,E,L,Line,InstructionFont,FVector2D(X,Y),Hex(TEXT("F3E6CF")));Y+=56;}
        // Botón principal: degradado pólvora con sombra inferior #4A0D08 (textura), texto en Pirata One de hasta 91.
        const FBox2D P=PrimaryRect();const bool Hover=bPrimary&&OverPrimary(AimMouse);
        const FSlateBrush& Brush=!bPrimary?PrimaryOffBrush:Hover?PrimaryHoverBrush:PrimaryBrush;
        if(Brush.GetResourceObject())FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(768,P.GetSize().Y*187.f/173.f),FSlateLayoutTransform(P.Min)),&Brush,ESlateDrawEffect::None,FLinearColor::White);
        else FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(P.GetSize(),FSlateLayoutTransform(P.Min)),&PanelFill,ESlateDrawEffect::None,bPrimary?Hex(TEXT("B8301F")):Hex(TEXT("2E1A12")));
        float Px=82;FSlateFontInfo PF=Pirata(Px);while(Px>50&&Measure(Primary,PF).X>Width-150){Px-=3;PF=Pirata(Px);}
        const FVector2D PS=Measure(Primary,PF);
        TextAt(G,E,L+1,Primary,PF,P.GetCenter()-PS*.5f+FVector2D(0,-4),bPrimary?Hex(TEXT("FFF4DE")):Hex(TEXT("8A7560")));
        if(Secondary.IsEmpty())return;
        const FBox2D S=SecondaryRect();const bool SHover=bSecondary&&OverSecondary(AimMouse);
        const FSlateBrush& SB=SHover?SecondaryHoverBrush:SecondaryBrush;
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(S.GetSize(),FSlateLayoutTransform(S.Min)),&SB,ESlateDrawEffect::None,Fill(SB,bSecondary?1.f:.6f));
        const FSlateFontInfo SF=Barlow(40,600);const FVector2D SS=Measure(Secondary,SF);
        TextAt(G,E,L+1,Secondary,SF,S.GetCenter()-SS*.5f,bSecondary?Hex(TEXT("E8D6B8")):Hex(TEXT("6E5E48")));
    }
    FString PhaseTitle() const
    {
        if(!bDuel)return TEXT("MESA DE PRÁCTICA");
        if(HandChoosing())return Duel.Phase==EHookDuelPhase::DiscardChoice?TEXT("SHOCKER!"):FHookHandSelectionPolicy::Optional(Duel)?TEXT("GUNS DOWN"):TEXT("SECOND WIND");
        switch(Duel.Phase)
        {
        case EHookDuelPhase::AwaitTurn:return TEXT("INICIO DEL TURNO");
        case EHookDuelPhase::StartStates:return TEXT("ESTADOS");
        case EHookDuelPhase::ChooseTarget:return TEXT("ELEGIR OBJETIVO");
        case EHookDuelPhase::BiteTarget:return TEXT("SEGUNDO OBJETIVO");
        case EHookDuelPhase::Attack:return TEXT("PREPARAR EL DISPARO");
        case EHookDuelPhase::Revealing:return TEXT("DISPARO");
        case EHookDuelPhase::ExtraShot:return TEXT("DISPARO ADICIONAL");
        case EHookDuelPhase::AwaitDefense:case EHookDuelPhase::Defense:return TEXT("DEFENSA");
        case EHookDuelPhase::RevealResponse:return TEXT("BALA REVELADA");
        case EHookDuelPhase::Response:return TEXT("RESPUESTA");
        case EHookDuelPhase::Retaliation:return TEXT("REPRESALIA");
        case EHookDuelPhase::GlobalResponse:return TEXT("DAÑO INEVITABLE");
        case EHookDuelPhase::Result:return TEXT("RESULTADO");
        case EHookDuelPhase::ActionChoice:return TEXT("ELECCIÓN");
        case EHookDuelPhase::Finished:return TEXT("FIN DE LA PARTIDA");
        default:return TEXT("");
        }
    }
    FString PanelInstruction() const
    {
        if(!bDuel)return TEXT("Empieza una partida contra los bots.");
        if(Duel.Phase==EHookDuelPhase::Finished)return CastNames(Duel.Message);
        if(TableAiming())return PickedAim()==INDEX_NONE?(HasActionChoice()?Duel.ChoiceTitle:FString(TEXT("Elige un rival iluminado en la mesa."))):FString::Printf(TEXT("Objetivo: %s"),*Who(PickedAim()));
        if(!IsLocalDecision())return FString::Printf(TEXT("Decide %s."),*Who(Duel.DecisionPlayer()));
        const bool Bullet=Duel.Stack.IsEmpty()&&(Duel.Phase==EHookDuelPhase::Defense||Duel.Phase==EHookDuelPhase::RevealResponse);
        const FString BulletName=FHookBulletCardInfo::ForType(Duel.BulletType).Name;
        switch(Duel.Phase)
        {
        case EHookDuelPhase::AwaitTurn:return TEXT("Tu turno empieza cuando quieras.");
        case EHookDuelPhase::StartStates:return TEXT("Puedes curarte antes de resolver tus estados.");
        case EHookDuelPhase::Attack:return Duel.Valid(Duel.Target)?FString::Printf(TEXT("Juega cartas de Ataque o revela la bala contra %s."),*Who(Duel.Target)):FString(TEXT("Juega cartas de Ataque o revela la bala."));
        case EHookDuelPhase::ExtraShot:return TEXT("Revela otra bala contra el mismo objetivo.");
        case EHookDuelPhase::Response:return TEXT("Responde o pasa; la acción sigue pendiente.");
        case EHookDuelPhase::Defense:return Bullet?FString::Printf(TEXT("%s contra %s: defiéndete o resuelve."),*BulletName,Duel.Target==0?TEXT("ti"):*Who(Duel.Target)):FString(TEXT("Puedes encadenar defensas y cartas rápidas."));
        case EHookDuelPhase::RevealResponse:return Bullet?FString::Printf(TEXT("%s: cartas rápidas antes de resolverla."),*BulletName):FString(TEXT("Cartas rápidas antes de resolver la bala."));
        case EHookDuelPhase::Retaliation:return TEXT("El daño ya ocurrió: represalia o carta rápida.");
        case EHookDuelPhase::GlobalResponse:return TEXT("Daño inevitable pendiente: puedes usar rápidas.");
        case EHookDuelPhase::AwaitDefense:return TEXT("Prepárate para defenderte.");
        case EHookDuelPhase::Result:return Duel.Message.Contains(TEXT("pierdes este turno"))?FString(TEXT("Estás congelado: robas 1 carta y pierdes este turno.")):FString(TEXT("El disparo terminó."));
        default:return TEXT("");
        }
    }
    FString PrimaryLabel() const
    {
        if(TableAiming())return TEXT("Confirmar objetivo");
        if(bDuel&&IsLocalDecision()&&(Duel.Phase==EHookDuelPhase::Attack||Duel.Phase==EHookDuelPhase::ExtraShot))return TEXT("¡Disparar!");
        return DuelPrimaryLabel();
    }
    // Detalle de la carta (al pasar el cursor o al seleccionarla), en la franja derecha bajo las placas de los rivales.
    // Con la carta seleccionada, la franja tapa la instrucción del panel: el estado ("Lista para jugar." o el motivo) va al pie.
    FSlateRoundedBoxBrush FootOkBrush{Hex(TEXT("3A2410"),.96f),12.f,Hex(TEXT("8A6A3E")),2.f},FootNoBrush{Hex(TEXT("2E0E0A"),.96f),12.f,Hex(TEXT("8E2A1C")),2.f};
    void DrawCardDetail(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 CardId,const FString& Footer=FString(),bool bFooterOk=true,const FBox2D* At=nullptr,const FString& Head=FString()) const
    {
        const FBox2D Band=At?*At:RightBandRect();const FVector2D Pos=Band.Min,Size=Band.GetSize();
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(Pos)),&DetailBrush,ESlateDrawEffect::None,Fill(DetailBrush));
        const int32 Type=FMath::Clamp(CardId/4,0,16);const auto& Info=FHookActionCardInfo::ForId(CardId);
        // Pie a todo el ancho: qué pasaría, por qué no se puede o el estado de la carta.
        const FSlateFontInfo FootFont=Barlow(36,600);
        TArray<FString> Foot=Footer.IsEmpty()?TArray<FString>():WrapWords(Footer,FootFont,Size.X-84);if(Foot.Num()>3)Foot.SetNum(3);
        const float FootH=Foot.IsEmpty()?0.f:Foot.Num()*44+32+(Head.IsEmpty()?0:42);
        if(FootH>0)
        {
            const FVector2D FS(Size.X-28,FootH),FP(Pos.X+14,Pos.Y+Size.Y-14-FootH);
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FS,FSlateLayoutTransform(FP)),bFooterOk?&FootOkBrush:&FootNoBrush,ESlateDrawEffect::None,Fill(bFooterOk?FootOkBrush:FootNoBrush));
            float FY=FP.Y+14;
            if(!Head.IsEmpty()){TextAt(G,E,L+2,Head,SpacedBarlow(28,700),FVector2D(FP.X+28,FY),bFooterOk?Hex(TEXT("E8B84A")):Hex(TEXT("FF7A5C")));FY+=42;}
            for(const FString& Line:Foot){TextAt(G,E,L+2,Line,FootFont,FVector2D(FP.X+28,FY),Hex(TEXT("FFF4DE")));FY+=44;}
        }
        const float ArtH=FMath::Min(495.f,Size.Y-56-(FootH>0?FootH+4:0.f)),ArtW=ArtH*350.f/495.f;
        if(HandBrushes.IsValidIndex(Type)&&HandBrushes[Type].GetResourceObject())
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(ArtW,ArtH),FSlateLayoutTransform(Pos+FVector2D(28,28))),&HandBrushes[Type],ESlateDrawEffect::None,FLinearColor::White);
        const float X=Pos.X+28+ArtW+30,Width=Pos.X+Size.X-28-X;float Y=Pos.Y+28;
        for(const FString& Line:WrapWords(Info.Name,Pirata(52),Width)){TextAt(G,E,L+1,Line,Pirata(52),FVector2D(X,Y),Hex(TEXT("FFF4DE")));Y+=56;}
        const FString Raw=Info.Timing;const bool Quick=Raw.Contains(TEXT("rápida")),Both=Raw.Contains(TEXT("/")),Defense=Raw.StartsWith(TEXT("Defensa"));
        const FString Timing=Quick?TEXT("RÁPIDA"):Both?TEXT("ATAQUE · DEFENSA"):Defense?TEXT("DEFENSA"):TEXT("ATAQUE");
        const FLinearColor TypeColor=Quick?Hex(TEXT("E8B84A")):Defense?Hex(TEXT("4FB8C9")):Hex(TEXT("E0563F"));
        TextAt(G,E,L+1,Timing,SpacedBarlow(30,700),FVector2D(X,Y+2),TypeColor);Y+=52;
        const FSlateFontInfo Body=Barlow(33,500);
        const float Bottom=Pos.Y+Size.Y-28-FootH;
        for(const FString& Line:WrapWords(Info.Effect,Body,Width)){if(Y+40>Bottom)break;TextAt(G,E,L+1,Line,Body,FVector2D(X,Y),Hex(TEXT("E8D6B8")));Y+=40;}
    }
