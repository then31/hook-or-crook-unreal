    // Rediseño v1, etapa 7: duelo como espectador (cualquier bala cuyo objetivo no seas tú).
    // Solo presentación: lee el estado del duelo y llama a las mismas acciones de siempre (pasar, jugar una carta).
    // 0: "Siempre" (por defecto), 1: "Solo cuando me afecta", 2: "Rápida". Se guarda en GameUserSettings.
    int32 DuelCamera=0;
    float SpectatorAlpha=0,SpectatorHold=0,SpectatorFigureAge=10;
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
            TEXT("Cada bala tiene su escena y la cámara se acerca a la mesa en todos los disparos."),
            TEXT("Solo la escena de la bala y el duelo cuando la bala te apunta a ti."),
            TEXT("La escena de cada bala y los duelos duran la mitad.")};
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
    // La bala ya se leyó y todos pueden jugar cartas rápidas: el duelo ya está abierto, no se vuelve a la mesa entre medias.
    bool RevealFlow() const
    {
        if(!bDuel||Duel.BulletType==2||Duel.BulletType==7)return false;
        EHookDuelPhase W=Duel.Phase;if(W==EHookDuelPhase::ActionChoice)W=Duel.ChoiceReturn;if(W==EHookDuelPhase::Response)W=Duel.WindowPhase;
        return W==EHookDuelPhase::RevealResponse;
    }
    // Quién desvió el disparo que se está viendo (una bala recién revelada no la ha desviado nadie).
    int32 ShotSender() const {return RevealFlow()?INDEX_NONE:Duel.Sender;}
    int32 ShotAttacker() const {const int32 From=ShotSender();return Duel.bSnakeDamage&&!RevealFlow()?INDEX_NONE:From==INDEX_NONE?Duel.Active:From;}
    // Fases de la defensa de una bala (también la ronda de Outlawed abierta durante esa defensa).
    bool InDefenseFlow() const
    {
        if(!bDuel||!Duel.Valid(Duel.Target))return false;
        if(Duel.BulletType==2&&!Duel.bSecondary&&!Duel.bSnakeDamage)return false; // @#$%! alcanza a todos: se ve en la mesa entera
        if(RevealFlow())return true;
        const EHookDuelPhase P=Duel.Phase;
        if(P==EHookDuelPhase::AwaitDefense||P==EHookDuelPhase::Defense||P==EHookDuelPhase::Retaliation||P==EHookDuelPhase::BiteTarget)return true;
        EHookDuelPhase W=P==EHookDuelPhase::ActionChoice?Duel.ChoiceReturn:P;
        if(W==EHookDuelPhase::Response)W=Duel.WindowPhase;
        return (P==EHookDuelPhase::Response||P==EHookDuelPhase::ActionChoice)&&(W==EHookDuelPhase::Defense||W==EHookDuelPhase::AwaitDefense||W==EHookDuelPhase::Retaliation);
    }
    bool SpectatorPhase() const {return bDuel&&MenuScreen==0&&InDefenseFlow()&&Duel.Target!=LocalPlayer;}
    bool SpectatorWanted() const
    {
        return DuelCamera!=1&&SpectatorPhase()&&!FHookUiAdvancePolicy::PendingMiss(Duel)&&!TableAiming()&&(DuelHandChoosing()||(!HandChoosing()&&!HasActionChoice()))
            &&InspectSlot==INDEX_NONE&&Controller.IsValid()&&!Controller->IsBulletRevealing()&&!RevealCovering();
    }
    // Entre dos objetivos de la misma bala el duelo no se cierra: un instante sin fase de defensa no lo baja.
    bool SpectatorKeep() const
    {return SpectatorWanted()||(SpectatorHold>0&&bDuel&&MenuScreen==0&&DuelCamera!=1&&!IsLocalDecision()&&!BlastHolding()&&Duel.Phase!=EHookDuelPhase::Finished);}
    bool SpectatorShown() const {return SpectatorAlpha>.5f&&SpectatorKeep();}
    float SpectatorBeat() const {return DuelCamera==2?1.1f:1.7f;}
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
        if(const FString* Result=SpectatorResults.Find(P))SetDuelOutcome(P,*Result);
    }
    void TickSpectator(float Delta)
    {
        if(!bDuel){SpectatorAlpha=0;SpectatorHold=0;return;}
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
        if(Key!=INDEX_NONE)SpectatorAttacker=ShotAttacker();
        // Curarse antes de que la bala actúe no cuenta como resultado del disparo.
        if(RevealFlow()&&Duel.Valid(Duel.Target))SpectatorStartWounds[Duel.Target]=Duel.Wounds[Duel.Target];
        // La carta de defensa que jugó el defensor (para el resultado de la fila de objetivos).
        for(const auto& A:Duel.Stack)if(Duel.Valid(A.Actor)&&A.Actor==Duel.Target){const int32 T=A.Card/4;if(T==5||T==9||T==14||T==15)SpectatorLastDefense[A.Actor]=T;}
        const bool Wanted=SpectatorWanted();
        // Mismo temporizador de los bots, con un compás más largo en la decisión del defensor para leer el duelo.
        if(Wanted&&!IsLocalDecision()&&Duel.Phase==EHookDuelPhase::Defense)
        {const int32 BeatKey=Key;if(BeatKey!=SpectatorBeatKey){SpectatorBeatKey=BeatKey;RivalDelay=RivalDelayTotal=FMath::Max(RivalDelay,SpectatorBeat());}}
        SpectatorHold=Wanted?.35f:FMath::Max(0.f,SpectatorHold-Delta);
        const bool Keep=SpectatorKeep();
        if(DuelCamera==2&&Keep)SpectatorAlpha=1;
        else SpectatorAlpha=FMath::Clamp(SpectatorAlpha+(Keep?1.f:-1.f)*Delta/.3f,0.f,1.f);
        SpectatorFigureAge+=Delta;
        // Mirando un duelo solo se levantan las cartas que puedes jugar (si no, el avance asistido esperaría una lectura).
        if(SpectatorShown()&&IsLocalDecision()&&!CardPlayable(Hovered))Hovered=INDEX_NONE;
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

    // --- Avance ---
    // Lo que falta para que siga solo: el bot que decide o el avance asistido (UiAdvancePolicy). false si espera tu decisión.
    bool SpectatorCountdown(float& Remaining,float& Total) const
    {
        if(!IsLocalDecision()){Total=FMath::Max(.01f,RivalDelayTotal);Remaining=FMath::Max(0.f,RivalDelay);return true;}
        if(FHookUiAdvancePolicy::CanAdvance(Duel,LocalPlayer,bManualControl)){Total=FHookUiAdvancePolicy::Delay(Duel);Remaining=FMath::Max(0.f,Total-AutoAdvanceWait);return true;}
        Total=1;Remaining=0;return false;
    }
    // "Saltar" (o cualquier tecla) equivale a pasar.
    void SpectatorSkip()
    {
        if(Busy())return;
        if(DuelPicking()){CancelDuelPick();return;}
        if(IsLocalDecision()){State.Cancel();AdvanceDuel(LocalPlayer);return;}
        RivalDelay=0;
    }
    // --- Dibujo ---
    FSlateRoundedBoxBrush SpectatorDotBrush{FLinearColor::White,7.f};
    FSlateRoundedBoxBrush SpectatorPillBrush{Hex(TEXT("1B0D09"),.9f),40.f,Hex(TEXT("8A6A3E")),2.5f};
    FSlateRoundedBoxBrush SpectatorRowPanelBrush{Hex(TEXT("1B0D09"),.9f),24.f,Hex(TEXT("7A5A2E")),2.5f};
    FString SpectatorTitle(int32 Def,int32 Att) const
    {
        const FString D=Who(Def);
        if(Duel.bSecondary)return FString::Printf(TEXT("%s recibe la mordida"),*D);
        if(Duel.bSnakeDamage)return FString::Printf(TEXT("La serpiente muerde a %s"),*D);
        if(Duel.Valid(ShotSender()))
            return Duel.Sender==LocalPlayer?FString::Printf(TEXT("Desvías el disparo a %s"),*D):FString::Printf(TEXT("%s desvía el disparo a %s"),*Who(Duel.Sender),*D);
        if(!Duel.Valid(Att))return FString::Printf(TEXT("El disparo alcanza a %s"),*D);
        return Att==LocalPlayer?FString::Printf(TEXT("Disparas a %s"),*D):FString::Printf(TEXT("%s dispara a %s"),*Who(Att),*D);
    }
    // Píldora bajo la bala: "<defensor> elige su defensa" con puntos animados, o la carta que acaban de jugar.
    void DrawSpectatorStatus(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 Def,float Alpha) const
    {
        FString Text;int32 Card=INDEX_NONE;bool bDots=false;
        const bool Window=Duel.Phase==EHookDuelPhase::Response||Duel.Phase==EHookDuelPhase::ActionChoice;
        if(DuelPicking())Text=TEXT("Toca la carta que quieres cancelar · Esc para volver");
        else if(HandChoosing())Text=FHookHandSelectionPolicy::Optional(Duel)?TEXT("Elige qué descartar, si quieres"):TEXT("Elige qué descartar");
        else if(Window&&!Duel.Stack.IsEmpty())
        {
            const auto& A=Duel.Stack.Last();Card=A.Card;
            Text=A.Actor==LocalPlayer?FString::Printf(TEXT("Juegas %s"),FHookActionCardInfo::ForId(A.Card).Name):FString::Printf(TEXT("%s juega %s"),*Who(A.Actor),FHookActionCardInfo::ForId(A.Card).Name);
            // Contra quién (o, con Outlawed, contra qué carta).
            if(!A.Targets.IsEmpty())
            {
                if(A.Card/4!=4){if(Duel.Valid(A.Targets[0]))Text+=A.Targets[0]==LocalPlayer?FString(TEXT(" contra ti")):TEXT(" contra ")+Who(A.Targets[0]);}
                else for(const auto& Other:Duel.Stack)if(Other.Serial==A.Targets[0])Text+=FString(TEXT(" contra "))+FHookActionCardInfo::ForId(Other.Card).Name;
            }
        }
        else if(Duel.Phase==EHookDuelPhase::Retaliation)Text=Def==LocalPlayer?FString(TEXT("Recibes el impacto")):FString::Printf(TEXT("%s recibe el impacto"),*Who(Def));
        else if(Duel.Phase==EHookDuelPhase::BiteTarget)Text=Def==LocalPlayer?FString(TEXT("Eliges a quién morder")):FString::Printf(TEXT("%s elige a quién morder"),*Who(Def));
        else if(RevealFlow()){Text=TEXT("¿Alguien responde a la bala?");bDots=true;}
        else {Text=Def==LocalPlayer?FString(TEXT("Eliges tu defensa")):FString::Printf(TEXT("%s elige su defensa"),*Who(Def));bDots=true;}
        const FSlateFontInfo F=Barlow(44,600);const FVector2D S=Measure(Text,F);
        const float Thumb=Card!=INDEX_NONE?96.f:0.f,DotsW=bDots?84.f:0.f;
        const float W=S.X+Thumb+DotsW+(Thumb>0?26:0)+96,H=Card!=INDEX_NONE?150.f:96.f,X=1920-W*.5f,Y=1250;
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
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(14,14),FSlateLayoutTransform(C-FVector2D(7,7))),&SpectatorDotBrush,ESlateDrawEffect::None,Hex(TEXT("E8B84A"),A*Alpha));
        }
    }
    // Panel bajo la placa de quien ataca (a la derecha está el panel de acciones), solo si la bala tiene más de un objetivo.
    void DrawSpectatorTargets(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const TArray<FSpectatorRow> Rows=SpectatorRows();if(Rows.Num()<2)return;
        const float X=160,W=720,RowH=118,Top=1310;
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
    // --- Pantalla de opciones (menú principal) ---
    static FBox2D OptionsRect(int32 Id)
    {
        if(Id>=40&&Id<43){const float X=1300+(Id-40)*418;return FBox2D(FVector2D(X,650),FVector2D(X+404,760));}
        if(Id>=70&&Id<=72){const float X=1300+(Id-70)*418;return FBox2D(FVector2D(X,985),FVector2D(X+404,1095));}
        if(Id==43)return FBox2D(FVector2D(115,86),FVector2D(230,201));
        if(Id>=50&&Id<=54){const float X=1300+(Id-50)*251;return FBox2D(FVector2D(X,1320),FVector2D(X+236,1430));}
        if(Id>=60&&Id<=64){const float X=1300+(Id-60)*251;return FBox2D(FVector2D(X,1575),FVector2D(X+236,1685));}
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
        const FBox2D Panel(FVector2D(1180,290),FVector2D(2660,1830));
        FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(Panel.GetSize(),FSlateLayoutTransform(Panel.Min)),&SetupPanelBrush,ESlateDrawEffect::None,Fill(SetupPanelBrush));
        GlowText(G,E,L+3,TEXT("Opciones"),Pirata(130),1920,325,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),10,Hex(TEXT("FF6A2A")),16,1.f);
        auto Header=[&](const TCHAR* Text,float Y){TextAt(G,E,L+3,Text,SpacedBarlow(38,700),FVector2D(1300,Y),Hex(TEXT("E8B84A")));};
        Header(TEXT("CÁMARA DE DUELO"),578);Header(TEXT("VELOCIDAD DE LA PARTIDA"),913);Header(TEXT("VOLUMEN DE EFECTOS"),1248);Header(TEXT("VOLUMEN DE MÚSICA"),1503);
        for(int32 Row=40;Row<=70;Row+=30)
        {
            for(int32 I=0;I<3;++I)
            {
                const FBox2D R=OptionsRect(Row+I);const bool On=(Row==40?DuelCamera:PaceStep)==I,Hover=!On&&MenuFocus==Row+I;
                const FSlateBrush& B=On?ToggleOnBrush:Hover?ToggleHoverBrush:ToggleOffBrush;
                FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
                const TCHAR* Label=Row==40?DuelCameraLabel(I):PaceLabel(I);const FSlateFontInfo F=Barlow(38,700);const FVector2D S=Measure(Label,F);
                TextAt(G,E,L+4,Label,F,R.GetCenter()-S*.5f,On?Hex(TEXT("1B0D09")):Hex(TEXT("E8D6B8")));
            }
            TextAt(G,E,L+3,Row==40?DuelCameraNote(DuelCamera):PaceNote(PaceStep),Barlow(36,500),FVector2D(1300,Row==40?782:1117),Hex(TEXT("D9C3A0")));
        }
        for(int32 Row=50;Row<=60;Row+=10)for(int32 I=0;I<=VolumeSteps;++I)
        {
            const FBox2D R=OptionsRect(Row+I);const bool On=(Row==50?EffectsStep():MusicStep())==I,Hover=!On&&MenuFocus==Row+I;
            const FSlateBrush& B=On?ToggleOnBrush:Hover?ToggleHoverBrush:ToggleOffBrush;
            FSlateDrawElement::MakeBox(E,L+3,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            const FString Label=I==0?FString(TEXT("No")):EffectsLabel(I);const FSlateFontInfo F=Barlow(46,700);const FVector2D S=Measure(Label,F);
            TextAt(G,E,L+4,Label,F,R.GetCenter()-S*.5f,On?Hex(TEXT("1B0D09")):Hex(TEXT("E8D6B8")));
        }
        TextAt(G,E,L+3,TEXT("Se guarda entre partidas."),Barlow(34,500),FVector2D(1300,1722),Hex(TEXT("A8957A")));
    }
