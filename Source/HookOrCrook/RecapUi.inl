    // Que se entienda la partida (22/12/2026), 2: resumen del turno anterior sobre el botón, al empezar el siguiente. Se quita
    // en cuanto alguien juega una carta, dispara o miras una carta; no detiene la partida. Solo presentación.
    struct FTurnRecap {int32 Turn=0,Actor=0,Target=INDEX_NONE,Cards=0;TArray<int32> Bullets;TArray<TPair<FString,FLinearColor>> Lines;};
    FTurnRecap Recap;
    int32 RecapTurn=0,RecapActor=0,RecapTarget=INDEX_NONE;
    int32 RecapWounds[6]={},RecapFrozen[6]={};bool RecapPoison[6]={},RecapNoTarget[6]={},RecapAlive[6]={};
    bool bRecapDone=true;double RecapAt=-100;
    void ResetRecap(){Recap=FTurnRecap();RecapTurn=0;bRecapDone=true;}
    void SnapRecap()
    {
        RecapTurn=Duel.Turn;RecapActor=Duel.Active;RecapTarget=INDEX_NONE;
        for(int32 P=0;P<6;++P){RecapWounds[P]=Duel.Wounds[P];RecapFrozen[P]=Duel.Frozen[P];RecapPoison[P]=Duel.Poison[P];RecapNoTarget[P]=Duel.NoTarget[P];RecapAlive[P]=P<Duel.PlayerCount&&Duel.Alive(P);}
    }
    void ObserveTurn()
    {
        if(!bDuel)return;
        if(Duel.Turn!=RecapTurn)
        {
            if(RecapTurn>0&&Duel.Turn==RecapTurn+1){BuildRecap();bRecapDone=false;RecapAt=AnimationTime;}else Recap.Turn=0;
            SnapRecap();return;
        }
        if(Duel.Valid(Duel.Primary))RecapTarget=Duel.Primary;
        // Ya pasa algo nuevo en la mesa: el resumen sobra.
        if(!Duel.Stack.IsEmpty()||(Duel.Phase!=EHookDuelPhase::AwaitTurn&&Duel.Phase!=EHookDuelPhase::StartStates&&Duel.Phase!=EHookDuelPhase::ChooseTarget&&Duel.Phase!=EHookDuelPhase::Attack))bRecapDone=true;
    }
    void BuildRecap()
    {
        Recap=FTurnRecap();Recap.Turn=RecapTurn;Recap.Actor=RecapActor;Recap.Target=RecapTarget;
        const FLinearColor Red=Hex(TEXT("FF8A70")),Plain=Hex(TEXT("F3E6CF")),Good=Hex(TEXT("8AF0B0")),Cold=Hex(TEXT("A6E4EE"));
        int32 Damage[6]={},Drawn[6]={},Dropped[6]={};bool bStopped=false;
        for(const FHookMatchEvent& Ev:Duel.Events)
        {
            if(Ev.Turn!=Recap.Turn)continue;
            if(Ev.Kind==TEXT("EFECTO")&&Ev.Text.StartsWith(TEXT("Daño prevenido")))bStopped=true;
            if(Ev.Kind==TEXT("ACCIÓN")&&Ev.Text.Contains(TEXT(" juega ")))++Recap.Cards;
            if(Ev.Kind==TEXT("BALA"))
                for(int32 T=0;T<10;++T)if(Ev.Text.Contains(FString(TEXT("revela "))+FHookBulletCardInfo::ForType(T).Name))
                {if(Ev.Text.StartsWith(TEXT("Sleight of Hand"))&&!Recap.Bullets.IsEmpty())Recap.Bullets.Pop();Recap.Bullets.Add(T);break;}
            for(int32 P=0;P<Duel.PlayerCount;++P)
            {
                if(Ev.Kind==TEXT("DAÑO")&&Ev.Text.StartsWith(Duel.Subject(P)+TEXT(" recibe ")))++Damage[P];
                if(Ev.Kind==TEXT("EFECTO")&&Ev.Text==Duel.Name(P)+TEXT(" roba 1 acción."))++Drawn[P];
                if(Ev.Kind==TEXT("DESCARTE")&&Ev.Text.StartsWith(Duel.Subject(P)+TEXT(" descarta ")))++Dropped[P];
            }
        }
        auto Fem=[&](int32 P){return CastInfo(CastOf(P)).bFeminine;};
        auto Add=[&](const FString& T,FLinearColor C){Recap.Lines.Add({T,C});};
        auto Heridas=[](int32 N){return FString::Printf(TEXT("%d %s"),N,N==1?TEXT("herida"):TEXT("heridas"));};
        const bool Lost=RecapFrozen[Recap.Actor]>0&&Recap.Bullets.IsEmpty()&&Recap.Target==INDEX_NONE;
        if(Lost)Add(Recap.Actor==0?FString::Printf(TEXT("Estabas %s: perdiste el turno."),Fem(0)?TEXT("congelada"):TEXT("congelado")):FString::Printf(TEXT("%s estaba %s: perdió el turno."),*Who(Recap.Actor),Fem(Recap.Actor)?TEXT("congelada"):TEXT("congelado")),Cold);
        for(int32 P=0;P<Duel.PlayerCount;++P)if(RecapAlive[P]&&!Duel.Alive(P))
            Add(P==0?FString::Printf(TEXT("Quedaste %s."),Fem(0)?TEXT("eliminada"):TEXT("eliminado")):FString::Printf(TEXT("%s queda %s."),*Who(P),Fem(P)?TEXT("eliminada"):TEXT("eliminado")),Red);
        for(int32 P=0;P<Duel.PlayerCount;++P)if(Damage[P]>0&&Duel.Alive(P))
            Add(FString::Printf(TEXT("%s %s: lleva%s %d de 4."),P==0?TEXT("Recibiste"):*(Who(P)+TEXT(" recibió")),*Heridas(Damage[P]),P==0?TEXT("s"):TEXT(""),Duel.Wounds[P]),Red);
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            if(!RecapAlive[P]||!Duel.Alive(P))continue;const bool You=P==0;const FString N=Who(P);
            if(Duel.Frozen[P]>0&&RecapFrozen[P]==0)Add(You?FString::Printf(TEXT("Quedaste %s."),Fem(0)?TEXT("congelada"):TEXT("congelado")):FString::Printf(TEXT("%s queda %s."),*N,Fem(P)?TEXT("congelada"):TEXT("congelado")),Cold);
            if(Duel.Poison[P]&&!RecapPoison[P])Add(You?FString::Printf(TEXT("Quedaste %s."),Fem(0)?TEXT("envenenada"):TEXT("envenenado")):FString::Printf(TEXT("%s queda %s."),*N,Fem(P)?TEXT("envenenada"):TEXT("envenenado")),Good);
            const int32 Healed=RecapWounds[P]+Damage[P]-Duel.Wounds[P];
            if(Healed>0)Add((You?FString(TEXT("Curaste ")):N+TEXT(" curó "))+Heridas(Healed)+TEXT("."),Good);
        }
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            if(Drawn[P]>0)Add(P==0?FString(TEXT("La bala te dio 1 carta.")):FString::Printf(TEXT("La bala dio 1 carta a %s."),*Who(P)),Plain);
            if(Dropped[P]>0)Add(P==0?FString(TEXT("La bala te hizo descartar 1 carta.")):FString::Printf(TEXT("La bala hizo descartar 1 carta a %s."),*Who(P)),Plain);
            if(Duel.NoTarget[P]&&!RecapNoTarget[P])Add(P==0?FString(TEXT("Ahora tienes el No Target.")):FString::Printf(TEXT("%s tiene ahora el No Target."),*Who(P)),Plain);
        }
        if(Recap.Lines.IsEmpty())Add(bStopped?TEXT("La defensa funcionó: nadie salió herido."):TEXT("Nadie salió herido."),Plain);
#if WITH_DEV_AUTOMATION_TESTS
        FString Facts,Said;for(const FHookMatchEvent& Ev:Duel.Events)if(Ev.Turn==Recap.Turn)Facts+=TEXT(" / ")+CastNames(Ev.Text);
        for(const auto& Line:Recap.Lines)Said+=TEXT(" / ")+Line.Key;
        UE_LOG(LogTemp,Display,TEXT("HOC_RECAP turn=%d actor=%s target=%s bullets=%d cards=%d said%s || facts%s"),Recap.Turn,*Who(Recap.Actor),Duel.Valid(Recap.Target)?*Who(Recap.Target):TEXT("-"),Recap.Bullets.Num(),Recap.Cards,*Said,*Facts);
#endif
        if(Recap.Lines.Num()>4){const int32 More=Recap.Lines.Num()-3;Recap.Lines.SetNum(3);Add(FString::Printf(TEXT("Y %d cosas más en el historial."),More),Hex(TEXT("B49A78")));}
    }
    bool RecapShown() const
    {
        return bDuel&&!bRecapDone&&Recap.Turn>0&&Duel.Phase!=EHookDuelPhase::Finished&&!RightBandBusy()&&!HandChoosing()&&!HasActionChoice()&&InspectSlot==INDEX_NONE
            &&!DefenseMomentShown()&&!SpectatorShown()&&!RevealShown()&&!DuelViewCovers();
    }
    void DrawRecap(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!RecapShown())return;
        const float A=DuelSmooth(float(AnimationTime-RecapAt-.15)/.35f);if(A<=0)return;
        const bool Waiting=!IsLocalDecision()&&!TableAiming();
        const int32 Hint=Waiting?0:FMath::Min(2,WrapWords(PanelInstruction(),Barlow(48,500),768).Num());
        const float X=2976,W=768,H=236+Recap.Lines.Num()*46,Bottom=(Hint?1886-Hint*56-26:BandBottom-4)+(1-A)*30;const FBox2D R(FVector2D(X,Bottom-H),FVector2D(X+W,Bottom));
        MomentBox(G,E,L,R,DetailBrush,A);
        TextAt(G,E,L+1,FString::Printf(TEXT("TURNO ANTERIOR · %s"),*UpperEs(Who(Recap.Actor))),SpacedBarlow(28,700),R.Min+FVector2D(30,22),Hex(TEXT("E8B84A"),A));
        {
            const FString Played=Recap.Cards==0?FString(TEXT("Sin cartas")):FString::Printf(TEXT("%d %s"),Recap.Cards,Recap.Cards==1?TEXT("carta jugada"):TEXT("cartas jugadas"));
            TextAt(G,E,L+1,Played,Barlow(30,500),FVector2D(R.Max.X-30-Measure(Played,Barlow(30,500)).X,R.Min.Y+20),Hex(TEXT("D9C7A8"),A));
        }
        // Quién » qué bala » contra quién.
        const float FR=48,Y=R.Min.Y+136;float CX=X+30+FR;
        auto Arrow=[&](float AX){SignalLines(G,E,L+1,{FVector2D(AX-9,Y-15),FVector2D(AX+7,Y),FVector2D(AX-9,Y+15)},Hex(TEXT("B49A78"),A),5);};
        DrawTableFace(G,E,L+1,Recap.Actor,FVector2D(CX,Y),FR);CX+=FR;
        for(int32 T:Recap.Bullets)
        {
            if(CX>X+330)break;
            Arrow(CX+26);const float K=130.f/1056.f;const FVector2D S(768*K,130);const FBox2D B(FVector2D(CX+50,Y-65),FVector2D(CX+50,Y-65)+S);
            if(BulletFaceBrushes.IsValidIndex(T)&&BulletFaceBrushes[T].GetResourceObject())FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(928,1216)*K,FSlateLayoutTransform(B.Min-FVector2D(80,80)*K)),&BulletFaceBrushes[T],ESlateDrawEffect::None,FLinearColor(1,1,1,A));
            CX=B.Max.X;
        }
        if(Duel.Valid(Recap.Target)&&Recap.Target!=Recap.Actor&&!Recap.Bullets.Contains(2)){Arrow(CX+26);DrawTableFace(G,E,L+1,Recap.Target,FVector2D(CX+50+FR,Y),FR);CX+=50+FR*2;}
        const float TX=CX+34,TW=R.Max.X-24-TX;
        if(TW>120)
        {
            const FString Name=Recap.Bullets.IsEmpty()?FString(TEXT("Sin disparo")):Recap.Bullets.Num()>1?FString::Printf(TEXT("%d balas"),Recap.Bullets.Num()):FString(FHookBulletCardInfo::ForType(Recap.Bullets[0]).Name);
            float Px=50;while(Px>30&&Measure(Name,Pirata(Px)).X>TW)Px-=2;
            TextAt(G,E,L+1,Name,Pirata(Px),FVector2D(TX,Y-Px*.62f),Hex(TEXT("FFF4DE"),A));
        }
        float LY=R.Min.Y+216;
        for(const auto& Line:Recap.Lines){FLinearColor C=Line.Value;C.A=A;float Px=37;while(Px>26&&Measure(Line.Key,Barlow(Px,600)).X>W-60)Px-=1;TextAt(G,E,L+1,Line.Key,Barlow(Px,600),FVector2D(X+30,LY),C);LY+=46;}
    }
