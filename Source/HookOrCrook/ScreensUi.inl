    // Rediseño v1, etapa 6: fondos de las pantallas fuera de la mesa, orden de caída y fin de la partida.
    // Solo presentación: lee el estado y el registro del duelo; los botones usan StartDuel y ExitDuel de siempre.
    TArray<TStrongObjectPtr<UTexture2D>> ScreenTextures;
    FSlateBrush MenuBgBrush,SetupBgBrush,VictoryBgBrush,PrimaryBoxBrush,PrimaryHoverBoxBrush;
    void LoadScreenAssets()
    {
        auto Brush=[&](const FString& Path,FSlateBrush& Out)
        {
            UTexture2D* T=LoadObject<UTexture2D>(nullptr,*Path);
            if(T)ScreenTextures.Emplace(T);
            Out=FSlateBrush();Out.SetResourceObject(T);Out.DrawAs=ESlateBrushDrawType::Image;
            if(T)Out.ImageSize=FVector2D(T->GetSizeX(),T->GetSizeY());
        };
        const FString S=TEXT("/Game/HookOrCrook/Textures/Redesign/Screens/");
        Brush(S+TEXT("T_Menu_Bg.T_Menu_Bg"),MenuBgBrush);
        Brush(S+TEXT("T_Setup_Bg.T_Setup_Bg"),SetupBgBrush);
        Brush(S+TEXT("T_Victory_Bg.T_Victory_Bg"),VictoryBgBrush);
        // El botón pólvora en nueve partes, para anchos distintos de 768.
        PrimaryBoxBrush=PrimaryBrush;PrimaryBoxBrush.DrawAs=ESlateBrushDrawType::Box;PrimaryBoxBrush.Margin=FMargin(.06f,.22f,.06f,.3f);
        PrimaryHoverBoxBrush=PrimaryHoverBrush;PrimaryHoverBoxBrush.DrawAs=ESlateBrushDrawType::Box;PrimaryHoverBoxBrush.Margin=PrimaryBoxBrush.Margin;
    }

    // Arte nuevo de una carta en miniatura (explorador de descartes y acciones pendientes): acciones con T_Hand_XX y
    // balas con la cara de la etapa 5 (T_BulletFace_XX lleva 80 px de margen para el brillo). Si falta, el arte antiguo.
    void DrawCardArt(const FGeometry& G,FSlateWindowElementList& E,int32 L,bool bBullet,int32 Type,FVector2D Pos,FVector2D Size) const
    {
        if(bBullet&&BulletFaceBrushes.IsValidIndex(Type)&&BulletFaceBrushes[Type].GetResourceObject())
        {
            const FVector2D Scale(Size.X/768.f,Size.Y/1056.f);
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(928,1216)*Scale,FSlateLayoutTransform(Pos-FVector2D(80,80)*Scale)),&BulletFaceBrushes[Type],ESlateDrawEffect::None,FLinearColor::White);
            return;
        }
        if(!bBullet&&HandBrushes.IsValidIndex(Type)&&HandBrushes[Type].GetResourceObject())
        {FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(Pos)),&HandBrushes[Type],ESlateDrawEffect::None,FLinearColor::White);return;}
        const auto& Old=bBullet?BulletInspectBrushes:ActionInspectBrushes;
        if(Old.IsValidIndex(Type))FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(Pos)),&Old[Type],ESlateDrawEffect::NoGamma,FLinearColor::White);
    }

    // --- Orden de caída (se anota al ver a un jugador pasar de vivo a eliminado) ---
    struct FFall {int32 Player;FString Cause;};
    TArray<FFall> Falls;
    bool FallAlive[6]={true,true,true,true,true,true};
    void ResetFalls(){Falls.Reset();for(bool& A:FallAlive)A=true;}
    FString CastSubject(const FString& Subject) const
    {
        if(Subject==TEXT("Tu personaje"))return CastInfo(FMath::Clamp(LocalCast,0,4)).Name;
        return CastNames(Subject);
    }
    // Qué lo eliminó, buscando hacia atrás en el registro de ese turno. Solo cuentan las fuentes de daño:
    // Purrfect Payback jugado después de la bala, la bala revelada (si no hace daño y hubo Snakebite, Snakebite) o el veneno.
    // Las cartas que no hacen daño (Outlawed, Trick Shot, Switcheroo, Peacemaker Peek…) se saltan: antes la caída
    // se atribuía a la última carta jugada aunque no hubiera causado la herida.
    static bool BulletNameDamages(const FString& Name)
    {
        for(int32 T=0;T<10;++T){const FHookBulletCardInfo& B=FHookBulletCardInfo::ForType(T);if(Name==B.Name)return FString(B.Type).StartsWith(TEXT("Daño"));}
        return true;
    }
    static bool SplitPlayedCard(const FString& Text,FString& Who,FString& Card)
    {
        FString Rest;
        if(!Text.Split(TEXT(" juega "),&Who,&Rest))return false;
        Card=Rest;int32 Cut=INDEX_NONE;
        for(const TCHAR* Sep:{TEXT(" → "),TEXT(" · "),TEXT(" » ")}){const int32 At=Rest.Find(Sep);if(At!=INDEX_NONE&&(Cut==INDEX_NONE||At<Cut))Cut=At;}
        if(Cut!=INDEX_NONE)Card=Rest.Left(Cut);
        Card.RemoveFromEnd(TEXT("."));
        return true;
    }
    FString FallCause() const
    {
        FString Bullet,Snake;bool bBulletDamages=false;
        for(int32 I=Duel.Events.Num()-1;I>=0;--I)
        {
            const FHookMatchEvent& Ev=Duel.Events[I];
            if(Ev.Kind==TEXT("TURNO")||Ev.Kind==TEXT("PARTIDA"))break;
            if(Ev.Kind==TEXT("VENENO")&&Bullet.IsEmpty())return TEXT("Veneno");
            if(Ev.Kind==TEXT("ACCIÓN"))
            {
                FString Who,Card;
                if(!SplitPlayedCard(Ev.Text,Who,Card))continue;
                if(Card==TEXT("Purrfect Payback")&&Bullet.IsEmpty())return FString::Printf(TEXT("%s de %s"),*Card,*CastSubject(Who));
                if(Card==TEXT("Snakebite")&&Snake.IsEmpty())Snake=FString::Printf(TEXT("%s de %s"),*Card,*CastSubject(Who));
                continue;
            }
            if(Ev.Kind==TEXT("BALA")&&Bullet.IsEmpty())
            {
                FString Who,Name;
                if(!Ev.Text.Split(TEXT(" revela "),&Who,&Name))continue;
                Name.RemoveFromEnd(TEXT("."));
                bBulletDamages=BulletNameDamages(Name);
                Bullet=(Name==TEXT("@#$%!")||Who==TEXT("Sleight of Hand"))?Name:FString::Printf(TEXT("%s de %s"),*Name,*CastSubject(Who));
            }
        }
        if(!Bullet.IsEmpty()&&(bBulletDamages||Snake.IsEmpty()))return Bullet;
        if(!Snake.IsEmpty())return Snake;
        return FString::Printf(TEXT("Turno %d"),FMath::Max(1,Duel.Turn));
    }
    void TickFalls()
    {
        if(!bDuel)return;
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            const bool Alive=Duel.Alive(P);
            if(FallAlive[P]&&!Alive)Falls.Add({P,FallCause()});
            FallAlive[P]=Alive;
        }
    }

    // --- Fin de la partida ---
    bool bVictoryLog=false;
    bool VictoryWanted() const {return bDuel&&MenuScreen==0&&Duel.Phase==EHookDuelPhase::Finished&&!bImpactActive&&ImpactAlpha<=0.f;}
    bool VictoryShown() const {return VictoryWanted()&&!bVictoryLog;}
    static FBox2D VictoryButtonRect(int32 Id)
    {
        if(Id==0)return FBox2D(FVector2D(2784,1344),FVector2D(2784+912,1344+187));
        const float Y=1560+(Id-1)*159;
        return FBox2D(FVector2D(2784,Y),FVector2D(2784+912,Y+130));
    }
    int32 VictoryHit(FVector2D P) const {for(int32 Id=0;Id<3;++Id)if(VictoryButtonRect(Id).IsInside(P))return Id;return INDEX_NONE;}
    void VictoryClick(FVector2D P,const FKey& Button)
    {
        if(Button!=EKeys::LeftMouseButton)return;
        switch(VictoryHit(P))
        {
        case 0:StartDuel();break;
        case 1:ExitDuel();break;
        case 2:bVictoryLog=true;bFeedExpanded=true;FeedOffset=0;break;
        default:break;
        }
    }
    void DrawVictoryScreen(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        DrawBackdrop(G,E,L,VictoryBgBrush);
        const bool Draw=!Duel.Valid(Duel.Winner);
        if(!Draw)
        {
            const int32 Cast=CastOf(Duel.Winner);const FHocCast& C=CastInfo(Cast);
            const float FigH=1700.f,CanvasH=FigH/C.FigureFraction,FigW=CanvasH*C.CanvasAspect-CanvasH*(1-C.FigureFraction);
            DrawFigure(G,E,L+1,Cast,1920-FigW*.5f,330,FigH,false,FLinearColor::Transparent,1.f,1.f);
        }
        const FString Kicker=Draw?FString(TEXT("NADIE QUEDA EN PIE")):CastInfo(CastOf(Duel.Winner)).bFeminine?FString(TEXT("LA ÚLTIMA EN PIE")):FString(TEXT("EL ÚLTIMO EN PIE"));
        const FString KickerFull=!Draw&&Duel.Winner==0?Kicker+TEXT(" · TÚ"):Kicker;
        const FSlateFontInfo KF=SpacedBarlow(48,700);FSlateFontInfo KF2=KF;KF2.LetterSpacing=300;const FVector2D KS=Measure(KickerFull,KF2);
        TextAt(G,E,L+4,KickerFull,KF2,FVector2D(1920-KS.X*.5f,86),Hex(TEXT("FFD0A0")));
        const FString Title=Draw?FString(TEXT("Empate")):FString(CastInfo(CastOf(Duel.Winner)).Name);
        float Px=230;FSlateFontInfo TF=Pirata(Px);while(Px>120&&Measure(Title,TF).X>3400){Px-=6;TF=Pirata(Px);}
        GlowText(G,E,L+4,Title,TF,1920,86+KS.Y-10,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),14,Hex(TEXT("FF6A2A")),22,1.f);
        // Orden de caída.
        if(Falls.Num()>0)
        {
            const float RowH=163,PanelH=58+72+34+Falls.Num()*RowH-29+58;
            const FBox2D Panel(FVector2D(144,720),FVector2D(144+912,720+PanelH));
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(Panel.GetSize(),FSlateLayoutTransform(Panel.Min)),&SetupPanelBrush,ESlateDrawEffect::None,Fill(SetupPanelBrush));
            TextAt(G,E,L+5,TEXT("Orden de caída"),Pirata(72),Panel.Min+FVector2D(58,58),Hex(TEXT("F3E6CF")));
            float Y=Panel.Min.Y+58+72+34;
            for(int32 I=0;I<Falls.Num();++I)
            {
                const FFall& F=Falls[I];const int32 Cast=CastOf(F.Player);
                TextAt(G,E,L+5,FString::FromInt(I+1),Pirata(62),FVector2D(Panel.Min.X+58,Y+67-38),Hex(TEXT("B8A07A")));
                const FVector2D BC(Panel.Min.X+58+67+34+67,Y+67);
                if(PortraitBrushes.IsValidIndex(Cast)&&PortraitBrushes[Cast].GetResourceObject())
                    FSlateDrawElement::MakeBox(E,L+5,G.ToPaintGeometry(FVector2D(134,134),FSlateLayoutTransform(BC-FVector2D(67,67))),&PortraitFor(Cast,true),ESlateDrawEffect::None,FLinearColor(.8f,.8f,.8f,1));
                SignalCircle(G,E,L+6,BC,68,Hex(TEXT("6A4A26")),5);
                const float TX=BC.X+67+34;
                FString Name=CastInfo(Cast).Name;if(F.Player==0)Name+=TEXT(" · tú");
                TextAt(G,E,L+5,Name,Pirata(58),FVector2D(TX,Y+10),Hex(TEXT("F3E6CF")));
                const FSlateFontInfo HF=Barlow(38,500);TArray<FString> How=WrapWords(F.Cause,HF,Panel.Max.X-58-TX);
                if(How.Num()>0)TextAt(G,E,L+5,How[0],HF,FVector2D(TX,Y+80),Hex(TEXT("C9B391")));
                Y+=RowH;
            }
        }
        // Botones.
        DrawPowderButton(G,E,L+5,VictoryButtonRect(0),TEXT("Otra ronda"),VictoryButtonRect(0).IsInside(AimMouse));
        const TCHAR* Labels[]={TEXT(""),TEXT("Volver al menú"),TEXT("Ver el registro de la partida")};
        for(int32 Id=1;Id<3;++Id)
        {
            const FBox2D R=VictoryButtonRect(Id);const bool Hover=R.IsInside(AimMouse);const FSlateBrush& B=Hover?MenuSecondaryHoverBrush:MenuSecondaryBrush;
            FSlateDrawElement::MakeBox(E,L+5,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            const FSlateFontInfo F=Barlow(53,600);const FVector2D S=Measure(Labels[Id],F);
            TextAt(G,E,L+6,Labels[Id],F,R.GetCenter()-S*.5f,Hex(TEXT("E8D6B8")));
        }
    }
