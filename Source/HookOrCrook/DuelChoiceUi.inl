    int32 ChoicePage=0,ChoiceSelected=INDEX_NONE;
    bool HasActionChoice() const {return bDuel&&Duel.Phase==EHookDuelPhase::ActionChoice&&Duel.ChoiceActor==LocalPlayer&&!DuelPicking();}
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
        const int32 Id=ChoiceCardId(Value);if(Id==INDEX_NONE)return FString();
        // Al cancelar, decir de quién es cada acción: con dos cartas iguales en la pila no se sabría cuál es cuál.
        if(Duel.Choice==FHookLocalDuel::EChoice::CancelAction)for(const auto& A:Duel.Stack)if(A.Serial==Value)
            return FString::Printf(TEXT("%s · de %s"),FHookActionCardInfo::ForId(Id).Name,A.Actor==LocalPlayer?TEXT("ti"):*Who(A.Actor));
        return FString(FHookActionCardInfo::ForId(Id).Name);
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
    void DrawActionChoice(const FGeometry& Screen,FSlateWindowElementList& E,int32 L) const
    {
        // Estilo de las pantallas principales (16/12/2026): panel del saloon, Pirata/Barlow, botón pólvora y secundarios.
        // Las zonas de clic (ActionChoiceClick) van en las medidas de la ventana: ver ModalPoint.
        const FLinearColor Gold=UiGold();
        DrawModalFrame(Screen,E,L,ModalBox());
        const FGeometry G=ModalGeometry(Screen);const FVector2D Mouse=ModalPoint(AimMouse);
        FString CardName,Instruction;
        if(Duel.ChoiceTitle.Split(TEXT(" · "),&CardName,&Instruction))
        {
            TextAt(G,E,L+3,UpperEs(CardName),SpacedBarlow(32,700),FVector2D(640,236),Gold);
            Instruction=UpperEs(Instruction.Left(1))+Instruction.Mid(1);
        }
        else Instruction=Duel.ChoiceTitle;
        TextWrapped(G,E,L+3,Instruction,Pirata(84),FVector2D(640,282),2200,92,UiCream());
        TextAt(G,E,L+3,ChoiceIsPlayer()?TEXT("Selecciona un jugador y confirma"):TEXT("Selecciona para ver los detalles · confirma para elegir"),Barlow(36,500),FVector2D(640,404),UiMuted());
        if(Duel.CanCancelChoice()){const FBox2D C(FVector2D(2930,236),FVector2D(3220,330));DrawSecondaryButton(G,E,L+2,C,TEXT("Cancelar · Esc"),C.IsInside(Mouse),38.f);}
        const bool Bullet=Duel.Choice==FHookLocalDuel::EChoice::PeekBullet;
        for(int32 Cell=0;Cell<8;++Cell)
        {
            const int32 Index=ChoicePage*8+Cell;if(!Duel.ChoiceOptions.IsValidIndex(Index))break;
            const int32 Value=Duel.ChoiceOptions[Index];const FVector2D Q(640+(Cell%4)*390,500+(Cell/4)*570);
            const FBox2D Tile(Q,Q+FVector2D(360,535));const bool Picked=Value==ChoiceSelected,Over=Tile.IsInside(Mouse);
            const FSlateBrush& TB=Picked||Over?MenuSecondaryHoverBrush:MenuSecondaryBrush;
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(Tile.GetSize(),FSlateLayoutTransform(Q)),&TB,ESlateDrawEffect::None,Picked?Hex(TEXT("3A2210")):Fill(TB));
            if(ChoiceIsPoison())SignalIcon(G,E,L+3,Q+FVector2D(180,210),Value==0?3:4,Gold,65);
            else if(ChoiceIsPlayer())DrawPlayerFace(G,E,L+3,Value,Q+FVector2D(180,200),140.f);
            else{const int32 Id=ChoiceCardId(Value),Type=Bullet?FHookBulletDeckState::TypeOf(Id):Id/4;if(Type>=0)DrawCardArt(G,E,L+3,Bullet,Type,Q+FVector2D(50,30),FVector2D(260,358));}
            TextWrapped(G,E,L+3,ChoiceLabel(Value),Barlow(32,600),Q+FVector2D(20,412),320,38,Picked?UiCream():UiBody(),true);
            if(ChoiceIsPlayer())TextCentered(G,E,L+3,FString::Printf(TEXT("%d heridas · %d cartas"),Duel.Wounds[Value],Duel.Hands[Value].Num()),Barlow(28,500),Q+FVector2D(180,500),UiMuted());
        }
        // Columna de detalle, separada por un filo de latón.
        FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(3,1180),FSlateLayoutTransform(FVector2D(2300,500))),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Hex(TEXT("6A4A26")));
        if(ChoiceSelected!=INDEX_NONE)
        {
            float Y=TextWrapped(G,E,L+3,ChoiceLabel(ChoiceSelected),Pirata(72),FVector2D(2390,500),800,78,UiCream());
            if(ChoiceIsPoison())
                TextWrapped(G,E,L+3,ChoiceSelected==0?TEXT("No robas carta este turno y no recibes daño por veneno. Continúas el turno y conservas el estado de veneno."):FString::Printf(TEXT("Robas una carta y recibes una herida inevitable. Quedarías con %d de 4 heridas; al llegar a 4 quedas eliminado. Si sobrevives, continúas el turno."),Duel.Wounds[LocalPlayer]+1),Barlow(40,500),FVector2D(2390,FMath::Max(Y+40,760.f)),800,52,UiBody());
            else if(ChoiceIsPlayer())
            {
                DrawPlayerFace(G,E,L+2,ChoiceSelected,FVector2D(2760,980),230.f);
                TextAt(G,E,L+3,FString::Printf(TEXT("Heridas: %d de 4"),Duel.Wounds[ChoiceSelected]),Barlow(42,600),FVector2D(2420,1310),UiBody());
                TextAt(G,E,L+3,FString::Printf(TEXT("Cartas en mano: %d"),Duel.Hands[ChoiceSelected].Num()),Barlow(42,600),FVector2D(2420,1380),UiBody());
                TextWrapped(G,E,L+3,Duel.States(ChoiceSelected),Barlow(38,600),FVector2D(2420,1470),760,48,Gold);
            }
            else
            {
                const int32 Id=ChoiceCardId(ChoiceSelected),Type=Bullet?FHookBulletDeckState::TypeOf(Id):Id/4;
                if(Type>=0)DrawCardArt(G,E,L+2,Bullet,Type,FVector2D(2580,740),FVector2D(350,481));
                TextWrapped(G,E,L+3,Bullet?FString(FHookBulletCardInfo::ForType(Type).Effect):FString(FHookActionCardInfo::ForId(Id).Effect),Barlow(38,500),FVector2D(2390,1290),800,50,UiBody());
            }
        }
        else TextWrapped(G,E,L+3,TEXT("Elige una opción para ver su información."),Barlow(40,500),FVector2D(2390,790),800,52,UiMuted());
        const bool Enabled=!Busy()&&(ChoiceSelected!=INDEX_NONE||Duel.Choice==FHookLocalDuel::EChoice::ViewHand);
        const FBox2D Confirm(FVector2D(2420,1740),FVector2D(3100,1870));
        DrawPowderButton(G,E,L+2,Confirm,Duel.Choice==FHookLocalDuel::EChoice::ViewHand?TEXT("Terminar de revisar"):TEXT("Confirmar"),Enabled&&Confirm.IsInside(Mouse),Enabled?1.f:.4f,64.f);
        if(Duel.ChoiceOptional){const FBox2D R(FVector2D(1570,1740),FVector2D(2260,1870));DrawSecondaryButton(G,E,L+2,R,TEXT("Continuar sin elegir más"),R.IsInside(Mouse),40.f);}
        if(ChoiceMaxPage()>0)
        {
            const FBox2D Prev(FVector2D(700,1740),FVector2D(1050,1870)),Next(FVector2D(1120,1740),FVector2D(1470,1870));
            DrawSecondaryButton(G,E,L+2,Prev,TEXT("Anterior"),Prev.IsInside(Mouse),40.f,ChoicePage>0);
            DrawSecondaryButton(G,E,L+2,Next,TEXT("Siguiente"),Next.IsInside(Mouse),40.f,ChoicePage<ChoiceMaxPage());
        }
        TextAt(G,E,L+3,FString::Printf(TEXT("Página %d de %d"),ChoicePage+1,ChoiceMaxPage()+1),Barlow(30,500),FVector2D(640,1900),UiMuted());
    }
