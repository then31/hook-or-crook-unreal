    int32 ChoicePage=0,ChoiceSelected=INDEX_NONE;
    bool HasActionChoice() const {return bDuel&&Duel.Phase==EHookDuelPhase::ActionChoice&&Duel.ChoiceActor==LocalPlayer;}
    int32 ChoiceMaxPage() const {return FMath::Max(0,(Duel.ChoiceOptions.Num()-1)/8);}
    bool ChoiceIsPoison() const {return Duel.Choice==FHookLocalDuel::EChoice::PoisonDraw;}
    bool ChoiceIsPlayer() const {return Duel.Choice==FHookLocalDuel::EChoice::Target||Duel.Choice==FHookLocalDuel::EChoice::SecondTarget;}
    int32 ChoiceCardId(int32 Value) const
    {
        if(Duel.Choice==FHookLocalDuel::EChoice::CancelAction)
        {for(const auto& A:Duel.Stack)if(A.Serial==Value)return A.Card;return INDEX_NONE;}
        return Value;
    }
    FString ChoiceLabel(int32 Value) const
    {
        if(ChoiceIsPoison())return Value==0?TEXT("Omitir robo · sin daño"):TEXT("Robar 1 · recibir 1 herida");
        if(ChoiceIsPlayer())return Who(Value);
        if(Duel.Choice==FHookLocalDuel::EChoice::PeekBullet)return FHookBulletCardInfo::ForType(FHookBulletDeckState::TypeOf(Value)).Name;
        const int32 Id=ChoiceCardId(Value);return Id==INDEX_NONE?FString():FString(FHookActionCardInfo::ForId(Id).Name);
    }
    void ConfirmActionChoice()
    {
        if(Busy()||!HasActionChoice())return;
        if(Duel.Choice==FHookLocalDuel::EChoice::ViewHand){if(Duel.ChooseAction(LocalPlayer,INDEX_NONE))SyncDuel();return;}
        if(ChoiceSelected!=INDEX_NONE&&Duel.ChooseAction(LocalPlayer,ChoiceSelected))SyncDuel();
    }
    void ActionChoiceClick(FVector2D P,FKey Button)
    {
        if(Busy())return;
        if(Button==EKeys::RightMouseButton){if(Duel.CancelChoice(LocalPlayer))SyncDuel();return;}
        if(Button!=EKeys::LeftMouseButton)return;
        if(P.Y>=1740&&P.Y<=1870)
        {
            if(P.X>=2420&&P.X<=3100){ConfirmActionChoice();return;}
            if(P.X>=1570&&P.X<=2260&&Duel.ChoiceOptional){if(Duel.ChooseAction(LocalPlayer,INDEX_NONE))SyncDuel();return;}
            if(P.X>=700&&P.X<=1050){ChoicePage=FMath::Max(0,ChoicePage-1);return;}
            if(P.X>=1120&&P.X<=1470){ChoicePage=FMath::Min(ChoiceMaxPage(),ChoicePage+1);return;}
        }
        if(P.X>=2910&&P.Y>=210&&P.Y<=380&&Duel.CanCancelChoice()){if(Duel.CancelChoice(LocalPlayer))SyncDuel();return;}
        for(int32 Cell=0;Cell<8;++Cell)
        {
            const int32 Index=ChoicePage*8+Cell;if(!Duel.ChoiceOptions.IsValidIndex(Index))break;
            const FVector2D Q(640+(Cell%4)*390,500+(Cell/4)*570);
            if(P.X>=Q.X&&P.X<=Q.X+360&&P.Y>=Q.Y&&P.Y<=Q.Y+535){ChoiceSelected=Duel.ChoiceOptions[Index];return;}
        }
    }
    void DrawActionChoice(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");const auto Gold=FLinearColor(1,.7f,.2f,1);
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(0,0,0,.9f));
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(2800,1800),FSlateLayoutTransform(FVector2D(520,180))),&ModalBorder,ESlateDrawEffect::None,FLinearColor(.004f,.006f,.01f,1));
        auto Text=[&](const FString& V,FVector2D P,int32 Size,FLinearColor Color)
        {auto Font=FCoreStyle::GetDefaultFontStyle("Regular",Size);FSlateDrawElement::MakeText(E,L+3,G.ToPaintGeometry(FVector2D(2500,70),FSlateLayoutTransform(P)),V,Font,ESlateDrawEffect::None,Color);};
        auto Wrapped=[&](const FString& V,FVector2D P,float Width,int32 Size,FLinearColor Color)
        {
            const auto Font=FCoreStyle::GetDefaultFontStyle("Regular",Size);TArray<FString> Words;V.ParseIntoArrayWS(Words);FString Line;
            for(const auto& Word:Words){auto Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;if(!Line.IsEmpty()&&FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Next,Font).X>Width){Text(Line,P,Size,Color);P.Y+=Size*1.6f;Line=Word;}else Line=Next;}if(!Line.IsEmpty())Text(Line,P,Size,Color);
        };
        Wrapped(Duel.ChoiceTitle,FVector2D(640,265),2210,39,Gold);
        Text(ChoiceIsPlayer()?TEXT("Selecciona un jugador y confirma"):TEXT("Selecciona para ver los detalles · confirma para elegir"),FVector2D(640,400),29,FLinearColor(.7f,.73f,.77f,1));
        if(Duel.CanCancelChoice())Text(TEXT("Cancelar [Esc]"),FVector2D(2940,280),27,FLinearColor::White);
        const bool Bullet=Duel.Choice==FHookLocalDuel::EChoice::PeekBullet;
        const auto& Brushes=Bullet?BulletInspectBrushes:ActionInspectBrushes;
        for(int32 Cell=0;Cell<8;++Cell)
        {
            const int32 Index=ChoicePage*8+Cell;if(!Duel.ChoiceOptions.IsValidIndex(Index))break;
            const int32 Value=Duel.ChoiceOptions[Index];const FVector2D Q(640+(Cell%4)*390,500+(Cell/4)*570);
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(360,535),FSlateLayoutTransform(Q)),&GridTile,ESlateDrawEffect::None,Value==ChoiceSelected?FLinearColor(.25f,.16f,.04f,1):FLinearColor(.012f,.018f,.026f,1));
            if(ChoiceIsPoison())
            {SignalIcon(G,E,L+3,Q+FVector2D(180,210),Value==0?3:4,Gold,65);}
            else if(ChoiceIsPlayer())
            {
                if(Value>0&&!BotPortraitBrushes.IsEmpty())FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(FVector2D(280,280),FSlateLayoutTransform(Q+FVector2D(40,60))),&BotPortraitBrushes[(Value-1)%BotPortraitBrushes.Num()],ESlateDrawEffect::NoGamma,FLinearColor::White);
                else Text(TEXT("TÚ"),Q+FVector2D(115,170),58,Gold);
                Text(FString::Printf(TEXT("%d heridas · %d cartas"),Duel.Wounds[Value],Duel.Hands[Value].Num()),Q+FVector2D(25,385),25,FLinearColor::White);
            }
            else
            {
                const int32 Id=ChoiceCardId(Value),Type=Bullet?FHookBulletDeckState::TypeOf(Id):Id/4;
                if(Brushes.IsValidIndex(Type))FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(FVector2D(260,371),FSlateLayoutTransform(Q+FVector2D(50,24))),&Brushes[Type],ESlateDrawEffect::NoGamma,FLinearColor::White);
            }
            Wrapped(ChoiceLabel(Value),Q+FVector2D(20,432),320,26,FLinearColor::White);
        }
        if(ChoiceSelected!=INDEX_NONE)
        {
            Wrapped(ChoiceLabel(ChoiceSelected),FVector2D(2390,510),760,42,Gold);
            if(ChoiceIsPoison())
                Wrapped(ChoiceSelected==0?TEXT("No robas carta este turno y no recibes daño por veneno. Continúas el turno y conservas el estado de veneno."):FString::Printf(TEXT("Robas una carta y recibes una herida inevitable. Quedarías con %d de 4 heridas; al llegar a 4 quedas eliminado. Si sobrevives, continúas el turno."),Duel.Wounds[LocalPlayer]+1),FVector2D(2390,790),760,35,FLinearColor::White);
            else if(ChoiceIsPlayer())
            {
                if(ChoiceSelected>0&&!BotPortraitBrushes.IsEmpty())FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(500,500),FSlateLayoutTransform(FVector2D(2510,730))),&BotPortraitBrushes[(ChoiceSelected-1)%BotPortraitBrushes.Num()],ESlateDrawEffect::NoGamma,FLinearColor::White);
                Text(FString::Printf(TEXT("Heridas: %d de 4"),Duel.Wounds[ChoiceSelected]),FVector2D(2420,1310),35,FLinearColor::White);
                Text(FString::Printf(TEXT("Cartas en mano: %d"),Duel.Hands[ChoiceSelected].Num()),FVector2D(2420,1390),35,FLinearColor::White);
                Wrapped(Duel.States(ChoiceSelected),FVector2D(2420,1490),760,32,Gold);
            }
            else
            {
                const int32 Id=ChoiceCardId(ChoiceSelected),Type=Bullet?FHookBulletDeckState::TypeOf(Id):Id/4;
                if(Brushes.IsValidIndex(Type))FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(350,500),FSlateLayoutTransform(FVector2D(2580,730))),&Brushes[Type],ESlateDrawEffect::NoGamma,FLinearColor::White);
                Wrapped(Bullet?FString(FHookBulletCardInfo::ForType(Type).Effect):FString(FHookActionCardInfo::ForId(Id).Effect),FVector2D(2390,1290),760,29,FLinearColor(.88f,.9f,.94f,1));
            }
        }
        else Wrapped(TEXT("Elige una opción para ver su información."),FVector2D(2420,790),650,36,FLinearColor(.6f,.63f,.68f,1));
        const bool Enabled=!Busy()&&(ChoiceSelected!=INDEX_NONE||Duel.Choice==FHookLocalDuel::EChoice::ViewHand);
        FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(680,130),FSlateLayoutTransform(FVector2D(2420,1740))),&PanelFill,ESlateDrawEffect::None,Enabled?Gold:FLinearColor(.12f,.12f,.13f,1));
        Text(Duel.Choice==FHookLocalDuel::EChoice::ViewHand?TEXT("Terminar de revisar"):TEXT("Confirmar selección"),FVector2D(2510,1780),35,Enabled?FLinearColor::Black:FLinearColor(.5f,.5f,.5f,1));
        if(Duel.ChoiceOptional)Text(TEXT("Continuar sin elegir más"),FVector2D(1590,1780),30,Gold);
        if(ChoiceMaxPage()>0){Text(TEXT("Anterior"),FVector2D(740,1780),30,Gold);Text(TEXT("Siguiente"),FVector2D(1150,1780),30,Gold);}
        Text(FString::Printf(TEXT("Página %d de %d"),ChoicePage+1,ChoiceMaxPage()+1),FVector2D(640,1910),26,FLinearColor(.6f,.63f,.68f,1));
    }
