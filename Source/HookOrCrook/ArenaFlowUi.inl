
    bool bManualControl=false,bShowHelp=false;
    float AutoAdvanceWait=0,HoverReadTime=0;
    int32 PreviousHover=INDEX_NONE,StackInspectSerial=INDEX_NONE,StackOffset=0;
    // Rediseño v1 (verificación): la pila ocupa la franja derecha bajo las placas (RightBandRect), sin tapar a ningún rival.
    // Panel compacto (pedido del usuario, 15/12/2026): mide lo que muestra, miniaturas pequeñas a la izquierda
    // y el texto de la acción inspeccionada a la derecha. Va pegado abajo, justo encima del botón (pedido del usuario, 16/12/2026).
    static constexpr float StackCellH=112.f,StackCellW=StackCellH*350.f/495.f,StackHeaderH=62.f;
    int32 StackCols() const {return FMath::Min(Duel.Stack.Num()-StackOffset,4)>1?2:1;}
    float StackTextX() const {return RightBandRect().Min.X+24+StackCols()*StackCellW+(StackCols()-1)*12+28;}
    float StackTextW() const {return RightBandRect().Max.X-24-StackTextX();}
    TArray<FString> StackEffectLines(int32 Index) const
    {
        if(!Duel.Stack.IsValidIndex(Index))return {};
        TArray<FString> Lines=WrapWords(FHookActionCardInfo::ForId(Duel.Stack[Index].Card).Effect,Barlow(28,500),StackTextW());if(Lines.Num()>4)Lines.SetNum(4);
        return Lines;
    }
    TArray<FString> StackFootLines() const
    {TArray<FString> Foot=WrapWords(PanelInstruction(),Barlow(30,600),RightBandRect().GetSize().X-48);if(Foot.Num()>2)Foot.SetNum(2);return Foot;}
    FBox2D StackPanelRect() const
    {
        const FBox2D B=RightBandRect();
        const int32 Shown=FMath::Min(Duel.Stack.Num()-StackOffset,4),Rows=Shown>2?2:1;
        const float GridH=Rows*StackCellH+(Rows-1)*12;
        const int32 Index=InspectedStackIndex();
        const bool Cancels=Duel.Stack.IsValidIndex(Index)&&Duel.Stack[Index].Card/4==4;
        const float TextH=30+48+(Cancels?34:0)+40+StackEffectLines(Index).Num()*33;
        const float H=StackHeaderH+FMath::Max(GridH,TextH)+16+StackFootLines().Num()*38+18;
        return FBox2D(FVector2D(B.Min.X,FMath::Max(B.Min.Y,B.Max.Y-H)),B.Max);
    }
    FBox2D StackCellRect(int32 Cell) const
    {
        const FBox2D B=StackPanelRect();
        const FVector2D Q(B.Min.X+24+(Cell%2)*(StackCellW+12),B.Min.Y+StackHeaderH+(Cell/2)*(StackCellH+12));
        return FBox2D(Q,Q+FVector2D(StackCellW,StackCellH));
    }
    bool StackShown() const {return bDuel&&!Duel.Stack.IsEmpty()&&!HandChoosing()&&!HasCardPanel()&&!TableAiming()&&!HasActionChoice()&&PreviewCardId()==INDEX_NONE;}
    // Con la franja derecha ocupada (detalle o pila), el panel de acción no dibuja fase ni instrucción: irían debajo.
    bool RightBandBusy() const {return PreviewCardId()!=INDEX_NONE||StackShown();}
    bool OverStack(FVector2D P) const {return bDuel&&!DefenseMomentShown()&&!SpectatorShown()&&!ImpactShown()&&!RevealShown()&&InspectSlot==INDEX_NONE&&!HasCardPanel()&&!TableAiming()&&!HasActionChoice()&&!Duel.Stack.IsEmpty()&&StackPanelRect().IsInside(P);}
    bool ReadingTable() const {return ImpactHolding()||RevealHolding()||bShowHelp||bPauseMenu||OverFeed(AimMouse)||InspectSlot!=INDEX_NONE||HasCardPanel()||Hovered!=INDEX_NONE||OverStack(AimMouse);}
    void ToggleManual(){bManualControl=!bManualControl;AutoAdvanceWait=0;}
    bool FlowClick(FVector2D P)
    {
        if(bShowHelp){bShowHelp=false;return true;}
        if(bPauseMenu){PauseActivate(PauseAt(P));return true;}
        if(OverPauseButton(P)){SetPause(true);return true;}
        if(InspectSlot!=INDEX_NONE)return false;
        if(OverStack(P))
        {
            for(int32 Cell=0;Cell<4;++Cell)
            {int32 I=Duel.Stack.Num()-1-StackOffset-Cell;if(Duel.Stack.IsValidIndex(I)&&StackCellRect(Cell).ExpandBy(10).IsInside(P))StackInspectSerial=Duel.Stack[I].Serial;}
            return true;
        }
        return false;
    }
    int32 PreviewCardId() const
    {
        if(HasCardPanel())return State.SelectedCard;
        if(!bShowHelp&&!bPauseMenu&&!TableAiming()&&(!HasActionChoice()||HandChoosing())&&InspectSlot==INDEX_NONE&&HoverReadTime>=.25f&&State.Hand.Contains(Hovered))return Hovered;
        return INDEX_NONE;
    }
    void TickAssistance(float Delta)
    {
        HoverReadTime=Hovered==PreviousHover?HoverReadTime+Delta:0;PreviousHover=Hovered;
        // Eliminado y sin nada que decidir: confirmar el resultado del disparo no tiene opciones, así que no se le pide
        // (salvo en avance manual). Solo toca la presentación; la regla de quién confirma sigue en el estado del duelo.
        if(bDuel&&!bManualControl&&!Busy()&&!Duel.Alive(LocalPlayer)&&Duel.Phase==EHookDuelPhase::Result&&IsLocalDecision())
        {AutoAdvanceWait+=Delta;if(AutoAdvanceWait>=.8f){AutoAdvanceWait=0;AdvanceDuel(LocalPlayer);}return;}
        if(!bDuel||Busy()||ReadingTable()||!FHookUiAdvancePolicy::CanAdvance(Duel,LocalPlayer,bManualControl)){AutoAdvanceWait=0;return;}
        AutoAdvanceWait+=Delta;
        if(AutoAdvanceWait>=.8f){AutoAdvanceWait=0;AdvanceDuel(LocalPlayer);}
    }
    void DrawFlowTools(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const auto Gold=SignalGold();
        DrawPauseButton(G,E,L);
        // Etapa 7: con el duelo de espectador abierto, su barra "Sigue solo en N s" reemplaza a este aviso.
        if(AutoAdvanceWait>0&&SpectatorAlpha<=0)
        {
            SignalText(G,E,L+1,TEXT("Sin respuestas · continuando"),FVector2D(3360,2098),30,Gold);
            SignalLines(G,E,L+1,{FVector2D(2976,2136),FVector2D(2976+768*FMath::Clamp(AutoAdvanceWait/.8f,0.f,1.f),2136)},Gold,3);
        }
    }
    void DrawFlowHelp(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!bShowHelp)return;
        // Estilo de las pantallas principales (16/12/2026): mismo panel y título que la pausa; tecla en dorado y qué hace.
        DrawModalFrame(G,E,L,FBox2D(FVector2D(760,280),FVector2D(3080,1900)),.85f);
        GlowText(G,E,L+2,TEXT("Ayuda y controles"),Pirata(120),1920,300,UiCream(),Hex(TEXT("4A0D08")),10,Hex(TEXT("FF6A2A")),16,1.f);
        TextCentered(G,E,L+2,TEXT("Tu turno, a tu ritmo"),Barlow(42,500),FVector2D(1920,520),Hex(TEXT("D9C3A0")));
        struct FRow{const TCHAR* Key;const TCHAR* What;};
        const FRow Rows[]={
            {TEXT("Cursor"),TEXT("Pasa sobre una carta para leerla; clic para seleccionarla.")},
            {TEXT("Enter"),TEXT("Jugar la carta seleccionada o confirmar un objetivo.")},
            {TEXT("Espacio"),TEXT("Continuar cuando no hay una selección pendiente.")},
            {TEXT("1–5"),TEXT("Seleccionar rival.")},
            {TEXT("Esc · clic derecho"),TEXT("Cancelar cuando sea posible.")},
            {TEXT("Acciones pendientes"),TEXT("Clic para inspeccionar; rueda para recorrer la lista.")},
            {TEXT("F"),TEXT("Alternar avance asistido y control manual. Asistido solo avanza si no tienes cartas legales para responder.")},
            {TEXT("L"),TEXT("Mostrar u ocultar el historial (también con su pestaña a la izquierda).")},
            {TEXT("Esc · P"),TEXT("Pausa.")},
            {TEXT("Descartes"),TEXT("Clic o Espacio para marcar; Enter confirma.")}};
        const FSlateFontInfo KeyF=Barlow(36,700),WhatF=Barlow(36,500);
        float Y=620;
        for(const FRow& R:Rows)
        {
            const FVector2D KS=Measure(R.Key,KeyF);TextAt(G,E,L+2,R.Key,KeyF,FVector2D(1500-KS.X,Y),UiGold());
            Y=TextWrapped(G,E,L+2,R.What,WhatF,FVector2D(1560,Y),1400,46,UiBody())+50;
        }
        TextCentered(G,E,L+2,TEXT("Objetivos, descartes, veneno y revelación de balas requieren tu decisión."),Barlow(34,500),FVector2D(1920,1760),Hex(TEXT("D9C3A0")));
        TextCentered(G,E,L+2,TEXT("Cerrar: F1, Esc o clic"),SpacedBarlow(30,700),FVector2D(1920,1840),UiMuted());
    }
    int32 InspectedStackIndex() const
    {
        const int32 I=Duel.Stack.IndexOfByPredicate([&](const FHookLocalDuel::FActionEntry& A){return A.Serial==StackInspectSerial;});
        return I==INDEX_NONE?Duel.Stack.Num()-1:I;
    }
    void DrawPendingStack(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(Duel.Stack.IsEmpty()||HandChoosing()||HasActionChoice()||PreviewCardId()!=INDEX_NONE)return;
        const auto Gold=SignalGold();const int32 Index=InspectedStackIndex();const auto& A=Duel.Stack[Index];
        const FBox2D B=StackPanelRect();const float TX=StackTextX();
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(B.GetSize(),FSlateLayoutTransform(B.Min)),&DetailBrush,ESlateDrawEffect::None,Fill(DetailBrush));
        TextAt(G,E,L+1,FString::Printf(TEXT("ACCIONES PENDIENTES · %d"),Duel.Stack.Num()),SpacedBarlow(28,700),B.Min+FVector2D(24,18),Hex(TEXT("E8B84A")));
        if(Duel.Stack.Num()>1)
        {
            const FString Hint=Duel.Stack.Num()>4?TEXT("Clic: ver · rueda: más"):TEXT("Clic: ver");const FSlateFontInfo HF=Barlow(25,500);
            TextAt(G,E,L+1,Hint,HF,FVector2D(B.Max.X-24-Measure(Hint,HF).X,B.Min.Y+21),Hex(TEXT("A8916E")));
        }
        for(int32 Cell=0;Cell<4;++Cell)
        {
            const int32 I=Duel.Stack.Num()-1-StackOffset-Cell;if(!Duel.Stack.IsValidIndex(I))continue;
            const FBox2D R=StackCellRect(Cell);const auto& Entry=Duel.Stack[I];
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(R.GetSize()+FVector2D(8,8),FSlateLayoutTransform(R.Min-FVector2D(4,4))),&PanelFill,ESlateDrawEffect::None,I==Index?Gold:Hex(TEXT("2A160E")));
            DrawCardArt(G,E,L+2,false,Entry.Card/4,R.Min,R.GetSize());
            // Orden de resolución en una insignia sobre la esquina de la miniatura.
            const FString Order=FString::FromInt(Duel.Stack.Num()-I);const FSlateFontInfo OF=Barlow(24,700);
            FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(FVector2D(34,34),FSlateLayoutTransform(R.Min-FVector2D(8,8))),&CircleBrush,ESlateDrawEffect::None,I==Index?Hex(TEXT("E8B84A")):Hex(TEXT("1B0D09")));
            const FVector2D OS=Measure(Order,OF);
            TextAt(G,E,L+4,Order,OF,R.Min+FVector2D(9,9)-OS*.5f,I==Index?Hex(TEXT("1B0D09")):Hex(TEXT("E8C98A")));
        }
        // Pie: la instrucción del panel de acción (que aquí no se dibuja), a todo el ancho.
        const TArray<FString> Foot=StackFootLines();const float FootTop=B.Max.Y-18-Foot.Num()*38;
        {float FY=FootTop;for(const FString& Row:Foot){TextAt(G,E,L+1,Row,Barlow(30,600),FVector2D(B.Min.X+24,FY),Hex(TEXT("F3E6CF")));FY+=38;}}
        float Y=B.Min.Y+StackHeaderH-4;
        auto Line=[&](const FString& V,const FSlateFontInfo& F,FLinearColor C,float Gap){if(Y+Gap<=FootTop-6)TextAt(G,E,L+1,V,F,FVector2D(TX,Y),C);Y+=Gap;};
        Line(Index==Duel.Stack.Num()-1?TEXT("Se resuelve primero"):TEXT("Espera a las más recientes"),SpacedBarlow(24,700),Hex(TEXT("E8B84A")),30);
        Line(FHookActionCardInfo::ForId(A.Card).Name,Pirata(44),Hex(TEXT("FFF4DE")),48);
        if(A.Card/4==4)
        {
            FString To;for(const auto& Other:Duel.Stack)if(A.Targets.Contains(Other.Serial))To=FString(TEXT("Cancela: "))+FHookActionCardInfo::ForId(Other.Card).Name;
            if(!To.IsEmpty())Line(To,Barlow(28,600),Hex(TEXT("D9C3A0")),34);
        }
        // Quién la jugó y, si va dirigida a jugadores, sus caras en la misma línea (pedido del usuario).
        {
            const FString By=FString::Printf(TEXT("Jugada por %s"),*Who(A.Actor));const FSlateFontInfo BF=Barlow(29,600);
            TArray<int32> Faces;if(A.Card/4!=4)for(int32 Target:A.Targets)if(Duel.Valid(Target))Faces.Add(Target);
            if(Y+40<=FootTop-6)
            {
                TextAt(G,E,L+1,By,BF,FVector2D(TX,Y),Hex(TEXT("E8B84A")));
                if(!Faces.IsEmpty())
                {
                    const float AX=TX+Measure(By,BF).X+14;TextAt(G,E,L+1,TEXT("»"),BF,FVector2D(AX,Y),Hex(TEXT("D9C3A0")));
                    for(int32 K=0;K<Faces.Num()&&K<4;++K)DrawPlayerFace(G,E,L+2,Faces[K],FVector2D(AX+52+K*60,Y+19),22.f);
                }
            }
            Y+=40;
        }
        for(const FString& Row:StackEffectLines(Index))Line(Row,Barlow(28,500),Hex(TEXT("E8D6B8")),33);
        if(OverStack(AimMouse)&&A.Card/4!=4)
            // Mira amarilla (secundaria) sobre cada objetivo de la carta, en vez de una curva (16/12/2026).
            for(int32 Target:A.Targets)if(Duel.Valid(Target)&&Duel.Alive(Target))DrawCrosshair(G,E,L+2,TargetMarkCenter(Target),TargetMarkRadius(Target),false,1.f);
    }
