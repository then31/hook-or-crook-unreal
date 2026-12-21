    // Rediseño v1, etapa 7: duelo como espectador (cualquier bala cuyo objetivo no seas tú).
    // Solo presentación: lee el estado del duelo y llama a las mismas acciones de siempre (pasar, jugar una carta).
    // 0: "Siempre" (por defecto), 1: "Solo cuando me afecta", 2: "Rápida". Se guarda en GameUserSettings.
    int32 DuelCamera=0;
    float SpectatorAlpha=0,SpectatorHold=0,SpectatorFigureAge=10;
    bool bSpectatorResponding=false;
    int32 SpectatorDefender=INDEX_NONE,SpectatorAttacker=INDEX_NONE,SpectatorKey=INDEX_NONE,SpectatorBeatKey=INDEX_NONE,SpectatorShotTurn=-1;
    int32 SpectatorStartWounds[6]={},SpectatorLastDefense[6]={-1,-1,-1,-1,-1,-1};
    TArray<int32> SpectatorOrder;
    TMap<int32,FString> SpectatorResults;

    // --- Opción "Cámara de duelo" ---
    static const TCHAR* DuelCameraLabel(int32 V)
    {
        static const TCHAR* Labels[]={TEXT("Siempre"),TEXT("Solo cuando me afecta"),TEXT("Rápida")};
        return Labels[FMath::Clamp(V,0,2)];
    }
    static const TCHAR* DuelCameraNote(int32 V)
    {
        static const TCHAR* Notes[]={
            TEXT("Cada bala tiene su escena y todos los disparos se ven en el duelo a pantalla completa."),
            TEXT("Solo la escena de la bala y la ventana de defensa cuando la bala te apunta a ti."),
            TEXT("La escena de cada bala y el duelo de espectador duran la mitad.")};
        return Notes[FMath::Clamp(V,0,2)];
    }
    void LoadDuelCamera()
    {
        int32 V=0;
        if(GConfig&&GConfig->GetInt(TEXT("HookOrCrook.Options"),TEXT("DuelCamera"),V,GGameUserSettingsIni))DuelCamera=FMath::Clamp(V,0,2);
    }
    void SetDuelCamera(int32 V,bool bSave=true)
    {
        DuelCamera=FMath::Clamp(V,0,2);
        if(bSave&&GConfig){GConfig->SetInt(TEXT("HookOrCrook.Options"),TEXT("DuelCamera"),DuelCamera,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
    }

    // --- Estado ---
    // Fases de la defensa de una bala (también la ronda de Outlawed abierta durante esa defensa).
    bool InDefenseFlow() const
    {
        if(!bDuel||!Duel.Valid(Duel.Target))return false;
        const EHookDuelPhase P=Duel.Phase;
        if(P==EHookDuelPhase::AwaitDefense||P==EHookDuelPhase::Defense||P==EHookDuelPhase::Retaliation||P==EHookDuelPhase::BiteTarget)return true;
        EHookDuelPhase W=P==EHookDuelPhase::ActionChoice?Duel.ChoiceReturn:P;
        if(W==EHookDuelPhase::Response)W=Duel.WindowPhase;
        return (P==EHookDuelPhase::Response||P==EHookDuelPhase::ActionChoice)&&(W==EHookDuelPhase::Defense||W==EHookDuelPhase::AwaitDefense);
    }
    bool SpectatorPhase() const {return bDuel&&MenuScreen==0&&InDefenseFlow()&&Duel.Target!=LocalPlayer;}
    bool SpectatorWanted() const
    {
        return DuelCamera!=1&&!bSpectatorResponding&&SpectatorPhase()&&!TableAiming()&&!HandChoosing()&&!HasActionChoice()
            &&InspectSlot==INDEX_NONE&&!bImpactActive&&Controller.IsValid()&&!Controller->IsBulletRevealing()&&!RevealHolding();
    }
    // Entre dos objetivos de la misma bala el duelo no se cierra: un instante sin fase de defensa no lo baja.
    bool SpectatorKeep() const
    {return SpectatorWanted()||(SpectatorHold>0&&bDuel&&MenuScreen==0&&DuelCamera!=1&&!bSpectatorResponding&&!IsLocalDecision()&&!bImpactActive&&Duel.Phase!=EHookDuelPhase::Finished);}
    bool SpectatorShown() const {return SpectatorAlpha>.5f&&SpectatorKeep();}
    float SpectatorBeat() const {return DuelCamera==2?1.1f:2.2f;}
    void ResetSpectatorShot()
    {
        SpectatorOrder.Reset();SpectatorResults.Reset();SpectatorKey=INDEX_NONE;SpectatorDefender=INDEX_NONE;
        // Sin esto, el primer disparo de otra partida con la misma clave (objetivo y efecto) no recibía la pausa de lectura.
        SpectatorBeatKey=INDEX_NONE;
        for(int32 P=0;P<6;++P)SpectatorLastDefense[P]=-1;
    }
    // Al cambiar de objetivo, anota cómo terminó el anterior (−1, bloqueó, esquivó, desvió).
    void CloseSpectatorTarget(int32 P)
    {
        if(!Duel.Valid(P))return;
        const int32 Delta=Duel.Wounds[P]-SpectatorStartWounds[P];const int32 Card=SpectatorLastDefense[P];
        if(Delta>0)SpectatorResults.Add(P,FString::Printf(TEXT("−%d"),Delta));
        else if(Card==9||Card==15)SpectatorResults.Add(P,TEXT("desvió"));
        else if(Duel.BulletRecipients.Contains(P))SpectatorResults.Add(P,Card==14?TEXT("bloqueó"):Card==5?TEXT("esquivó"):TEXT("sin daño"));
    }
    void TickSpectator(float Delta)
    {
        if(!bDuel){SpectatorAlpha=0;SpectatorHold=0;bSpectatorResponding=false;return;}
        // "Responder" abre la mesa; el duelo vuelve cuando tu carta deja de ser tu decisión.
        if(bSpectatorResponding&&(!IsLocalDecision()||!SpectatorPhase()))bSpectatorResponding=false;
        if(Duel.Phase==EHookDuelPhase::Revealing||Duel.Turn!=SpectatorShotTurn){ResetSpectatorShot();SpectatorShotTurn=Duel.Turn;}
        const int32 Key=InDefenseFlow()?Duel.Target*100000+Duel.EffectSerial:INDEX_NONE;
        if(Key!=SpectatorKey)
        {
            const bool NewTarget=Key==INDEX_NONE||Duel.Target!=SpectatorDefender;
            if(NewTarget&&Duel.Valid(SpectatorDefender))CloseSpectatorTarget(SpectatorDefender);
            SpectatorKey=Key;
            if(Key!=INDEX_NONE&&NewTarget)
            {
                SpectatorDefender=Duel.Target;SpectatorStartWounds[Duel.Target]=Duel.Wounds[Duel.Target];SpectatorLastDefense[Duel.Target]=-1;
                SpectatorOrder.Remove(Duel.Target);SpectatorOrder.Add(Duel.Target);SpectatorResults.Remove(Duel.Target);SpectatorFigureAge=0;
            }
            if(Key==INDEX_NONE)SpectatorDefender=INDEX_NONE;
        }
        if(Key!=INDEX_NONE)SpectatorAttacker=Duel.bSnakeDamage?INDEX_NONE:Duel.EffectSender();
        // La carta de defensa que jugó el defensor (para el resultado de la fila de objetivos).
        for(const auto& A:Duel.Stack)if(Duel.Valid(A.Actor)&&A.Actor==Duel.Target){const int32 T=A.Card/4;if(T==5||T==9||T==14||T==15)SpectatorLastDefense[A.Actor]=T;}
        const bool Wanted=SpectatorWanted();
        // Mismo temporizador de los bots, con un compás más largo en la decisión del defensor para leer el duelo.
        if(Wanted&&!IsLocalDecision()&&Duel.Phase==EHookDuelPhase::Defense)
        {const int32 BeatKey=Key;if(BeatKey!=SpectatorBeatKey){SpectatorBeatKey=BeatKey;RivalDelay=FMath::Max(RivalDelay,SpectatorBeat());}}
        SpectatorHold=Wanted?.35f:FMath::Max(0.f,SpectatorHold-Delta);
        const bool Keep=SpectatorKeep();
        if(DuelCamera==2&&Keep)SpectatorAlpha=1;
        else SpectatorAlpha=FMath::Clamp(SpectatorAlpha+(Keep?1.f:-1.f)*Delta/.3f,0.f,1.f);
        SpectatorFigureAge+=Delta;
        // Con el duelo encima no hay carta bajo el cursor (si no, el avance asistido esperaría una lectura).
        if(SpectatorShown())Hovered=INDEX_NONE;
    }
    int32 SpectatorShownDefender() const {return Duel.Valid(Duel.Target)&&Duel.Target!=LocalPlayer&&InDefenseFlow()?Duel.Target:SpectatorDefender;}

    // --- Fila de objetivos ---
    struct FSpectatorRow {int32 Player;int32 Step;FString Note;}; // Step: 0 resuelto, 1 defendiendo ahora, 2 espera
    FString ExtraTargetSource() const
    {
        for(int32 I=Duel.Events.Num()-1;I>=0;--I)
        {
            const auto& Ev=Duel.Events[I];if(Ev.Turn!=Duel.Turn)break;
            if(Ev.Kind==TEXT("RESUELVE")&&(Ev.Text==FHookActionCardInfo::ForId(0).Name||Ev.Text==FHookActionCardInfo::ForId(64).Name))return FString(TEXT("por "))+Ev.Text;
        }
        return TEXT("objetivo extra");
    }
    TArray<FSpectatorRow> SpectatorRows() const
    {
        TArray<FSpectatorRow> Rows;const int32 Now=SpectatorShownDefender();
        for(int32 P:SpectatorOrder)if(P!=Now){const FString* R=SpectatorResults.Find(P);Rows.Add({P,0,R?*R:FString(TEXT("resuelto"))});}
        if(Duel.Valid(Now))Rows.Add({Now,1,TEXT("defendiendo ahora")});
        TSet<int32> Waiting;
        for(const auto& Fx:Duel.Effects)
        {
            if(Fx.Kind>2||!Duel.Alive(Fx.Player)||Fx.Player==Now||Waiting.Contains(Fx.Player))continue;
            Waiting.Add(Fx.Player);
            const FString Why=Fx.Kind==1?FString(TEXT("por mordida")):Fx.Kind==2?FString(TEXT("por veneno")):Fx.Player==Duel.Primary?FString(TEXT("objetivo principal")):ExtraTargetSource();
            Rows.Add({Fx.Player,2,Why+TEXT(" · espera")});
        }
        return Rows;
    }

    // --- Tu panel de respuesta y la barra de avance ---
    static FBox2D SpectatorPanelRect(){return FBox2D(FVector2D(960,1570),FVector2D(2880,1890));}
    static FBox2D SpectatorRespondRect(){return FBox2D(FVector2D(2440,1666),FVector2D(2840,1810));}
    static FBox2D SpectatorBarRect(){return FBox2D(FVector2D(960,1910),FVector2D(2880,1996));}
    static FBox2D SpectatorSkipRect(){return FBox2D(FVector2D(2640,1920),FVector2D(2866,1986));}
    TArray<int32> SpectatorPlayable() const {TArray<int32> Out;for(int32 Id:State.Hand)if(CardPlayable(Id))Out.Add(Id);return Out;}
    bool SpectatorHasResponses() const {return !SpectatorPlayable().IsEmpty();}
    FBox2D SpectatorBigCardRect(int32 I) const {const float W=170,H=240,X=1240+I*(W+22);return FBox2D(FVector2D(X,1630),FVector2D(X+W,1630+H));}
    int32 SpectatorCardAt(FVector2D P) const
    {const TArray<int32> Big=SpectatorPlayable();for(int32 I=0;I<Big.Num();++I)if(SpectatorBigCardRect(I).IsInside(P))return Big[I];return INDEX_NONE;}
    bool SpectatorClickable(FVector2D P) const
    {return SpectatorSkipRect().IsInside(P)||(SpectatorHasResponses()&&(SpectatorRespondRect().IsInside(P)||SpectatorCardAt(P)!=INDEX_NONE));}
    // Lo que falta para que siga solo: el bot que decide o el avance asistido (UiAdvancePolicy). false si espera tu decisión.
    bool SpectatorCountdown(float& Remaining,float& Total) const
    {
        if(!IsLocalDecision()){Total=Duel.Phase==EHookDuelPhase::Defense?SpectatorBeat():1.25f;Remaining=FMath::Max(0.f,RivalDelay);return true;}
        if(FHookUiAdvancePolicy::CanAdvance(Duel,LocalPlayer,bManualControl)){Total=.8f;Remaining=FMath::Max(0.f,.8f-AutoAdvanceWait);return true;}
        Total=1;Remaining=0;return false;
    }
    // "Saltar" (o cualquier tecla) equivale a pasar.
    void SpectatorSkip()
    {
        if(Busy())return;
        if(IsLocalDecision()){State.Cancel();AdvanceDuel(LocalPlayer);return;}
        RivalDelay=0;
    }
    void SpectatorRespond(int32 Card=INDEX_NONE)
    {
        const TArray<int32> Big=SpectatorPlayable();if(Big.IsEmpty())return;
        bSpectatorResponding=true;Hovered=INDEX_NONE;
        // Se abre la mesa normal con la carta ya elegida si hay una sola (o la que tocaste).
        if(Card!=INDEX_NONE&&Big.Contains(Card))State.SelectCard(Card);
        else if(Big.Num()==1)State.SelectCard(Big[0]);
        else State.Cancel();
    }
    void SpectatorClick(FVector2D P,const FKey& Button)
    {
        if(Button!=EKeys::LeftMouseButton)return;
        if(SpectatorSkipRect().IsInside(P)){SpectatorSkip();return;}
        if(!SpectatorHasResponses())return;
        if(SpectatorRespondRect().IsInside(P)){SpectatorRespond();return;}
        const int32 Card=SpectatorCardAt(P);if(Card!=INDEX_NONE)SpectatorRespond(Card);
    }

    // --- Dibujo ---
    FSlateRoundedBoxBrush SpectatorPillBrush{Hex(TEXT("1B0D09"),.9f),40.f,Hex(TEXT("8A6A3E")),2.5f};
    FSlateRoundedBoxBrush SpectatorRowPanelBrush{Hex(TEXT("1B0D09"),.9f),24.f,Hex(TEXT("7A5A2E")),2.5f};
    FSlateRoundedBoxBrush SpectatorGoldBase{Hex(TEXT("A77A2C")),22.f,Hex(TEXT("FFE3A0"),.0f),0.f};
    FSlateRoundedBoxBrush SpectatorGoldTop{Hex(TEXT("E8B84A")),22.f};
    FSlateRoundedBoxBrush SpectatorGoldHover{Hex(TEXT("FFD27A")),22.f};
    FSlateRoundedBoxBrush SpectatorSkipBrush{Hex(TEXT("2A130C")),16.f,Hex(TEXT("C9973A")),2.5f};
    FSlateRoundedBoxBrush SpectatorSkipHoverBrush{Hex(TEXT("3A1C10")),16.f,Hex(TEXT("FFCF6A")),3.f};
    FString SpectatorTitle(int32 Def,int32 Att) const
    {
        const FString D=Who(Def);
        if(Duel.bSecondary)return FString::Printf(TEXT("%s recibe la mordida"),*D);
        if(Duel.bSnakeDamage)return FString::Printf(TEXT("La serpiente muerde a %s"),*D);
        if(Duel.Sender!=INDEX_NONE&&Duel.Valid(Duel.Sender))
            return Duel.Sender==LocalPlayer?FString::Printf(TEXT("Desvías el disparo a %s"),*D):FString::Printf(TEXT("%s desvía el disparo a %s"),*Who(Duel.Sender),*D);
        if(!Duel.Valid(Att))return FString::Printf(TEXT("El disparo alcanza a %s"),*D);
        return Att==LocalPlayer?FString::Printf(TEXT("Disparas a %s"),*D):FString::Printf(TEXT("%s dispara a %s"),*Who(Att),*D);
    }
    void DrawSpectatorMoment(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
        const int32 Def=SpectatorShownDefender();if(!Duel.Valid(Def))return;
        const int32 Att=SpectatorAttacker;
        // Fondo: radial apagado (#3A1512 → #1A0A08 → #0A0404) y una sola franja roja a −8° al 40 %.
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),White,ESlateDrawEffect::None,Hex(TEXT("0A0404"),Alpha));
        for(int32 K=0;K<6;++K)
        {
            const float T=K/5.f;const FVector2D Size=FVector2D(4600,3000)*(1.f-T*.62f);
            const FLinearColor C=FMath::Lerp(Hex(TEXT("1A0A08")),Hex(TEXT("3A1512")),T);
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2D(1920,1000)-Size*.5f)),&CircleBrush,ESlateDrawEffect::None,FLinearColor(C.R,C.G,C.B,(.35f+.13f*K)*Alpha));
        }
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(5200,250),FSlateLayoutTransform(FVector2D(-680,1000)),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(-8.f))),FVector2f(.5f,.5f)),White,ESlateDrawEffect::None,Hex(TEXT("B3261A"),.4f*Alpha));
        // Figuras: el defensor a la izquierda y el atacante espejado a la derecha; entre objetivos, fundido de 0,2 s.
        const bool Quick=DuelCamera==2;
        const float Ease=Quick?1.f:1-FMath::Pow(1-Alpha,3.f),Slide=(1-Ease)*120.f;
        const float FigA=Alpha*FMath::Clamp(SpectatorFigureAge/.2f,0.f,1.f);
        DrawFigure(G,E,L+1,CastOf(Def),96-Slide,336,1824,false,FLinearColor::Transparent,FigA,.9f);
        if(Duel.Valid(Att)&&Att!=Def)DrawFigure(G,E,L+1,CastOf(Att),2712+Slide,240,1920,true,Hex(TEXT("FF3B2E"),.32f),FigA,.92f);
        // Franjas de cine (134 arriba y abajo).
        FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(3840,134),FSlateLayoutTransform(FVector2D(0,0))),White,ESlateDrawEffect::None,FLinearColor(0,0,0,Alpha));
        FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(3840,134),FSlateLayoutTransform(FVector2D(0,2026))),White,ESlateDrawEffect::None,FLinearColor(0,0,0,Alpha));
        // Títulos.
        // En tu propio disparo no estás "mirando": la cabecera lo dice.
        const FString Kicker=FString::Printf(TEXT("TURNO %d · %s"),FMath::Max(1,Duel.Turn),Att!=LocalPlayer?TEXT("ESTÁS MIRANDO"):Duel.Active==LocalPlayer?TEXT("TU DISPARO"):TEXT("DESVÍAS LA BALA"));
        const FSlateFontInfo KF=SpacedBarlow(41,700);const FVector2D KS=Measure(Kicker,KF);
        TextAt(G,E,L+3,Kicker,KF,FVector2D(1920-KS.X*.5f,166),Hex(TEXT("D9B48A"),Alpha));
        const FString Title=SpectatorTitle(Def,Att);
        // Con el panel de objetivos (x 2832) el título centrado no puede pasar de ~1740 px o queda tapado.
        const float TitleMaxW=SpectatorRows().Num()>=2?2*(2832.f-40.f-1920.f):2300.f;
        float TPx=144;FSlateFontInfo TF=Pirata(TPx);while(TPx>72&&Measure(Title,TF).X>TitleMaxW){TPx-=4;TF=Pirata(TPx);}
        GlowText(G,E,L+3,Title,TF,1920,166+KS.Y+2,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),8,Hex(TEXT("D8402A")),12,Alpha);
        // Bala revelada: 624 x 864, girada −3° (la textura lleva margen para el brillo: 768 → 928).
        const int32 Type=FMath::Clamp(Duel.BulletType,0,9);
        const FVector2D BulletC(1920,440+432);
        if(BulletFaceBrushes.IsValidIndex(Type)&&BulletFaceBrushes[Type].GetResourceObject())
        {
            const float Scale=(624.f/768.f)*(.94f+.06f*Ease);const FVector2D Size=FVector2D(928,1216)*Scale;
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(Size,FSlateLayoutTransform(BulletC-Size*.5f),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(-3.f))),FVector2f(.5f,.5f)),&BulletFaceBrushes[Type],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        }
        DrawSpectatorStatus(G,E,L+5,Def,Alpha);
        DrawSpectatorTargets(G,E,L+5,Alpha);
        DrawSpectatorPanel(G,E,L+5,Alpha);
        DrawTopButtons(G,E,L+8,false);
    }
    // Píldora bajo la bala: "<defensor> elige su defensa" con puntos animados, o la carta que acaban de jugar.
    void DrawSpectatorStatus(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 Def,float Alpha) const
    {
        FString Text;int32 Card=INDEX_NONE;bool bDots=false;
        const bool Window=Duel.Phase==EHookDuelPhase::Response||Duel.Phase==EHookDuelPhase::ActionChoice;
        if(Window&&!Duel.Stack.IsEmpty())
        {
            const auto& A=Duel.Stack.Last();Card=A.Card;
            Text=A.Actor==LocalPlayer?FString::Printf(TEXT("Juegas %s"),FHookActionCardInfo::ForId(A.Card).Name):FString::Printf(TEXT("%s juega %s"),*Who(A.Actor),FHookActionCardInfo::ForId(A.Card).Name);
        }
        else if(Duel.Phase==EHookDuelPhase::Retaliation)Text=FString::Printf(TEXT("%s recibe el impacto"),*Who(Def));
        else if(Duel.Phase==EHookDuelPhase::BiteTarget)Text=FString::Printf(TEXT("%s elige a quién morder"),*Who(Def));
        else {Text=FString::Printf(TEXT("%s elige su defensa"),*Who(Def));bDots=true;}
        const FSlateFontInfo F=Barlow(44,600);const FVector2D S=Measure(Text,F);
        const float Thumb=Card!=INDEX_NONE?96.f:0.f,DotsW=bDots?84.f:0.f;
        const float W=S.X+Thumb+DotsW+(Thumb>0?26:0)+96,H=Card!=INDEX_NONE?150.f:96.f,X=1920-W*.5f,Y=1350;
        MomentBox(G,E,L,FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+H)),SpectatorPillBrush,Alpha);
        float TX=X+48;
        if(Card!=INDEX_NONE)
        {
            const int32 CT=FMath::Clamp(Card/4,0,16);
            if(HandBrushes.IsValidIndex(CT)&&HandBrushes[CT].GetResourceObject())
                FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(Thumb,Thumb*495.f/350.f*.92f),FSlateLayoutTransform(FVector2D(TX,Y+H*.5f-Thumb*495.f/350.f*.46f))),&HandBrushes[CT],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
            TX+=Thumb+26;
        }
        TextAt(G,E,L+1,Text,F,FVector2D(TX,Y+H*.5f-S.Y*.5f),Hex(TEXT("F3E6CF"),Alpha));
        if(bDots)for(int32 K=0;K<3;++K)
        {
            const float Phase=FMath::Fmod(float(AnimationTime)*2.2f-K*.33f,1.f);const float A=.3f+.7f*FMath::Clamp(FMath::Sin(Phase*PI),0.f,1.f);
            const FVector2D C(TX+S.X+24+K*26,Y+H*.5f+8);
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(14,14),FSlateLayoutTransform(C-FVector2D(7,7))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("E8B84A"),A*Alpha));
        }
    }
    // Panel arriba a la derecha (x 2832, y 202, ancho 720), solo si la bala tiene más de un objetivo.
    void DrawSpectatorTargets(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const TArray<FSpectatorRow> Rows=SpectatorRows();if(Rows.Num()<2)return;
        const float X=2832,W=720,RowH=118,Top=202;
        const FBox2D Panel(FVector2D(X,Top),FVector2D(X+W,Top+86+Rows.Num()*RowH+20));
        MomentBox(G,E,L,Panel,SpectatorRowPanelBrush,Alpha);
        TextAt(G,E,L+1,TEXT("OBJETIVOS DE LA BALA"),SpacedBarlow(30,700),FVector2D(X+36,Top+30),Hex(TEXT("E8B84A"),Alpha));
        for(int32 I=0;I<Rows.Num();++I)
        {
            const FSpectatorRow& R=Rows[I];const float Y=Top+86+I*RowH;
            const float A=Alpha*(R.Step==2?.55f:1.f);const FVector2D C(X+36+48,Y+RowH*.5f);
            // Orden.
            const FString Num=FString::FromInt(I+1);const FSlateFontInfo NF=Barlow(30,700);
            TextAt(G,E,L+1,Num,NF,FVector2D(X+14,Y+8),Hex(TEXT("A8957A"),A));
            const int32 Cast=FMath::Clamp(CastOf(R.Player),0,4);const bool Out=!Duel.Alive(R.Player);
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(96,96),FSlateLayoutTransform(C-FVector2D(48,48))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("1B0D09"),A));
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(88,88),FSlateLayoutTransform(C-FVector2D(44,44))),&PortraitFor(Cast,Out||R.Step==2),ESlateDrawEffect::None,FLinearColor(1,1,1,A));
            SignalCircle(G,E,L+3,C,47,R.Step==1?Hex(TEXT("E0563F"),A):Hex(TEXT("8A6A3E"),A),R.Step==1?6.f:3.f);
            const FString Name=Who(R.Player);
            TextAt(G,E,L+2,Name,Pirata(52),FVector2D(C.X+70,Y+12),Hex(TEXT("FFF4DE"),A));
            FLinearColor NoteC=R.Step==1?Hex(TEXT("FF8A70"),A):R.Step==2?Hex(TEXT("D9C3A0"),A):R.Note.StartsWith(TEXT("−"))?Hex(TEXT("FF8A70"),A):Hex(TEXT("A6E4EE"),A);
            float NX=C.X+70;
            if(R.Step==0)
            {
                // Marca de resuelto.
                SignalLines(G,E,L+3,{FVector2D(NX,Y+86),FVector2D(NX+12,Y+98),FVector2D(NX+32,Y+72)},Hex(TEXT("E8B84A"),A),4.f);
                NX+=46;
            }
            TextAt(G,E,L+2,R.Note,Barlow(32,600),FVector2D(NX,Y+66),NoteC);
        }
    }
    // Tu panel abajo al centro (x 960, y 1570, ancho 1920) y la barra de avance debajo.
    void DrawSpectatorPanel(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const FBox2D Panel=SpectatorPanelRect();MomentBox(G,E,L,Panel,MomentPanelBrush,Alpha);
        // Tu retrato en círculo con aro latón.
        const FVector2D PC(Panel.Min.X+150,Panel.GetCenter().Y);const int32 Mine=FMath::Clamp(LocalCast,0,4);
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(236,236),FSlateLayoutTransform(PC-FVector2D(118,118))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("1B0D09"),Alpha));
        // Eliminado: retrato en gris y el panel lo dice, en vez de "Sin respuestas posibles".
        const bool bOut=!Duel.Alive(LocalPlayer);
        if(PortraitBrushes.IsValidIndex(Mine)&&PortraitBrushes[Mine].GetResourceObject())
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(220,220),FSlateLayoutTransform(PC-FVector2D(110,110))),&PortraitFor(Mine,bOut),ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        SignalCircle(G,E,L+3,PC,114,bOut?Hex(TEXT("8A6A3E"),Alpha):Hex(TEXT("E8B84A"),Alpha),bOut?4.f:7.f);
        const TArray<int32> Big=bOut?TArray<int32>():SpectatorPlayable();
        if(Big.IsEmpty())
        {
            const FString T=bOut?FString(CastInfo(Mine).bFeminine?TEXT("Estás eliminada · solo miras"):TEXT("Estás eliminado · solo miras")):FString(TEXT("Sin respuestas posibles"));const FSlateFontInfo F=Barlow(56,600);const FVector2D S=Measure(T,F);
            TextAt(G,E,L+2,T,F,FVector2D((Panel.Min.X+300+Panel.Max.X)*.5f-S.X*.5f,Panel.GetCenter().Y-S.Y*.5f),Hex(TEXT("D9C3A0"),Alpha));
        }
        else
        {
            TextAt(G,E,L+2,TEXT("PUEDES RESPONDER CON"),SpacedBarlow(34,700),FVector2D(1240,1586),Hex(TEXT("E8B84A"),Alpha));
            // En grande, con borde latón y brillo, solo las cartas que el motor deja jugar ahora.
            for(int32 I=0;I<Big.Num();++I)
            {
                const FBox2D R=SpectatorBigCardRect(I);const int32 CT=FMath::Clamp(Big[I]/4,0,16);const bool Over=R.IsInside(AimMouse);
                for(int32 K=3;K>=1;--K){const FVector2D Grow(K*8.f,K*8.f);FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(R.GetSize()+Grow*2,FSlateLayoutTransform(R.Min-Grow)),&CardFrameBrush,ESlateDrawEffect::None,Hex(TEXT("E8B84A"),(Over?.2f:.12f)*Alpha));}
                FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(R.GetSize()+FVector2D(12,12),FSlateLayoutTransform(R.Min-FVector2D(6,6))),&CardFrameBrush,ESlateDrawEffect::None,Hex(TEXT("E8B84A"),Alpha));
                if(HandBrushes.IsValidIndex(CT)&&HandBrushes[CT].GetResourceObject())
                    FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&HandBrushes[CT],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
            }
            // El resto de tu mano, en miniatura y apagada.
            float MX=SpectatorBigCardRect(Big.Num()-1).Max.X+44;int32 Shown=0;
            for(int32 Id:State.Hand)
            {
                if(Big.Contains(Id))continue;
                if(MX+84>SpectatorRespondRect().Min.X-24)break;
                const int32 CT=FMath::Clamp(Id/4,0,16);const FBox2D R(FVector2D(MX,1752),FVector2D(MX+84,1752+119));
                FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(R.GetSize()+FVector2D(0,10),FSlateLayoutTransform(R.Min+FVector2D(0,5))),&CardFrameBrush,ESlateDrawEffect::None,FLinearColor(0,0,0,.45f*Alpha));
                if(HandDimBrushes.IsValidIndex(CT)&&HandDimBrushes[CT].GetResourceObject())
                    FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&HandDimBrushes[CT],ESlateDrawEffect::None,FLinearColor(1,1,1,.85f*Alpha));
                MX+=84+12;++Shown;
            }
            // Botón dorado "Responder" (degradado #E8B84A → #A77A2C, texto #1B0D09 en Pirata One).
            const FBox2D R=SpectatorRespondRect();const bool Over=R.IsInside(AimMouse);
            MomentBox(G,E,L+1,R,SpectatorGoldBase,Alpha);
            for(int32 K=0;K<6;++K)
            {
                const float Frac=1.f-K/6.f;const FBox2D Band(R.Min,FVector2D(R.Max.X,R.Min.Y+R.GetSize().Y*Frac));
                FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(Band.GetSize(),FSlateLayoutTransform(Band.Min)),Over?&SpectatorGoldHover:&SpectatorGoldTop,ESlateDrawEffect::None,Fill(Over?SpectatorGoldHover:SpectatorGoldTop,.2f*Alpha));
            }
            const FString Label=TEXT("Responder");const FSlateFontInfo F=Pirata(80);const FVector2D S=Measure(Label,F);
            TextAt(G,E,L+2,Label,F,R.GetCenter()-S*.5f+FVector2D(0,-6),Hex(TEXT("1B0D09"),Alpha));
        }
        // Avance automático: barra latón con "Sigue solo en N s" y "Saltar".
        const FBox2D Bar=SpectatorBarRect();MomentBox(G,E,L,Bar,NoteBrush,Alpha);
        float Remaining=0,Total=1;const bool Auto=SpectatorCountdown(Remaining,Total);
        const FString BarText=Auto?FString::Printf(TEXT("Sigue solo en %d s"),FMath::Max(1,FMath::CeilToInt(Remaining))):FString(TEXT("Esperando tu respuesta · Saltar para pasar"));
        const FSlateFontInfo BF=Barlow(38,600);const FVector2D BS=Measure(BarText,BF);
        TextAt(G,E,L+1,BarText,BF,FVector2D(Bar.Min.X+40,Bar.GetCenter().Y-BS.Y*.5f-6),Hex(TEXT("F3E6CF"),Alpha));
        const float LineL=Bar.Min.X+40,LineR=SpectatorSkipRect().Min.X-40,LineY=Bar.Max.Y-18;
        SignalLines(G,E,L+1,{FVector2D(LineL,LineY),FVector2D(LineR,LineY)},Hex(TEXT("5A4126"),Alpha),4.f);
        if(Auto)SignalLines(G,E,L+2,{FVector2D(LineL,LineY),FVector2D(LineL+(LineR-LineL)*FMath::Clamp(1.f-Remaining/FMath::Max(.01f,Total),0.f,1.f),LineY)},Hex(TEXT("E8B84A"),Alpha),4.f);
        const FBox2D Skip=SpectatorSkipRect();const bool SkipOver=Skip.IsInside(AimMouse);
        MomentBox(G,E,L+1,Skip,SkipOver?SpectatorSkipHoverBrush:SpectatorSkipBrush,Alpha);
        const FSlateFontInfo SF=Barlow(40,700);const FVector2D SS=Measure(TEXT("Saltar"),SF);
        TextAt(G,E,L+2,TEXT("Saltar"),SF,Skip.GetCenter()-SS*.5f,Hex(TEXT("F3E6CF"),Alpha));
    }

    // --- Pantalla de opciones (menú principal) ---
    static FBox2D OptionsRect(int32 Id)
    {
        if(Id>=40&&Id<43){const float Y=860+(Id-40)*150;return FBox2D(FVector2D(1420,Y),FVector2D(2420,Y+120));}
        if(Id==43)return FBox2D(FVector2D(115,86),FVector2D(230,201));
        return FBox2D(FVector2D(-1,-1),FVector2D(-1,-1));
    }
    void DrawOptionsScreen(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        DrawBackdrop(G,E,L,MenuBgBrush);
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Hex(TEXT("0A0503"),.55f));
        {
            const FBox2D B=OptionsRect(43);const bool Hover=MenuFocus==43;const FSlateBrush& Br=Hover?TopButtonHoverBrush:TopButtonBrush;
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(B.GetSize(),FSlateLayoutTransform(B.Min)),&Br,ESlateDrawEffect::None,Fill(Br));
            const FVector2D BC=B.GetCenter();SignalLines(G,E,L+5,{BC+FVector2D(12,-26),BC+FVector2D(-14,0),BC+FVector2D(12,26)},Hex(TEXT("E8C98A")),6);
        }
        const FBox2D Panel(FVector2D(1300,420),FVector2D(2540,1600));
        FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(Panel.GetSize(),FSlateLayoutTransform(Panel.Min)),&SetupPanelBrush,ESlateDrawEffect::None,Fill(SetupPanelBrush));
        GlowText(G,E,L+3,TEXT("Opciones"),Pirata(130),1920,470,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),10,Hex(TEXT("FF6A2A")),16,1.f);
        TextAt(G,E,L+3,TEXT("CÁMARA DE DUELO"),SpacedBarlow(38,700),FVector2D(1420,770),Hex(TEXT("E8B84A")));
        for(int32 I=0;I<3;++I)
        {
            const FBox2D R=OptionsRect(40+I);const bool On=DuelCamera==I,Hover=!On&&MenuFocus==40+I;
            const FSlateBrush& B=On?ToggleOnBrush:Hover?ToggleHoverBrush:ToggleOffBrush;
            FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            const FSlateFontInfo F=Barlow(52,700);const FVector2D S=Measure(DuelCameraLabel(I),F);
            TextAt(G,E,L+4,DuelCameraLabel(I),F,FVector2D(R.Min.X+48,R.GetCenter().Y-S.Y*.5f),On?Hex(TEXT("1B0D09")):Hex(TEXT("E8D6B8")));
        }
        float Y=1340;
        for(const FString& Line:WrapWords(DuelCameraNote(DuelCamera),Barlow(42,500),1000)){TextAt(G,E,L+3,Line,Barlow(42,500),FVector2D(1420,Y),Hex(TEXT("D9C3A0")));Y+=52;}
        TextAt(G,E,L+3,TEXT("Se guarda entre partidas."),Barlow(34,500),FVector2D(1420,Y+16),Hex(TEXT("A8957A")));
    }
