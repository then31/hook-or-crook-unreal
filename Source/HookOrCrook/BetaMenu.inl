    // 0: mesa, 1: menú principal, 2: elige tu pistolero y prepara la mesa. El menú nunca hace avanzar la partida.
    // Rediseño v1, etapa 6: pantallas nuevas sobre los fondos de SourceArt/Redesign/Screens.
    int32 MenuScreen=1,BotCount=1,BotDifficulty=1,MenuFocus=0;
    TArray<FSlateBrush> MenuBrushes;
    FSlateRoundedBoxBrush MenuTile{FLinearColor::White,18.f};
    static bool MenuRect(FVector2D P,float X,float Y,float W,float H)
    {return P.X>=X&&P.X<=X+W&&P.Y>=Y&&P.Y<=Y+H;}

    // --- Geometría (unidades de diseño 3840 x 2160) ---
    // Menú principal: 0 jugar, 1 amigos (próximamente), 2 pistoleros, 3 cómo se juega, 4 opciones (etapa 7), 5 salir.
    // 3: opciones (40-42 cámara de duelo, 50-54 volumen de efectos, 60-64 de la música, 70-72 velocidad, 43 volver).
    static FBox2D HomeButtonRect(int32 Id)
    {
        if(Id==5)return FBox2D(FVector2D(1060,2030),FVector2D(1334,2100));
        const float X=230,W=1104;
        if(Id==0)return FBox2D(FVector2D(X,1031),FVector2D(X+W,1194));
        const float Y=1223+(Id-1)*159;
        return FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+130));
    }
    // Elige tu pistolero: 0-4 bustos, 10-14 rivales, 20-22 dificultad, 30 sentarse, 31 volver.
    static FBox2D SetupRect(int32 Id)
    {
        if(Id>=0&&Id<5){const float X=115+Id*312;return FBox2D(FVector2D(X,1848),FVector2D(X+278,1848+230));}
        const float PX=2832+62,PW=893-124;
        if(Id>=10&&Id<15){const float BW=(PW-4*19)/5.f,X=PX+(Id-10)*(BW+19);return FBox2D(FVector2D(X,594),FVector2D(X+BW,709));}
        if(Id>=20&&Id<23){const float BW=(PW-2*19)/3.f,X=PX+(Id-20)*(BW+19);return FBox2D(FVector2D(X,822),FVector2D(X+BW,937));}
        if(Id==30)return FBox2D(FVector2D(PX,1210),FVector2D(PX+PW,1210+187));
        if(Id==31)return FBox2D(FVector2D(115,86),FVector2D(230,201));
        return FBox2D(FVector2D(-1,-1),FVector2D(-1,-1));
    }
    TArray<int32> MenuIds(int32 Screen) const
    {
        if(Screen==1)return {0,2,3,4,5};
        if(Screen==3)return {40,41,42,70,71,72,50,51,52,53,54,60,61,62,63,64,43};
        return {0,1,2,3,4,10,11,12,13,14,20,21,22,30,31};
    }
    int32 MenuHit(FVector2D P) const
    {
        for(int32 Id:MenuIds(MenuScreen))if((MenuScreen==1?HomeButtonRect(Id):MenuScreen==3?OptionsRect(Id):SetupRect(Id)).IsInside(P))return Id;
        return INDEX_NONE;
    }
    // Los bots toman al azar los personajes que no elegiste (solo presentación: no toca las reglas).
    TArray<int32> RivalShuffle;
    void ShuffleRivals()
    {
        RivalShuffle.Reset();for(int32 C=0;C<5;++C)if(C!=LocalCast)RivalShuffle.Add(C);
        for(int32 I=RivalShuffle.Num()-1;I>0;--I)RivalShuffle.Swap(I,FMath::RandRange(0,I));
    }
    void MenuActivate(int32 Id)
    {
        if(Id!=INDEX_NONE)Sfx(Id==31||Id==43?TEXT("UiBack"):TEXT("UiClick"),.6f);
        if(MenuScreen==1)
        {
            if(Id==0||Id==2){MenuScreen=2;MenuFocus=30;}
            else if(Id==3)bShowHelp=true;
            else if(Id==4){MenuScreen=3;MenuFocus=40+DuelCamera;}
            else if(Id==5)UKismetSystemLibrary::QuitGame(Controller.Get(),Controller.Get(),EQuitPreference::Quit,false);
        }
        else if(MenuScreen==2)
        {
            if(Id>=0&&Id<5)LocalCast=Id;
            else if(Id>=10&&Id<15)BotCount=Id-9;
            else if(Id>=20&&Id<23)BotDifficulty=Id-20;
            else if(Id==30){ShuffleRivals();StartDuel();}
            else if(Id==31){MenuScreen=1;MenuFocus=0;}
        }
        else if(MenuScreen==3)
        {
            // Etapa 7: "Cámara de duelo" (se guarda entre partidas).
            if(Id>=40&&Id<43)SetDuelCamera(Id-40);
            else if(Id>=50&&Id<=54)SetEffectsStep(Id-50);
            else if(Id>=60&&Id<=64)SetMusicStep(Id-60);
            else if(Id>=70&&Id<=72)SetPaceStep(Id-70);
            else if(Id==43){MenuScreen=1;MenuFocus=4;}
        }
    }
    void MenuKey(FKey Key)
    {
        if(bShowHelp){if(Key==EKeys::Escape||Key==EKeys::F1||Key==EKeys::Enter)bShowHelp=false;return;}
        if(Key==EKeys::F1){bShowHelp=true;return;}
        if(Key==EKeys::Escape){if(MenuScreen==2||MenuScreen==3){MenuFocus=MenuScreen==3?4:0;MenuScreen=1;}return;}
        const TArray<int32> Ids=MenuIds(MenuScreen);const int32 Count=Ids.Num();
        int32 Index=Ids.IndexOfByKey(MenuFocus);if(Index==INDEX_NONE)Index=0;
        if(Key==EKeys::Tab||Key==EKeys::Down||Key==EKeys::Right)MenuFocus=Ids[(Index+1)%Count];
        else if(Key==EKeys::Up||Key==EKeys::Left)MenuFocus=Ids[(Index-1+Count)%Count];
        else if(Key==EKeys::Enter||Key==EKeys::SpaceBar)MenuActivate(MenuFocus);
    }

    // --- Dibujo ---
    FSlateRoundedBoxBrush MenuSecondaryBrush{Hex(TEXT("1B0D09")),19.f,Hex(TEXT("6A4A26")),2.5f};
    FSlateRoundedBoxBrush MenuSecondaryHoverBrush{Hex(TEXT("2A160E")),19.f,Hex(TEXT("E8B84A")),3.f};
    FSlateRoundedBoxBrush MenuDisabledBrush{Hex(TEXT("1B0D09"),.75f),19.f,Hex(TEXT("4A3420")),2.5f};
    FSlateRoundedBoxBrush SetupPanelBrush{Hex(TEXT("1B0D09"),.93f),24.f,Hex(TEXT("7A5A2E")),2.5f};
    FSlateRoundedBoxBrush ToggleOnBrush{Hex(TEXT("E8B84A")),14.f,Hex(TEXT("E8B84A")),2.5f};
    FSlateRoundedBoxBrush ToggleOffBrush{Hex(TEXT("120806")),14.f,Hex(TEXT("6A4A26")),2.5f};
    FSlateRoundedBoxBrush ToggleHoverBrush{Hex(TEXT("2A160E")),14.f,Hex(TEXT("E8B84A")),2.5f};
    FSlateRoundedBoxBrush BustBrush{Hex(TEXT("2A0F0A")),19.f,Hex(TEXT("4A3220")),7.f};
    FSlateRoundedBoxBrush BustOnBrush{Hex(TEXT("2A0F0A")),19.f,Hex(TEXT("E8B84A")),7.f};
    FSlateRoundedBoxBrush BustHoverBrush{Hex(TEXT("2A0F0A")),19.f,Hex(TEXT("B8935A")),7.f};
    static const TCHAR* CastLine(int32 C)
    {
        static const TCHAR* Lines[]={
            TEXT("Pistolera felina. Sonríe justo antes de que algo salga mal."),
            TEXT("Capa en jirones, brazo de latón y ninguna prisa."),
            TEXT("El pistolero de Outlawed: gafas rojas y bufanda al viento."),
            TEXT("Autómata de blindaje índigo con un núcleo que cambia de color."),
            TEXT("Cuatro brazos, dos sables y dos revólveres.")};
        return Lines[FMath::Clamp(C,0,4)];
    }
    void DrawBackdrop(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FSlateBrush& B,float Alpha=1.f) const
    {
        if(B.GetResourceObject())FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(3840,2160),FSlateLayoutTransform(FVector2D::ZeroVector)),&B,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        else FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Hex(TEXT("1A0807"),Alpha));
    }
    // Botón principal con la textura pólvora en nueve partes (las esquinas no se estiran).
    void DrawPowderButton(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FBox2D& R,const FString& Label,bool bHover,float Alpha=1.f,float Px=82.f) const
    {
        const FSlateBrush& B=bHover?PrimaryHoverBoxBrush:PrimaryBoxBrush;
        if(B.GetResourceObject())FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        FSlateFontInfo F=Pirata(Px);while(Px>40&&Measure(Label,F).X>R.GetSize().X-80){Px-=3;F=Pirata(Px);}
        const FVector2D S=Measure(Label,F);
        TextAt(G,E,L+1,Label,F,R.GetCenter()-S*.5f+FVector2D(0,-8),Hex(TEXT("FFF4DE"),Alpha));
    }
    // --- Estilo común de las ventanas emergentes (pedido del usuario, 16/12/2026) ---
    // Las pantallas principales son la referencia: fondo oscurecido, panel del saloon (SetupPanelBrush), títulos en Pirata,
    // texto en Barlow, botón principal pólvora (DrawPowderButton) y secundarios con borde de latón (DrawSecondaryButton).
    static FLinearColor UiCream(){return Hex(TEXT("FFF4DE"));}
    static FLinearColor UiBody(){return Hex(TEXT("E8D6B8"));}
    static FLinearColor UiMuted(){return Hex(TEXT("A8916E"));}
    static FLinearColor UiGold(){return Hex(TEXT("E8B84A"));}
    // Las ventanas de descartes y de elegir carta se dibujan en 3840×2160 y se encogen para terminar encima de tu mano.
    static constexpr float ModalScale=.92f;
    static FVector2D ModalOffset(){return FVector2D(1920.f*(1.f-ModalScale),1708.f-1980.f*ModalScale);}
    static FGeometry ModalGeometry(const FGeometry& G){return G.MakeChild(FVector2D(3840,2160),FSlateLayoutTransform(ModalScale,ModalOffset()));}
    static FVector2D ModalPoint(FVector2D P){return (P-ModalOffset())/ModalScale;}
    static FBox2D ModalBox(){return FBox2D(ModalOffset()+FVector2D(520,180)*ModalScale,ModalOffset()+FVector2D(3320,1980)*ModalScale);}
    void DrawModalFrame(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FBox2D& R,float Dim=.82f) const
    {
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Hex(TEXT("0A0503"),Dim));
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&SetupPanelBrush,ESlateDrawEffect::None,Fill(SetupPanelBrush));
    }
    void DrawSecondaryButton(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FBox2D& R,const FString& Label,bool bFocus,float Px=46.f,bool bEnabled=true) const
    {
        const FSlateBrush& B=!bEnabled?MenuDisabledBrush:bFocus?MenuSecondaryHoverBrush:MenuSecondaryBrush;
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
        FSlateFontInfo F=Barlow(Px,600);while(Px>24&&Measure(Label,F).X>R.GetSize().X-40){Px-=2;F=Barlow(Px,600);}
        const FVector2D S=Measure(Label,F);
        TextAt(G,E,L+1,Label,F,R.GetCenter()-S*.5f,!bEnabled?Hex(TEXT("8A7A62")):bFocus?UiCream():UiBody());
    }
    void TextCentered(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& T,const FSlateFontInfo& F,FVector2D Center,FLinearColor C) const
    {const FVector2D S=Measure(T,F);TextAt(G,E,L,T,F,Center-S*.5f,C);}
    // Texto partido en líneas a un ancho; devuelve la Y donde termina.
    float TextWrapped(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& T,const FSlateFontInfo& F,FVector2D P,float Width,float LineH,FLinearColor C,bool bCenter=false) const
    {
        for(const FString& Row:WrapWords(T,F,Width)){if(bCenter)TextCentered(G,E,L,Row,F,FVector2D(P.X+Width*.5f,P.Y+LineH*.5f),C);else TextAt(G,E,L,Row,F,P,C);P.Y+=LineH;}
        return P.Y;
    }
    void DrawMenu(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(MenuScreen==2){DrawSetupScreen(G,E,L);return;}
        if(MenuScreen==3){DrawOptionsScreen(G,E,L);return;}
        DrawBackdrop(G,E,L,MenuBgBrush);
        // Los cinco pistoleros de pie sobre la loma (orden del concepto: los de adelante al final).
        struct FStand{int32 Cast;float Left,Top,H,Bright;};
        const FStand Stands[]={{1,1824,792,1150,.85f},{3,2976,840,1104,.85f},{4,2472,720,1236,.9f},{2,2112,936,1150,1.f},{0,2760,984,1104,1.f}};
        for(int32 I=0;I<5;++I)DrawFigure(G,E,L+1+I*2,Stands[I].Cast,Stands[I].Left,Stands[I].Top,Stands[I].H,false,FLinearColor::Transparent,1.f,Stands[I].Bright);
        // Panel izquierdo: logo, lema y botones.
        if(MenuBrushes.IsValidIndex(1)&&MenuBrushes[1].GetResourceObject())FSlateDrawElement::MakeBox(E,L+12,G.ToPaintGeometry(FVector2D(456,559),FSlateLayoutTransform(FVector2D(230,168))),&MenuBrushes[1],ESlateDrawEffect::NoGamma,FLinearColor::White);
        TextAt(G,E,L+12,TEXT("Un saloon al borde de la galaxia."),Pirata(82),FVector2D(230,789),Hex(TEXT("F3E6CF")));
        TextAt(G,E,L+12,TEXT("Una bala para cada uno."),Pirata(82),FVector2D(230,879),Hex(TEXT("F3E6CF")));
        const bool Mouse=MenuFocus>=0;
        DrawPowderButton(G,E,L+12,HomeButtonRect(0),TEXT("Jugar contra bots"),MenuFocus==0);
        const TCHAR* Labels[]={TEXT(""),TEXT("Partida con amigos"),TEXT("Pistoleros"),TEXT("Cómo se juega"),TEXT("Opciones")};
        for(int32 Id=1;Id<=4;++Id)
        {
            const FBox2D R=HomeButtonRect(Id);const bool Soon=Id==1;const bool Focus=!Soon&&MenuFocus==Id&&Mouse;
            const FSlateBrush& B=Soon?MenuDisabledBrush:Focus?MenuSecondaryHoverBrush:MenuSecondaryBrush;
            FSlateDrawElement::MakeBox(E,L+12,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            const FSlateFontInfo F=Barlow(58,600);const FVector2D S=Measure(Labels[Id],F);
            TextAt(G,E,L+13,Labels[Id],F,FVector2D(R.Min.X+62,R.GetCenter().Y-S.Y*.5f),Soon?Hex(TEXT("8A7A62")):Hex(TEXT("E8D6B8")));
            if(Soon){const FSlateFontInfo T=SpacedBarlow(36,700);const FVector2D TS=Measure(TEXT("PRÓXIMAMENTE"),T);TextAt(G,E,L+13,TEXT("PRÓXIMAMENTE"),T,FVector2D(R.Max.X-62-TS.X,R.GetCenter().Y-TS.Y*.5f),Hex(TEXT("B8A07A")));}
        }
        TextAt(G,E,L+12,TEXT("BETA · REGLAMENTO V0.8"),SpacedBarlow(34,600),FVector2D(230,2045),Hex(TEXT("A8957A")));
        const FBox2D Q=HomeButtonRect(5);const FSlateFontInfo QF=SpacedBarlow(34,600);const FVector2D QS=Measure(TEXT("SALIR DEL JUEGO"),QF);
        TextAt(G,E,L+12,TEXT("SALIR DEL JUEGO"),QF,FVector2D(Q.Max.X-QS.X,Q.GetCenter().Y-QS.Y*.5f),MenuFocus==5?Hex(TEXT("E8B84A")):Hex(TEXT("A8957A")));
    }
    void DrawSetupScreen(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        DrawBackdrop(G,E,L,SetupBgBrush);
        const int32 Cast=FMath::Clamp(LocalCast,0,4);const FHocCast& C=CastInfo(Cast);
        // Figura elegida, centrada sobre su sombra (x 1080).
        const float FigH=1560.f,CanvasH=FigH/C.FigureFraction,FigW=CanvasH*C.CanvasAspect-CanvasH*(1-C.FigureFraction);
        DrawFigure(G,E,L+1,Cast,1080-FigW*.5f,180,FigH,false,FLinearColor::Transparent,1.f,1.f);
        // Volver y título.
        {
            const FBox2D B=SetupRect(31);const bool Hover=MenuFocus==31;const FSlateBrush& Br=Hover?TopButtonHoverBrush:TopButtonBrush;
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(B.GetSize(),FSlateLayoutTransform(B.Min)),&Br,ESlateDrawEffect::None,Fill(Br));
            const FVector2D BC=B.GetCenter();SignalLines(G,E,L+5,{BC+FVector2D(12,-26),BC+FVector2D(-14,0),BC+FVector2D(12,26)},Hex(TEXT("E8C98A")),6);
            TextAt(G,E,L+4,TEXT("Elige tu pistolero"),Pirata(110),FVector2D(264,86+57-Measure(TEXT("Elige tu pistolero"),Pirata(110)).Y*.5f),Hex(TEXT("F3E6CF")));
        }
        // Nombre, línea y aviso.
        float Y=312;
        for(const FString& Line:WrapWords(C.Name,Pirata(158),864)){TextAt(G,E,L+4,Line,Pirata(158),FVector2D(1824,Y),Hex(TEXT("FFF4DE")));Y+=158;}
        Y+=24;
        for(const FString& Line:WrapWords(CastLine(Cast),Barlow(53,500),864)){TextAt(G,E,L+4,Line,Barlow(53,500),FVector2D(1824,Y),Hex(TEXT("E8D6B8")));Y+=69;}
        Y+=38;
        for(const FString& Line:WrapWords(TEXT("El pistolero es tu imagen en la mesa: no cambia las reglas ni las cartas."),Barlow(36,500),864)){TextAt(G,E,L+4,Line,Barlow(36,500),FVector2D(1824,Y),Hex(TEXT("B8A07A")));Y+=49;}
        // Fila de bustos.
        for(int32 I=0;I<5;++I)
        {
            const FBox2D R=SetupRect(I);const bool On=I==Cast,Hover=!On&&MenuFocus==I;
            const FSlateBrush& B=On?BustOnBrush:Hover?BustHoverBrush:BustBrush;
            if(On)for(int32 K=3;K>=1;--K){const FVector2D Grow(K*12.f,K*12.f);FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(R.GetSize()+Grow*2,FSlateLayoutTransform(R.Min-Grow)),&MenuTile,ESlateDrawEffect::None,Hex(TEXT("E8B84A"),.09f));}
            FSlateDrawElement::MakeBox(E,L+5,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            if(PortraitBrushes.IsValidIndex(I)&&PortraitBrushes[I].GetResourceObject())
                FSlateDrawElement::MakeBox(E,L+6,G.ToPaintGeometry(FVector2D(200,200),FSlateLayoutTransform(R.GetCenter()-FVector2D(100,100))),&PortraitBrushes[I],ESlateDrawEffect::None,On||Hover?FLinearColor::White:FLinearColor(.7f,.7f,.7f,1));
        }
        // Panel "Preparar la mesa".
        const FBox2D Panel(FVector2D(2832,264),FVector2D(2832+893,1460));
        FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(Panel.GetSize(),FSlateLayoutTransform(Panel.Min)),&SetupPanelBrush,ESlateDrawEffect::None,Fill(SetupPanelBrush));
        const float PX=2832+62;
        TextAt(G,E,L+5,TEXT("Preparar la mesa"),Pirata(82),FVector2D(PX,326),Hex(TEXT("F3E6CF")));
        TextAt(G,E,L+5,TEXT("RIVALES"),SpacedBarlow(36,700),FVector2D(PX,537),Hex(TEXT("E8B84A")));
        TextAt(G,E,L+5,TEXT("DIFICULTAD DE LOS BOTS"),SpacedBarlow(36,700),FVector2D(PX,765),Hex(TEXT("E8B84A")));
        auto Toggle=[&](int32 Id,const FString& Label,bool On,const FSlateFontInfo& F)
        {
            const FBox2D R=SetupRect(Id);const bool Hover=!On&&MenuFocus==Id;
            const FSlateBrush& B=On?ToggleOnBrush:Hover?ToggleHoverBrush:ToggleOffBrush;
            FSlateDrawElement::MakeBox(E,L+5,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            const FVector2D S=Measure(Label,F);TextAt(G,E,L+6,Label,F,R.GetCenter()-S*.5f,On?Hex(TEXT("1B0D09")):Hex(TEXT("E8D6B8")));
        };
        for(int32 I=0;I<5;++I)Toggle(10+I,FString::FromInt(I+1),BotCount==I+1,Pirata(62));
        const TCHAR* Levels[]={TEXT("Fácil"),TEXT("Normal"),TEXT("Difícil")};
        for(int32 I=0;I<3;++I)Toggle(20+I,Levels[I],BotDifficulty==I,Barlow(48,700));
        const int32 Players=BotCount+1;
        const FString Summary=FString::Printf(TEXT("%d jugadores en la mesa · mano inicial de %d cartas."),Players,Players<=5?5:4);
        const TCHAR* Descriptions[]={TEXT("Rivales relajados: a veces dejan pasar una defensa."),TEXT("Rivales atentos: aprovechan sus defensas y curaciones."),TEXT("Rivales tácticos: priorizan heridos y administran sus cartas.")};
        Y=990;
        for(const FString& Line:WrapWords(Summary,Barlow(41,500),769)){TextAt(G,E,L+5,Line,Barlow(41,500),FVector2D(PX,Y),Hex(TEXT("D9C3A0")));Y+=50;}
        for(const FString& Line:WrapWords(Descriptions[FMath::Clamp(BotDifficulty,0,2)],Barlow(36,500),769)){TextAt(G,E,L+5,Line,Barlow(36,500),FVector2D(PX,Y),Hex(TEXT("A8957A")));Y+=46;}
        DrawPowderButton(G,E,L+5,SetupRect(30),TEXT("Sentarse a la mesa"),MenuFocus==30);
    }
