    // Rediseño v1, etapa 2: rivales de cuerpo entero detrás de la mesa, placas sobre el borde y flecha de objetivo.
    // Solo presentación: lee el estado público del duelo y no cambia reglas, decisiones ni aleatoriedad.
    struct FHocCast {const TCHAR* Key;const TCHAR* Name;float Height;float CanvasAspect;float FigureFraction;bool bFeminine;};
    // Proporciones del lienzo con margen (Scripts/generate_rival_figures.py, PAD 120).
    static const FHocCast& CastInfo(int32 Index)
    {
        static const FHocCast Cast[]={
            {TEXT("gatlia"),TEXT("Carina"),1290.f,.5982f,.8044f,true},
            {TEXT("lecler"),TEXT("Lecler"),1344.f,.5852f,.8052f,false},
            {TEXT("outlaw"),TEXT("Zhakid"),1310.f,.6542f,.8052f,false},
            {TEXT("tmat8"),TEXT("FILO"),1250.f,.7739f,.7897f,false},
            {TEXT("veyra"),TEXT("Feliciti"),1390.f,.6797f,.8039f,true}};
        return Cast[FMath::Clamp(Index,0,4)];
    }
    // Tu pistolero (se elige en "Elige tu pistolero", etapa 6). En el juego siempre hay sorteo: el menú lo hace al sentarse
    // y "Otra ronda" conserva la misma mesa. El orden fijo de abajo solo lo usan los escenarios QA (RivalShuffle vacío).
    int32 LocalCast=0;
    int32 RivalCast(int32 P) const
    {
        const int32 Order[]={1,3,4,2,0};TArray<int32> Free;
        // Etapa 6: al sentarse desde el menú, los bots toman al azar los personajes que no elegiste.
        if(RivalShuffle.Num()==4&&!RivalShuffle.Contains(LocalCast))Free=RivalShuffle;
        else for(int32 C:Order)if(C!=LocalCast)Free.Add(C);
        Free.Add(LocalCast); // con 5 rivales uno repite tu personaje
        return Free[FMath::Clamp(P-1,0,Free.Num()-1)];
    }
    int32 CastOf(int32 P) const {return P==0?LocalCast:RivalCast(P);}
    FString OutLabel(int32 P) const {return CastInfo(FMath::Clamp(CastOf(P),0,4)).bFeminine?TEXT("ELIMINADA"):TEXT("ELIMINADO");}
    FString Who(int32 P) const {return P==0?FString(TEXT("Tú")):FString(CastInfo(RivalCast(P)).Name);}
    // Las reglas nombran a los bots "Bot N"; la mesa muestra su personaje.
    FString CastNames(const FString& Text) const
    {
        FString Out=Text;
        // El registro llama "Tu personaje" al jugador local; se pasa a "Tú" para conjugarlo abajo ("Juegas", "Recibes").
        Out.ReplaceInline(TEXT("Tu personaje"),TEXT("Tú"),ESearchCase::CaseSensitive);
        for(int32 P=FMath::Max(1,Duel.PlayerCount-1);P>=1;--P)Out.ReplaceInline(*FString::Printf(TEXT("Bot %d"),P),CastInfo(RivalCast(P)).Name,ESearchCase::CaseSensitive);
        // El estado del duelo usa "Tú" como nombre en tercera persona ("apunta a Tú", "Tú recibe"); aquí se conjuga.
        Out.ReplaceInline(TEXT(" a Tú"),TEXT(" a ti"),ESearchCase::CaseSensitive);
        Out.ReplaceInline(TEXT("(Tú apunta "),TEXT("(apuntas "),ESearchCase::CaseSensitive);
        Out.ReplaceInline(TEXT("(Tú se lleva "),TEXT("(te llevas "),ESearchCase::CaseSensitive);
        Out.ReplaceInline(TEXT(" de Tú"),TEXT(" de ti"),ESearchCase::CaseSensitive);
        static const TCHAR* Verbs[][2]={{TEXT("recibe"),TEXT("Recibes")},{TEXT("roba"),TEXT("Robas")},{TEXT("descarta"),TEXT("Descartas")},
            {TEXT("cura"),TEXT("Curas")},{TEXT("queda"),TEXT("Quedas")},{TEXT("juega"),TEXT("Juegas")},{TEXT("revela"),TEXT("Revelas")},
            {TEXT("lanza"),TEXT("Lanzas")},{TEXT("elige"),TEXT("Eliges")},{TEXT("toma"),TEXT("Tomas")},{TEXT("evita"),TEXT("Evitas")},{TEXT("bloquea"),TEXT("Bloqueas")},{TEXT("pierde"),TEXT("Pierdes")}};
        for(const auto& V:Verbs)
        {
            const FString From=FString::Printf(TEXT("Tú %s"),V[0]);
            if(Out.StartsWith(From,ESearchCase::CaseSensitive))Out=V[1]+Out.Mid(From.Len());
            Out.ReplaceInline(*(TEXT(". ")+From),*(FString(TEXT(". "))+V[1]),ESearchCase::CaseSensitive);
        }
        return Out;
    }
    // Línea del registro tal como se muestra, con el contexto que el texto suelto no tiene. Vacía = no se muestra.
    FString EventLine(int32 I) const
    {
        if(!Duel.Events.IsValidIndex(I))return FString();
        const FHookMatchEvent& Ev=Duel.Events[I];
        // La congelación se anuncia en segunda persona aunque el congelado sea un rival; el robo justo antes dice quién es.
        if(Ev.Text.StartsWith(TEXT("Robas 1 carta y pierdes este turno"))&&Duel.Events.IsValidIndex(I-1))
        {
            FString Who,Rest;
            if(Duel.Events[I-1].Text.Split(TEXT(" roba "),&Who,&Rest)&&Who!=TEXT("Tu personaje"))
            {
                bool bFem=false;
                for(int32 P=1;P<Duel.PlayerCount;++P)if(Who==FString::Printf(TEXT("Bot %d"),P))bFem=CastInfo(RivalCast(P)).bFeminine;
                return FString::Printf(TEXT("%s estaba %s: roba 1 carta y pierde este turno. La congelación termina."),*CastNames(Who),bFem?TEXT("congelada"):TEXT("congelado"));
            }
        }
        // "X recibe 1 herida." repite la herida que ya anotó "X recibe 1 herida · n/4." en el mismo disparo.
        if(Ev.Kind==TEXT("EFECTO")&&Ev.Text.EndsWith(TEXT(" recibe 1 herida.")))
        {
            FString Who=Ev.Text.LeftChop(FCString::Strlen(TEXT(" recibe 1 herida.")));if(Who==TEXT("Tú"))Who=TEXT("Tu personaje");
            for(int32 K=I-1;K>=FMath::Max(0,I-8);--K)
            {
                const FHookMatchEvent& Prev=Duel.Events[K];if(Prev.Kind==TEXT("TURNO"))break;
                if(Prev.Kind==TEXT("DAÑO")&&Prev.Text.StartsWith(Who+TEXT(" recibe 1 herida ·")))return FString();
            }
        }
        if(Ev.Kind==TEXT("RESUELVE"))return FString::Printf(TEXT("Se resuelve %s."),*Ev.Text);
        return CastNames(Ev.Text);
    }
    int32 RivalCount() const {return FMath::Clamp(Duel.PlayerCount-1,0,5);}
    static float TableEdgeY(float X)
    {
        // Borde superior de la elipse de madera: x -336, y 936, 4512 x 1968.
        const float U=(X-1920.f)/2256.f;return 1920.f-984.f*FMath::Sqrt(FMath::Max(0.f,1.f-U*U));
    }
    struct FRivalSeat {float CX=1920,Scale=1,Height=1300,Top=0,EdgeY=936;int32 Cast=1,Sort=1;};
    FRivalSeat RivalSeat(int32 P) const
    {
        FRivalSeat S;const int32 N=FMath::Max(1,RivalCount()),I=FMath::Clamp(P-1,0,N-1);
        // Con 5 rivales el arco se abre (x 300 a 3540) y las figuras se achican hacia los extremos para no taparse.
        // El historial es un cajón que se superpone un momento (16/12/2026): los rivales ya no se mueven al abrirlo.
        const float Left=N>=5?300.f:480.f,Span=N>=5?3240.f:2880.f;
        S.CX=N==1?1920.f:Left+Span*(I+.5f)/N;
        S.Scale=N>=5?(I==0||I==N-1?.8f:I==N/2?.9f:.86f):1.f;
        S.Cast=RivalCast(P);S.Height=CastInfo(S.Cast).Height*S.Scale;
        S.EdgeY=TableEdgeY(S.CX);S.Top=S.EdgeY-.645f*S.Height;
        S.Sort=FMath::Clamp(5-FMath::Abs(2*I-(N-1))/2,1,5);
        return S;
    }
    static constexpr float PlateTop=970.f;
    // Fuentes del rediseño (OFL). Si los .ttf aún no están en Content/HookOrCrook/Fonts se usan las de respaldo.
    TSharedPtr<const FCompositeFont> PirataComposite,BarlowSemiComposite,BarlowBoldComposite,BarlowMediumComposite;
    void LoadRedesignFonts()
    {
        auto Load=[](const TCHAR* File)->TSharedPtr<const FCompositeFont>
        {
            const FString Path=FPaths::ProjectContentDir()/TEXT("HookOrCrook/Fonts")/File;
            if(!FPaths::FileExists(Path))return nullptr;
            return MakeShared<FCompositeFont>(FName(File),Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        };
        PirataComposite=Load(TEXT("PirataOne-Regular.ttf"));
        BarlowMediumComposite=Load(TEXT("BarlowCondensed-Medium.ttf"));
        BarlowSemiComposite=Load(TEXT("BarlowCondensed-SemiBold.ttf"));
        BarlowBoldComposite=Load(TEXT("BarlowCondensed-Bold.ttf"));
    }
    // Tamaños en unidades de diseño (px a 3840); Slate usa puntos (px * 0,75).
    FSlateFontInfo Pirata(float DesignPx) const
    {
        if(PirataComposite.IsValid())return FSlateFontInfo(PirataComposite,DesignPx*.75f);
        FSlateFontInfo F=CounterFont;F.Size=DesignPx*.75f;return F;
    }
    FSlateFontInfo Barlow(float DesignPx,int32 Weight=600) const
    {
        const TSharedPtr<const FCompositeFont>& C=Weight>=700?BarlowBoldComposite:Weight>=600?BarlowSemiComposite:BarlowMediumComposite;
        if(C.IsValid())return FSlateFontInfo(C,DesignPx*.75f);
        return FCoreStyle::GetDefaultFontStyle(Weight>=700?"Bold":"Regular",DesignPx*.75f);
    }
    static FLinearColor Hex(const TCHAR* H,float A=1.f){FLinearColor C=FLinearColor::FromSRGBColor(FColor::FromHex(H));C.A=A;return C;}
    static FVector2D Measure(const FString& T,const FSlateFontInfo& F){return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T,F);}
    static void TextAt(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& T,const FSlateFontInfo& F,FVector2D TopLeft,FLinearColor C)
    {FSlateDrawElement::MakeText(E,L,G.ToPaintGeometry(Measure(T,F),FSlateLayoutTransform(TopLeft)),T,F,ESlateDrawEffect::None,C);}

    // --- Figuras 3D (planos translúcidos en z 2, entre el fondo y la mesa) ---
    TArray<TWeakObjectPtr<AStaticMeshActor>> RivalActors;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> RivalMaterials;
    TArray<int32> RivalActorCast;
    TStrongObjectPtr<UMaterialInterface> RivalMaterial;
    TStrongObjectPtr<UStaticMesh> RivalPlane;
    TArray<TStrongObjectPtr<UTexture2D>> RivalTextures,RivalGlowTextures;
    void LoadRivalAssets()
    {
        RivalMaterial.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/Redesign/M_RivalFigure.M_RivalFigure")));
        RivalPlane.Reset(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
        for(int32 C=0;C<5;++C)
        {
            const FString Key=CastInfo(C).Key;
            RivalTextures.Emplace(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Rivals/T_Rival_%s.T_Rival_%s"),*Key,*Key)));
            RivalGlowTextures.Emplace(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Rivals/T_Rival_%s_Glow.T_Rival_%s_Glow"),*Key,*Key)));
        }
        LoadRedesignFonts();
    }
    void HideRivalFigures(){for(auto& A:RivalActors)if(A.IsValid())A->SetActorHiddenInGame(true);}
    void SyncRivalFigures()
    {
        if(!Controller.IsValid()||!RivalMaterial.IsValid()||!RivalPlane.IsValid())return;
        if(MenuScreen!=0){HideRivalFigures();return;}
        UWorld* World=Controller->GetWorld();if(!World)return;
        while(RivalActors.Num()<6){RivalActors.Add(nullptr);RivalMaterials.Add(nullptr);RivalActorCast.Add(INDEX_NONE);}
        // El sexto plano eres tú: solo aparece en el duelo (DuelViewUi.inl).
        for(int32 I=0;I<6;++I)
        {
            const int32 P=I==5?LocalPlayer:I+1;
            if(I==5?DuelIn[P]<=0:I>=RivalCount()){if(RivalActors[I].IsValid())RivalActors[I]->SetActorHiddenInGame(true);continue;}
            if(!RivalActors[I].IsValid())
            {
                FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                AStaticMeshActor* Actor=World->SpawnActor<AStaticMeshActor>(FVector(0,0,2),FRotator(0,90,0),Params);
                if(!Actor)continue;
                UStaticMeshComponent* Mesh=Actor->GetStaticMeshComponent();
                Mesh->SetMobility(EComponentMobility::Movable);Mesh->SetStaticMesh(RivalPlane.Get());
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);
                UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(RivalMaterial.Get(),Actor);Mesh->SetMaterial(0,Mid);
                RivalActors[I]=Actor;RivalMaterials[I]=Mid;RivalActorCast[I]=INDEX_NONE;
            }
            FRivalSeat S=DuelSeat(P,RivalSeat(P));const FHocCast& C=CastInfo(S.Cast);const float Hit=DuelHitAge(P);
            if(Hit>=0&&Hit<.5f)S.CX+=FMath::Sin(Hit*62.f)*26.f*(1-Hit/.5f); // golpe de la bala
            UMaterialInstanceDynamic* Mid=RivalMaterials[I].Get();AStaticMeshActor* Actor=RivalActors[I].Get();
            if(!Mid||!Actor)continue;
            if(RivalActorCast[I]!=S.Cast&&RivalTextures.IsValidIndex(S.Cast))
            {Mid->SetTextureParameterValue(TEXT("Figure"),RivalTextures[S.Cast].Get());Mid->SetTextureParameterValue(TEXT("Glow"),RivalGlowTextures[S.Cast].Get());RivalActorCast[I]=S.Cast;}
            const float CanvasH=S.Height/C.FigureFraction,CanvasW=CanvasH*C.CanvasAspect;
            const FVector2D Center(S.CX,S.Top+S.Height*.5f);
            Actor->SetActorLocationAndRotation(FVector(1080.f-Center.Y,Center.X-1920.f,2.f),FRotator(0,90,0));
            Actor->SetActorScale3D(FVector(CanvasW/100.f*DuelMirror(P),CanvasH/100.f,1));
            Actor->GetStaticMeshComponent()->SetTranslucentSortPriority(S.Sort);
            Actor->SetActorHiddenInGame(false);
            // Estados visuales: eliminado gris al 50 %, turno algo más iluminado, objetivo con contorno rojo.
            const bool Alive=!bDuel||Duel.Alive(P);
            const bool Dimmed=TableAiming()&&!AimAllowed(P);
            const bool AimFocus=TableAiming()&&AimAllowed(P)&&(AimAt(AimMouse)==P||PickedAim()==P);
            // En el duelo, contorno rojo para quien ataca y azul para quien se defiende; los testigos quedan en penumbra.
            const bool Dueling=DuelZoom>.3f;const bool Target=Dueling?P==DuelAtt&&P!=DuelDef&&DuelIn[P]>.3f:IsMarkedTarget(P);
            const bool Defends=Dueling&&P==DuelDef&&Alive&&DuelIn[P]>.3f;
            // El velo del duelo (SyncVeil) cae también sobre las dos figuras: se les devuelve la luz que quita.
            const float Veil=1.f-VeilAlpha();
            float Brightness=1.f;if(!Alive)Brightness=.5f;else if(Dimmed)Brightness=.45f;else if(bDuel&&Duel.Active==P)Brightness=1.14f;
            if(DuelZoom>0)Brightness=FMath::Lerp(FMath::Lerp(Brightness,Alive?.5f:.3f,DuelEase()),(Alive?1.f:.5f)/Veil,DuelSmooth(DuelIn[P]));
            if(Hit>=0&&Hit<.35f)Brightness+=1.1f*(1-Hit/.35f)/Veil;
            Mid->SetScalarParameterValue(TEXT("Brightness"),Brightness);
            Mid->SetScalarParameterValue(TEXT("Desaturation"),Alive?0.f:1.f);
            const float Pulse=.85f+.15f*FMath::Sin(float(AnimationTime)*3.f);
            Mid->SetScalarParameterValue(TEXT("GlowStrength"),Target||Defends?.55f*Pulse:AimFocus?.5f:0.f);
            Mid->SetVectorParameterValue(TEXT("GlowColor"),Defends?FLinearColor(.03f,.36f,1.f,1)*(1.f/Veil):Target?FLinearColor(1.f,.045f,.028f,1)*(Dueling?1.f/Veil:1.f):FLinearColor(1.f,.62f,.14f,1));
        }
    }
    // Fases en las que el objetivo elegido se marca en la mesa.
    bool ShowTargetMarks() const
    {
        if(!bDuel||TableAiming())return false;
        // @#$%! alcanza a todos: desde que se revela no hay un objetivo que señalar.
        if(Duel.BulletType==2&&!Duel.bSecondary&&!Duel.bSnakeDamage&&Duel.Phase!=EHookDuelPhase::ExtraShot)return false;
        switch(Duel.Phase){case EHookDuelPhase::AwaitTurn:case EHookDuelPhase::StartStates:case EHookDuelPhase::ChooseTarget:case EHookDuelPhase::Result:case EHookDuelPhase::Finished:return false;default:return true;}
    }
    bool IsMarkedTarget(int32 P) const
    {
        const int32 Source=Duel.bSecondary?Duel.BiteChooser:Duel.Active;
        return ShowTargetMarks()&&P>0&&Duel.Target==P&&Duel.Alive(P)&&Duel.Valid(Source)&&Source!=P;
    }

    // --- Placas ---
    FSlateRoundedBoxBrush PlateBrush{Hex(TEXT("1B0D09"),.9f),14.f,Hex(TEXT("7A5A2E")),3.f};
    FSlateRoundedBoxBrush PlateTurnBrush{Hex(TEXT("1B0D09"),.92f),14.f,Hex(TEXT("E8B84A")),5.f};
    FSlateRoundedBoxBrush PlateTargetBrush{Hex(TEXT("2A0B08"),.94f),14.f,Hex(TEXT("FF4A32")),5.f};
    FSlateRoundedBoxBrush PlateDefendBrush{Hex(TEXT("08161F"),.94f),14.f,Hex(TEXT("3FA9FF")),5.f};
    FSlateRoundedBoxBrush PlateSideBrush{Hex(TEXT("241A06"),.94f),14.f,Hex(TEXT("FFD23F")),5.f};
    FString TargetPlateLabel(int32 P) const
    {
        if(IsMarkedTarget(P))return TEXT("OBJETIVO");
        const int32 N=SideTargetNumber(P);return N?FString::Printf(TEXT("OBJETIVO %d"),N):FString();
    }
    FSlateRoundedBoxBrush PlateAimBrush{Hex(TEXT("1B0D09"),.9f),14.f,Hex(TEXT("4FB8C9")),3.f};
    FSlateRoundedBoxBrush PlateAimFocusBrush{Hex(TEXT("1B0D09"),.94f),14.f,Hex(TEXT("FFCF6A")),5.f};
    FSlateRoundedBoxBrush GlowBrush{FLinearColor::White,40.f};
    // MakeBox no aplica el relleno del pincel: se pasa como tinte (el borde sí sale del pincel).
    static FLinearColor Fill(const FSlateBrush& B,float Alpha=1.f){FLinearColor C=B.TintColor.GetSpecifiedColor();C.A*=Alpha;return C;}
    FSlateRoundedBoxBrush WoundFullBrush{Hex(TEXT("C2321F")),19.f,Hex(TEXT("3A0D08")),4.f};
    FSlateRoundedBoxBrush WoundEmptyBrush{Hex(TEXT("140906")),19.f,Hex(TEXT("8A6A3E")),5.f};
    FSlateRoundedBoxBrush PillPoisonBrush{Hex(TEXT("0F2A1A")),28.f,Hex(TEXT("4FBF6A")),3.f};
    FSlateRoundedBoxBrush PillFrozenBrush{Hex(TEXT("0B2230")),28.f,Hex(TEXT("7FD3FF")),3.f};
    FSlateRoundedBoxBrush PillNoTargetBrush{Hex(TEXT("2A1E08")),28.f,Hex(TEXT("E8B84A")),3.f};
    struct FPill {FString Label;int32 Icon;const FSlateBrush* Brush;FLinearColor Color;};
    TArray<FPill> RivalPills(int32 P) const
    {
        TArray<FPill> Out;if(!bDuel||!Duel.Alive(P))return Out;
        const bool F=CastInfo(CastOf(P)).bFeminine;
        if(Duel.Poison[P])Out.Add({F?TEXT("ENVENENADA"):TEXT("ENVENENADO"),4,&PillPoisonBrush,Hex(TEXT("9BE3AD"))});
        if(Duel.Frozen[P]>0)Out.Add({F?TEXT("CONGELADA"):TEXT("CONGELADO"),1,&PillFrozenBrush,Hex(TEXT("7FD3FF"))});
        if(Duel.NoTarget[P])Out.Add({TEXT("NO TARGET"),3,&PillNoTargetBrush,Hex(TEXT("E8B84A"))});
        return Out;
    }
    FString CardsLabel(int32 P) const
    {
        const int32 N=bDuel?(PlayerView.CardCounts.IsValidIndex(P)?PlayerView.CardCounts[P]:0):5;
        return FString::Printf(TEXT("%d %s"),N,N==1?TEXT("carta"):TEXT("cartas"));
    }
    FSlateFontInfo SpacedBarlow(float Px,int32 Weight) const {FSlateFontInfo F=Barlow(Px,Weight);F.LetterSpacing=140;return F;}
    // Rectángulo de la placa en unidades de diseño (calcula el mismo tamaño que se dibuja).
    FBox2D RivalPlateRect(int32 P) const
    {
        const FRivalSeat S=RivalSeat(P);const bool Alive=!bDuel||Duel.Alive(P);
        const FString Label=TargetPlateLabel(P);const bool Target=!Label.IsEmpty();
        float W=Measure(Who(P),Pirata(67)).X;
        const float RowW=Alive?4*38.f+3*14.f+24.f+Measure(CardsLabel(P),Barlow(41,600)).X:Measure(OutLabel(P),SpacedBarlow(41,700)).X;
        W=FMath::Max(W,RowW);
        float PillW=0;const TArray<FPill> Pills=RivalPills(P);
        for(const FPill& Pill:Pills)PillW+=Measure(Pill.Label,SpacedBarlow(34,700)).X+38+48+14;
        W=FMath::Max(W,PillW-14);
        if(Target)W=FMath::Max(W,Measure(Label,SpacedBarlow(34,700)).X);
        float H=24+(Target?34*1.25f+8:0)+67*1.05f+14+(Alive?46:56)+(Pills.IsEmpty()?0:14+58)+24;
        W+=86;
        // 21/12/2026 (pedido del usuario): la placa sube hasta la cintura de cada personaje, debajo de su mira,
        // en vez de ir en una fila recta sobre el paño.
        const float Top=FMath::Min(PlateTop,S.Top+.46f*S.Height);
        return FBox2D(FVector2D(S.CX-W*.5f,Top),FVector2D(S.CX+W*.5f,Top+H));
    }
    // Cada herida recibida es el token de herida (calavera, SourceArt/Tokens/wound_token.png), un poco mayor que el hueco
    // vacío para que se lea; si falta la textura, el círculo rojo de antes.
    void DrawWoundRow(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D TopLeft,int32 Wounds,float Size=38.f,float Gap=14.f) const
    {
        const bool Token=WoundTokenBrush.GetResourceObject()!=nullptr;
        for(int32 I=0;I<4;++I)
        {
            const FVector2D Slot=TopLeft+FVector2D(I*(Size+Gap),0);
            if(I<Wounds&&Token)
            {
                const float T=Size*1.3f;const FVector2D C=Slot+FVector2D(Size,Size)*.5f;
                FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(T,T),FSlateLayoutTransform(C-FVector2D(T,T)*.5f)),&WoundTokenBrush,ESlateDrawEffect::None,FLinearColor::White);
                continue;
            }
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(Size,Size),FSlateLayoutTransform(Slot)),I<Wounds?&WoundFullBrush:&WoundEmptyBrush,ESlateDrawEffect::None,Fill(I<Wounds?WoundFullBrush:WoundEmptyBrush));
        }
    }
    void DrawRivals(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const int32 Hover=TableAiming()?AimAt(AimMouse):INDEX_NONE;
        for(int32 P=1;P<=RivalCount();++P)
        {
            const FBox2D R=RivalPlateRect(P);const FVector2D Pos=R.Min,Size=R.GetSize();
            const bool Alive=!bDuel||Duel.Alive(P);
            const bool Target=IsMarkedTarget(P);const FString Label=TargetPlateLabel(P);const bool Side=!Target&&!Label.IsEmpty();
            const bool Turn=bDuel&&Alive&&Duel.Active==P&&!Target&&!Side;
            const bool Aim=TableAiming()&&AimAllowed(P),AimFocus=Aim&&(Hover==P||PickedAim()==P);
            const bool Dim=TableAiming()&&!AimAllowed(P);
            if(Target||Side||AimFocus)
                for(int32 K=5;K>=1;--K)
                {
                    const FVector2D Grow(K*9.f,K*9.f);FLinearColor C=Target?Hex(TEXT("FF3B2E")):Side?Hex(TEXT("FFC21A")):Hex(TEXT("FFCF6A"));C.A=.075f;
                    FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size+Grow*2,FSlateLayoutTransform(Pos-Grow)),&GlowBrush,ESlateDrawEffect::None,C);
                }
            const FSlateBrush* Brush=Target?&PlateTargetBrush:Side?&PlateSideBrush:AimFocus?&PlateAimFocusBrush:Aim?&PlateAimBrush:Turn?&PlateTurnBrush:&PlateBrush;
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(Size,FSlateLayoutTransform(Pos)),Brush,ESlateDrawEffect::None,Fill(*Brush,Dim?.6f:1.f));
            const float Fade=Dim?.5f:1.f;
            float Y=Pos.Y+24;
            auto Centered=[&](const FString& T,const FSlateFontInfo& F,FLinearColor C,float LineH)
            {const FVector2D S=Measure(T,F);C.A*=Fade;TextAt(G,E,L+2,T,F,FVector2D(R.GetCenter().X-S.X*.5f,Y+(LineH-S.Y)*.5f),C);Y+=LineH;};
            if(!Label.IsEmpty()){Centered(Label,SpacedBarlow(34,700),Target?Hex(TEXT("FF8A70")):Hex(TEXT("FFE07A")),34*1.25f);Y+=8;}
            Centered(Who(P),Pirata(67),Alive?Hex(TEXT("F3E6CF")):Hex(TEXT("C9B391")),67*1.05f);
            Y+=14;
            if(Alive)
            {
                const FSlateFontInfo CardsFont=Barlow(41,600);const FString Cards=CardsLabel(P);
                const float RowW=4*38.f+3*14.f+24.f+Measure(Cards,CardsFont).X,X0=R.GetCenter().X-RowW*.5f;
                DrawWoundRow(G,E,L+2,FVector2D(X0,Y+4),bDuel?Duel.Wounds[P]:0);
                FLinearColor CardsColor=Hex(TEXT("E8D6B8"));CardsColor.A*=Fade;
                TextAt(G,E,L+2,Cards,CardsFont,FVector2D(X0+4*38.f+3*14.f+24.f,Y+(46-Measure(Cards,CardsFont).Y)*.5f),CardsColor);
                Y+=46;
            }
            else{Y+=6;Centered(OutLabel(P),SpacedBarlow(41,700),Hex(TEXT("C2321F")),50);}
            const TArray<FPill> Pills=RivalPills(P);
            if(!Pills.IsEmpty())
            {
                Y+=14;const FSlateFontInfo PillFont=SpacedBarlow(34,700);
                float Total=-14;for(const FPill& Pill:Pills)Total+=Measure(Pill.Label,PillFont).X+38+48+14;
                float X=R.GetCenter().X-Total*.5f;
                for(const FPill& Pill:Pills)
                {
                    const float PW=Measure(Pill.Label,PillFont).X+38+48;
                    FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(FVector2D(PW,58),FSlateLayoutTransform(FVector2D(X,Y))),Pill.Brush,ESlateDrawEffect::None,Fill(*Pill.Brush));
                    SignalIcon(G,E,L+3,FVector2D(X+24+19,Y+29),Pill.Icon,Pill.Color,13);
                    TextAt(G,E,L+3,Pill.Label,PillFont,FVector2D(X+24+38+10,Y+(58-Measure(Pill.Label,PillFont).Y)*.5f),Pill.Color);
                    X+=PW+14;
                }
                Y+=58;
            }
            if(bDuel&&Duel.bBlocked&&Duel.Target==P)SignalIcon(G,E,L+3,FVector2D(R.Max.X+40,R.Min.Y+50),2,FLinearColor(.5f,.9f,1,1),26);
        }
    }
    // Puntos de anclaje de la flecha: tu retrato o el lado de la placa que mira hacia el otro extremo.
    FVector2D ArrowAnchor(int32 P,FVector2D Toward) const
    {
        if(P==0)return LocalAnchor()+FVector2D(0,-PortraitRadius-14);
        const FBox2D R=RivalPlateRect(P);const FVector2D C=R.GetCenter();
        if(Toward.X<R.Min.X-40)return FVector2D(R.Min.X-6,C.Y);
        if(Toward.X>R.Max.X+40)return FVector2D(R.Max.X+6,C.Y);
        return FVector2D(C.X,Toward.Y>C.Y?R.Max.Y+6:R.Min.Y-6);
    }
    FVector2D PlateAnchorTop(int32 P) const {const FBox2D R=RivalPlateRect(P);return FVector2D(R.GetCenter().X,R.Min.Y);}
    // Miras de objetivo (16/12/2026, pedido del usuario): sustituyen a la flecha.
    // Roja sobre el objetivo principal y amarilla sobre los secundarios (Bullseyes, Trick Shot...).
    FVector2D TargetMarkCenter(int32 P) const
    {
        if(P==0)return LocalAnchor();
        const FRivalSeat S=RivalSeat(P);return FVector2D(S.CX,S.Top+.30f*S.Height);
    }
    // Tamaño del aro principal: el diseño "Mesa de juego · tu turno" usa r=70 en 1600 px (168 en 3840).
    float TargetMarkRadius(int32 P) const {return P==0?PortraitRadius*.62f:168.f*RivalSeat(P).Scale;}
    // Diseño de "Concepto visual / Main" (16/12/2026): principal roja con aro discontinuo dorado,
    // cruces y esquinas doradas; secundaria amarilla al 75 % con aro discontinuo crema.
    void DrawCrosshair(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D C,float R,bool bPrimary,float Age,float Alpha=1.f) const
    {
        const float In=FMath::Clamp(Age/.25f,0.f,1.f),Ease=1-FMath::Pow(1-In,3.f);
        Alpha*=In;if(Alpha<=0)return;
        // R es el aro de r=70 del diseño; todo lo demás se mide en esa escala (U = 1 px del diseño).
        const float U=(bPrimary?R:R*.75f)/70.f*(1.25f-.25f*Ease);
        const FLinearColor Main=bPrimary?Hex(TEXT("FF4A32")):Hex(TEXT("FFD23F")),GlowC=bPrimary?Hex(TEXT("FF3B2E")):Hex(TEXT("FFC21A"));
        const FLinearColor Cream=Hex(TEXT("FFF1D6")),Brass=Hex(TEXT("E8B84A"));
        auto A=[&](FLinearColor X,float K=1.f){X.A*=K*Alpha;return X;};
        const float Spin=FMath::DegreesToRadians(45.f*(1-Ease));
        auto Dir=[&](float Deg){const float Rad=FMath::DegreesToRadians(Deg)+Spin;return FVector2D(FMath::Cos(Rad),FMath::Sin(Rad));};
        // Resplandor (drop-shadow de color) y contorno oscuro de 2 px para que se lea sobre cualquier figura.
        for(int32 K=0;K<3;++K)SignalCircle(G,E,L,C,70*U,A(GlowC,.12f),(5+4.f*(3-K))*U);
        auto Ring=[&](float Rad,FLinearColor Col,float W,int32 Layer){W*=.7f;SignalCircle(G,E,Layer,C,Rad*U,A(FLinearColor(0,0,0,1),.55f),(W+2.5f)*U);SignalCircle(G,E,Layer+1,C,Rad*U,Col,W*U);};
        auto Tick=[&](float Deg,float R0,float R1,FLinearColor Col,float W,int32 Layer,bool bShadow=true)
        {
            const FVector2D D=Dir(Deg);W*=.7f;
            if(bShadow)SignalLines(G,E,Layer,{C+D*R0*U,C+D*R1*U},A(FLinearColor(0,0,0,1),.55f),(W+2.5f)*U);
            SignalLines(G,E,Layer+1,{C+D*R0*U,C+D*R1*U},Col,W*U);
        };
        // Aro exterior discontinuo (7 de trazo, 9 de hueco en r=90), girando despacio.
        {
            const float Turn=FMath::Fmod(float(AnimationTime)*12.f,360.f);
            const FLinearColor Dash=bPrimary?A(Brass,.9f):A(Cream,.7f);
            for(int32 K=0;K<35;++K)
            {
                const float D0=Turn+K*(360.f/35.f);
                const FVector2D P0=C+Dir(D0)*90*U,P1=C+Dir(D0+4.5f)*90*U;
                SignalLines(G,E,L+3,{P0,P1},A(FLinearColor(0,0,0,1),.45f),3.f*U);
                SignalLines(G,E,L+4,{P0,P1},Dash,1.6f*U);
            }
        }
        Ring(70,A(Main),bPrimary?5:6,L+1);
        Ring(30,A(Main),bPrimary?2.5f:3,L+1);
        for(int32 K=0;K<4;++K){Tick(K*90.f,46,98,A(Main),bPrimary?4:5,L+1);}
        if(bPrimary)
        {
            for(int32 K=0;K<4;++K)Tick(K*90.f,8,16,A(Cream),2,L+3,false);
            // Esquinas doradas en las diagonales, apuntando hacia dentro.
            for(int32 K=0;K<4;++K)
            {
                const FVector2D D=Dir(45.f+K*90.f),N(-D.Y,D.X);const FVector2D Tip=C+D*86*U,Base=C+D*96*U;
                SignalLines(G,E,L+3,{Tip,Base+N*5*U,Base-N*5*U,Tip},A(Brass),3.5f*U);
            }
        }
        SignalCircle(G,E,L+4,C,(bPrimary?2.f:2.3f)*U,A(Cream),(bPrimary?3.5f:4.f)*U);
    }
    // Objetivo principal: el mismo que marca la placa roja. Secundarios: el resto de objetivos de la bala.
    int32 MainMarkedTarget() const
    {
        const int32 Source=Duel.bSecondary?Duel.BiteChooser:Duel.Active;
        if(!ShowTargetMarks()||!Duel.Valid(Duel.Target)||!Duel.Alive(Duel.Target)||!Duel.Valid(Source)||Source==Duel.Target)return INDEX_NONE;
        return Duel.Target;
    }
    TArray<int32> SideMarkedTargets() const
    {
        TArray<int32> Out;if(!ShowTargetMarks())return Out;
        const int32 Main=MainMarkedTarget();
        if(Duel.Valid(Duel.Primary)&&Duel.Primary!=Main&&Duel.Alive(Duel.Primary))Out.Add(Duel.Primary);
        for(int32 P:Duel.Targets)if(P!=Main&&Duel.Valid(P)&&Duel.Alive(P))Out.AddUnique(P);
        return Out;
    }
    int32 SideTargetNumber(int32 P) const {const int32 I=SideMarkedTargets().IndexOfByKey(P);return I==INDEX_NONE?0:I+2;}
    void DrawTargetArrow(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!ShowTargetMarks()||InspectSlot!=INDEX_NONE||bPauseMenu||bShowHelp)return;
        const int32 Main=MainMarkedTarget();const float Age=float(AnimationTime-AimChanged);
        for(int32 P:SideMarkedTargets())DrawCrosshair(G,E,L,TargetMarkCenter(P),TargetMarkRadius(P),false,Age);
        if(Main!=INDEX_NONE)DrawCrosshair(G,E,L+5,TargetMarkCenter(Main),TargetMarkRadius(Main),true,Age);
    }
    // Zona de clic de cada rival: figura sobre el borde de la mesa y su placa.
    int32 RivalAt(FVector2D P) const
    {
        int32 Best=INDEX_NONE,BestSort=-1;
        for(int32 R=1;R<=RivalCount();++R)
        {
            const FRivalSeat S=RivalSeat(R);
            const float HalfW=S.Height*.22f;
            const bool OnFigure=P.X>=S.CX-HalfW&&P.X<=S.CX+HalfW&&P.Y>=S.Top&&P.Y<=S.EdgeY;
            const bool OnPlate=RivalPlateRect(R).ExpandBy(10).IsInside(P);
            if((OnFigure||OnPlate)&&(OnPlate?100:S.Sort)>BestSort){Best=R;BestSort=OnPlate?100:S.Sort;}
        }
        return Best;
    }
    FVector2D RivalCenter(int32 P) const {const FRivalSeat S=RivalSeat(P);return FVector2D(S.CX,S.Top+S.Height*.33f);}
