    // La cadena de cartas en la mesa, como en la ventana de defensa (pedido del usuario, 22/12/2026). Sustituye al recuadro
    // "Acciones pendientes" con texto: sobre un fondo negro, solo las cartas en el orden en que se jugaron y, encima de cada una,
    // la cara de quien la jugó. La última se resuelve primero. Al pasar el ratón se lee su efecto. Copia StackView().
    TArray<FDuelCard> TableRow;
    float TableRowSmall=0; // 1 = encogida y a un lado: la franja derecha la ocupa la ficha de una carta de tu mano
    static constexpr int32 TableRowMax=6;
    static constexpr float TableCardBig=.56f,TableCardTiny=.35f;

    FSlateRoundedBoxBrush TableTickBrush{FLinearColor::White,22.f};
    bool StackShown() const {return bDuel&&!StackView().IsEmpty()&&!HandChoosing()&&!TableAiming()&&!HasActionChoice()&&InspectSlot==INDEX_NONE;}
    FVector2D TableCardSize() const {return FVector2D(DuelCardW,DuelCardH)*FMath::Lerp(TableCardBig,TableCardTiny,DuelSmooth(TableRowSmall));}
    float TableRowScale() const {return TableCardSize().X/(DuelCardW*TableCardBig);} // 1 = tamaño normal
    float TableFaceR() const {return 52.f*TableRowScale();}
    float TableRowStep() const
    {
        const int32 N=TableRow.Num();const float W=TableCardSize().X;
        return N<2?0.f:FMath::Min(W+16*TableRowScale(),(720.f*TableRowScale()-W)/(N-1)); // hasta cuatro sin taparse
    }
    // Cara de cerca: el retrato entero muestra medio cuerpo y a este tamaño no se reconoce a nadie.
    void DrawTableFace(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 P,FVector2D C,float R) const
    {
        if(!Duel.Valid(P))return;
        static const FVector Crop[]={{.71,.41,.24},{.61,.36,.21},{.58,.34,.22},{.62,.27,.20},{.585,.29,.21}}; // centro y medio lado, por personaje
        const int32 Cast=FMath::Clamp(CastOf(P),0,4);const FVector& K=Crop[Cast];
        FaceBrush.SetResourceObject(PortraitFor(Cast,!Duel.Alive(P)).GetResourceObject());
        FaceBrush.SetUVRegion(FBox2f(FVector2f(K.X-K.Z,K.Y-K.Z),FVector2f(K.X+K.Z,K.Y+K.Z)));
        auto Disc=[&](int32 Layer,float Q,const FSlateBrush& B,FLinearColor Tint){FSlateDrawElement::MakeBox(E,Layer,G.ToPaintGeometry(FVector2D(Q,Q)*2,FSlateLayoutTransform(C-FVector2D(Q,Q))),&B,ESlateDrawEffect::None,Tint);};
        Disc(L,R+5,FaceBackBrush,SignalGold());Disc(L+1,R,FaceBackBrush,Hex(TEXT("4A1C12")));Disc(L+2,R,FaceBrush,FLinearColor::White);
    }
    static FSlateBrush RoundBrush(){FSlateBrush B;B.DrawAs=ESlateBrushDrawType::RoundedBox;B.OutlineSettings.RoundingType=ESlateBrushRoundingType::HalfHeightRadius;return B;}
    FSlateBrush FaceBackBrush=RoundBrush();mutable FSlateBrush FaceBrush=RoundBrush();
    // Fondo negro: del ancho del botón; encogido, solo lo que ocupan las cartas.
    FBox2D TableRowBox() const
    {
        if(TableRow.IsEmpty())return FBox2D(FVector2D(0,0),FVector2D(0,0));
        const float K=TableRowScale(),Move=DuelSmooth(TableRowSmall);const FVector2D S=TableCardSize();
        const float Wide=TableRowStep()*(TableRow.Num()-1)+S.X+48*K,W=FMath::Lerp(768.f,Wide,Move),H=S.Y+2*TableFaceR()+74*K;
        const float Right=FMath::Lerp(3744.f,BandLeft-26.f,Move),Bottom=FMath::Lerp(BandBottom-4.f,1212.f,Move);
        return FBox2D(FVector2D(Right-W,Bottom-H),FVector2D(Right,Bottom));
    }
    void TickTableRow(float Delta)
    {
        const auto View=bDuel?StackView():TArray<FStackItem>();
        TableRow.RemoveAll([&](const FDuelCard& C){return !View.ContainsByPredicate([&](const FStackItem& A){return A.Entry.Serial==C.Serial;});});
        for(const auto& A:View)
        {
            FDuelCard* C=TableRow.FindByPredicate([&](const FDuelCard& B){return B.Serial==A.Entry.Serial;});
            if(!C)
            {
                FDuelCard N;N.Serial=A.Entry.Serial;N.Actor=A.Entry.Actor;N.Card=A.Entry.Card;N.Born=AnimationTime;N.Pos=FVector2D(-1,-1);
                N.From=N.Actor==LocalPlayer?FVector2D(1920,1900):SeatCenter(N.Actor);C=&TableRow[TableRow.Add(N)];
            }
            const int32 Now=A.bCut?2:A.bDone?1:0;if(C->State!=Now){C->State=Now;C->Changed=AnimationTime;}
        }
        TableRow.Sort([](const FDuelCard& X,const FDuelCard& Y){return X.Serial<Y.Serial;});
        const bool Small=PreviewCardId()!=INDEX_NONE;
        TableRowSmall=Delta<=0||TableRow.IsEmpty()?float(Small):FMath::FInterpConstantTo(TableRowSmall,Small?1.f:0.f,Delta,5.f);
        const int32 N=TableRow.Num();if(!N)return;
        const FVector2D S=TableCardSize();const float Step=TableRowStep(),Total=S.X+Step*(N-1);const FBox2D Box=TableRowBox();
        const float CX=Box.GetCenter().X,CY=Box.Max.Y-24*TableRowScale()-S.Y*.5f;
        for(int32 I=0;I<N;++I)
        {
            const FVector2D To(CX-Total*.5f+S.X*.5f+Step*I,CY);auto& C=TableRow[I];
            C.Pos=C.Pos.X<0||Delta<=0?To:FMath::Lerp(C.Pos,To,FMath::Clamp(Delta*12.f,0.f,1.f));
        }
    }
    // Índice de la carta bajo el punto (la de encima gana).
    int32 TableCardAt(FVector2D P) const
    {
        if(!StackShown()||DefenseMomentShown()||SpectatorShown()||RevealShown()||DuelViewCovers())return INDEX_NONE;
        const FVector2D H=TableCardSize()*.5f;
        for(int32 I=TableRow.Num()-1;I>=0;--I)if(TableRow[I].Pos.X>0&&FBox2D(TableRow[I].Pos-H,TableRow[I].Pos+H).IsInside(P))return I;
        return INDEX_NONE;
    }
    FString TableCardNote(const FDuelCard& C) const
    {
        const FString By=C.Actor==LocalPlayer?FString(TEXT("La jugaste tú.")):FString::Printf(TEXT("Jugada por %s."),*Who(C.Actor));
        if(C.State==2)return By+TEXT(" Anulada por Outlawed.");
        if(C.State==1)return By+TEXT(" Ya se resolvió.");
        const auto* A=Duel.Stack.FindByPredicate([&](const FHookLocalDuel::FActionEntry& B){return B.Serial==C.Serial;});
        if(A&&C.Card/4==4&&!A->Targets.IsEmpty())
            if(const auto* To=TableRow.FindByPredicate([&](const FDuelCard& B){return B.Serial==A->Targets[0];}))return By+TEXT(" Cancela ")+FHookActionCardInfo::ForId(To->Card).Name+TEXT(".");
        return By+(!Duel.Stack.IsEmpty()&&Duel.Stack.Last().Serial==C.Serial?TEXT(" Se resuelve primero."):TEXT(" Espera a las siguientes."));
    }
    void DrawTableRow(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!StackShown()||TableRow.IsEmpty())return;
        const int32 N=TableRow.Num(),First=FMath::Max(0,N-TableRowMax),Over=TableCardAt(AimMouse);
        const FVector2D S=TableCardSize();const float Size=S.X/DuelCardW,Cover=FMath::Max(0.f,(S.X-TableRowStep())*.5f),R=TableFaceR(),K=TableRowScale();
        const FBox2D Back=TableRowBox();MomentBox(G,E,L,Back,DetailBrush,1.f);
        for(int32 I=First;I<N;++I)
        {
            const auto& C=TableRow[I];const int32 CL=L+1+(I-First)*3;DrawDuelCard(G,E,CL,C,I+1<N?Cover:0.f,1.f,Size,I==Over,false);
            if(AnimationTime-C.Born<.42f)continue; // aún viene volando
            const FVector2D Face(C.Pos.X-(I+1<N?Cover:0.f),C.Pos.Y-S.Y*.5f-R-16*K);DrawTableFace(G,E,CL,C.Actor,Face,R);
            if(C.State!=1)continue;
            // Resuelta: marca turquesa sobre el borde de abajo.
            const FVector2D M(C.Pos.X-(I+1<N?Cover:0.f),C.Pos.Y+S.Y*.5f-26*K);
            FSlateDrawElement::MakeBox(E,CL+2,G.ToPaintGeometry(FVector2D(44,44)*K,FSlateLayoutTransform(M-FVector2D(22,22)*K)),&TableTickBrush,ESlateDrawEffect::None,Hex(TEXT("1F5A66")));
            SignalLines(G,E,CL+2,{M+FVector2D(-10,1)*K,M+FVector2D(-3,9)*K,M+FVector2D(11,-8)*K},Hex(TEXT("A6E4EE")),5*K);
        }
        if(Over==INDEX_NONE)return;
        // Ficha al lado de la cadena y, si apunta a jugadores, una mira amarilla sobre cada uno.
        const auto& C=TableRow[Over];const float Right=Back.Min.X-24;
        const FBox2D Box(FVector2D(Right-800,1310),FVector2D(Right,1884));
        DrawCardDetail(G,E,L+22,C.Card,TableCardNote(C),true,&Box);
        const auto* A=Duel.Stack.FindByPredicate([&](const FHookLocalDuel::FActionEntry& B){return B.Serial==C.Serial;});
        if(A&&C.Card/4!=4)for(int32 Target:A->Targets)if(Duel.Valid(Target)&&Duel.Alive(Target))DrawCrosshair(G,E,L,TargetMarkCenter(Target),TargetMarkRadius(Target),false,1.f);
    }
