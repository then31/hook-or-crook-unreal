
    bool bManualControl=false,bShowHelp=false;
    float AutoAdvanceWait=0,HoverReadTime=0;
    int32 PreviousHover=INDEX_NONE,StackInspectSerial=INDEX_NONE,StackOffset=0;
    // Rediseño v1 (verificación): la pila ocupa la franja derecha bajo las placas (RightBandRect), sin tapar a ningún rival.
    FBox2D StackCellRect(int32 Cell) const
    {
        // Cuadrícula de 2 x 2 a la izquierda de la franja; el texto de la acción inspeccionada va a la derecha.
        const FBox2D B=RightBandRect();const float H=FMath::Clamp((B.GetSize().Y-70-14-72)*.5f,90.f,150.f),W=H*350.f/495.f;
        const FVector2D Q(B.Min.X+28+(Cell%2)*(W+14),B.Min.Y+70+(Cell/2)*(H+14));
        return FBox2D(Q,Q+FVector2D(W,H));
    }
    bool StackShown() const {return bDuel&&!Duel.Stack.IsEmpty()&&!HandChoosing()&&!HasCardPanel()&&!TableAiming()&&!HasActionChoice()&&PreviewCardId()==INDEX_NONE;}
    // Con la franja derecha ocupada (detalle o pila), el panel de acción no dibuja fase ni instrucción: irían debajo.
    bool RightBandBusy() const {return PreviewCardId()!=INDEX_NONE||StackShown();}
    bool OverStack(FVector2D P) const {return bDuel&&!DefenseMomentShown()&&!SpectatorShown()&&!ImpactShown()&&InspectSlot==INDEX_NONE&&!HasCardPanel()&&!TableAiming()&&!HasActionChoice()&&!Duel.Stack.IsEmpty()&&RightBandRect().IsInside(P);}
    bool ReadingTable() const {return ImpactHolding()||bShowHelp||bPauseMenu||bFeedExpanded||InspectSlot!=INDEX_NONE||HasCardPanel()||Hovered!=INDEX_NONE||OverStack(AimMouse);}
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
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,FLinearColor(0,0,0,.85f));
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(2200,1350),FSlateLayoutTransform(FVector2D(820,400))),&PanelBox,ESlateDrawEffect::None,FLinearColor(.004f,.006f,.012f,1));
        const TCHAR* Lines[]={TEXT("TU TURNO, A TU RITMO"),TEXT("Pasa el cursor sobre una carta para leerla; haz clic para seleccionarla."),TEXT("Enter: jugar la carta seleccionada o confirmar un objetivo."),TEXT("Espacio: continuar cuando no hay una selección pendiente."),TEXT("1–5: seleccionar rival. Esc / clic derecho: cancelar cuando sea posible."),TEXT("Acciones pendientes: clic para inspeccionar; rueda para recorrer la lista."),TEXT("F: alternar avance asistido / control manual."),TEXT("Asistido solo avanza si no tienes cartas legales para responder."),TEXT("Objetivos, descartes, veneno y revelación de balas requieren tu decisión."),TEXT("Esc / P: pausa. En descartes: clic o Espacio para marcar; Enter confirma."),TEXT("Cerrar: F1, Esc o clic")};
        for(int32 I=0;I<11;++I)SignalText(G,E,L+2,Lines[I],FVector2D(1920,530+I*108),I==0?43:30,I==0||I==10?SignalGold():FLinearColor(.85f,.87f,.9f,1));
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
        const FBox2D B=RightBandRect();const float TX=StackCellRect(1).Max.X+30,TextW=B.Max.X-28-TX;
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(B.GetSize(),FSlateLayoutTransform(B.Min)),&DetailBrush,ESlateDrawEffect::None,Fill(DetailBrush));
        TextAt(G,E,L+1,FString::Printf(TEXT("ACCIONES PENDIENTES · %d"),Duel.Stack.Num()),SpacedBarlow(30,700),B.Min+FVector2D(28,20),Hex(TEXT("E8B84A")));
        {
            const FString Hint=TEXT("Clic: inspeccionar · rueda: ver más");const FSlateFontInfo HF=Barlow(26,500);
            TextAt(G,E,L+1,Hint,HF,FVector2D(B.Max.X-28-Measure(Hint,HF).X,B.Min.Y+24),Hex(TEXT("A8916E")));
        }
        for(int32 Cell=0;Cell<4;++Cell)
        {
            const int32 I=Duel.Stack.Num()-1-StackOffset-Cell;if(!Duel.Stack.IsValidIndex(I))continue;
            const FBox2D R=StackCellRect(Cell);const auto& Entry=Duel.Stack[I];
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(R.GetSize()+FVector2D(10,10),FSlateLayoutTransform(R.Min-FVector2D(5,5))),&PanelFill,ESlateDrawEffect::None,I==Index?Gold:Hex(TEXT("2A160E")));
            DrawCardArt(G,E,L+2,false,Entry.Card/4,R.Min,R.GetSize());
            // Orden de resolución en una insignia sobre la esquina de la miniatura.
            const FString Order=FString::FromInt(Duel.Stack.Num()-I);const FSlateFontInfo OF=Barlow(26,700);
            FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(FVector2D(38,38),FSlateLayoutTransform(R.Min-FVector2D(9,9))),&CircleBrush,ESlateDrawEffect::None,I==Index?Hex(TEXT("E8B84A")):Hex(TEXT("1B0D09")));
            const FVector2D OS=Measure(Order,OF);
            TextAt(G,E,L+4,Order,OF,R.Min+FVector2D(10,10)-OS*.5f,I==Index?Hex(TEXT("1B0D09")):Hex(TEXT("E8C98A")));
        }
        // Pie: la instrucción del panel de acción (que aquí no se dibuja), a todo el ancho de la franja.
        const FSlateFontInfo FootFont=Barlow(32,600);TArray<FString> Foot=WrapWords(PanelInstruction(),FootFont,B.GetSize().X-56);if(Foot.Num()>2)Foot.SetNum(2);
        const float FootTop=B.Max.Y-22-Foot.Num()*40;
        {float FY=FootTop;for(const FString& Row:Foot){TextAt(G,E,L+1,Row,FootFont,FVector2D(B.Min.X+28,FY),Hex(TEXT("F3E6CF")));FY+=40;}}
        float Y=B.Min.Y+70;
        auto Line=[&](const FString& V,const FSlateFontInfo& F,FLinearColor C,float Gap){if(Y+Gap<=FootTop-10)TextAt(G,E,L+1,V,F,FVector2D(TX,Y),C);Y+=Gap;};
        Line(Index==Duel.Stack.Num()-1?TEXT("Se resuelve primero"):TEXT("Espera a las acciones más recientes"),SpacedBarlow(26,700),Hex(TEXT("E8B84A")),36);
        Line(FHookActionCardInfo::ForId(A.Card).Name,Pirata(46),Hex(TEXT("FFF4DE")),52);
        Line(FString::Printf(TEXT("Jugada por %s"),*Who(A.Actor)),Barlow(30,600),Hex(TEXT("E8B84A")),38);
        FString To;
        if(A.Card/4==4)
        {
            for(const auto& Other:Duel.Stack)if(A.Targets.Contains(Other.Serial))To=FString(TEXT("Cancela: "))+FHookActionCardInfo::ForId(Other.Card).Name;
        }
        else for(int32 Target:A.Targets)if(Duel.Valid(Target))To+=(To.IsEmpty()?TEXT("Objetivos: "):TEXT(", "))+Who(Target);
        if(To.IsEmpty())To=TEXT("Sin objetivo individual seleccionado");
        // Si va dirigida a jugadores, sus caras junto al texto (pedido del usuario).
        TArray<int32> Faces;if(A.Card/4!=4)for(int32 Target:A.Targets)if(Duel.Valid(Target))Faces.Add(Target);
        if(!Faces.IsEmpty()&&Y+48<=FootTop-10)
        {
            const FString Label=TEXT("Objetivo:");TextAt(G,E,L+1,Label,Barlow(28,500),FVector2D(TX,Y+8),Hex(TEXT("D9C3A0")));
            const float FX=TX+Measure(Label,Barlow(28,500)).X+52;
            for(int32 K=0;K<Faces.Num()&&K<4;++K)DrawPlayerFace(G,E,L+2,Faces[K],FVector2D(FX+K*68,Y+26),26.f);
            Y+=58;
        }
        Line(To,Barlow(28,500),Hex(TEXT("D9C3A0")),36);
        Y+=4;
        for(const FString& Row:WrapWords(FHookActionCardInfo::ForId(A.Card).Effect,Barlow(28,500),TextW))Line(Row,Barlow(28,500),Hex(TEXT("E8D6B8")),34);
        if(OverStack(AimMouse)&&A.Card/4!=4)
            for(int32 Target:A.Targets)if(Duel.Valid(Target))DrawAimCurve(G,E,L+2,FVector2D(B.Min.X,B.GetCenter().Y),AimAnchor(Target)+(Target==0?FVector2D(140,-20):FVector2D(0,150)),Gold);
    }
