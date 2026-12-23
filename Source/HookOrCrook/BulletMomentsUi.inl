    // Escena a pantalla completa al revelar cada bala (16/12/2026); desde el 22/12/2026 también @#$%!.
    // Solo presentación: entra cuando termina la animación de la mesa, retiene a los bots mientras se ve
    // y se salta con clic o cualquier tecla. "Cámara de duelo" decide cuándo sale y cuánto dura.
    bool bRevealWasBusy=false,bRevealActive=false;
    float RevealArm=-1,RevealAge=0,RevealAlpha=0;
    int32 RevealType=INDEX_NONE,RevealShooter=INDEX_NONE,RevealTarget=INDEX_NONE;
    FSlateRoundedBoxBrush RevealCardBrush{FLinearColor::White,10.f,Hex(TEXT("FFF4DE")),3.f};

    // 21/12/2026 (pedido del usuario): la carta sale del tambor hacia arriba creciendo (RevealRise); cuando llega al
    // tamaño de la escena, la pantalla se arma alrededor; pasado el tiempo de lectura (RevealLength) baja a la pila
    // de descarte (RevealDrop). Mientras tanto la carta 3D de la mesa está oculta (SetRevealOverlay).
    float RevealHoldEnd=0;
    float RevealLength() const {return (DuelCamera==2?1.4f:2.4f)/TableSpeed();}
    float RevealRise() const {return DuelCamera==2?.45f:.7f;}
    float RevealDrop() const {return bRevealToDuel?(DuelCamera==2?.45f:.75f):DuelCamera==2?.35f:.55f;}
    // 22/12/2026 (pedido del usuario): si la bala abre un duelo, la escena no termina y empieza otra. La carta vuela de aquí a su
    // sitio en el duelo mientras el fondo se disuelve sobre la mesa ya acercada. Miss! y @#$%! bajan a la pila de descarte.
    bool bRevealToDuel=false,bRevealExit=false;
    void StartRevealExit()
    {
        bRevealExit=true;bRevealToDuel=InDefenseFlow()&&(Duel.Target==LocalPlayer||DuelCamera!=1);
        if(!bRevealToDuel)return;
        bChainBullet=true;
        LayoutDuelRow(0);DuelZoom=FMath::Max(DuelZoom,.4f); // tapado por la escena: al disolverse, la mesa ya se está acercando
        UE_LOG(LogTemp,Display,TEXT("HOC_REVEAL_MOMENT to_duel type=%d target=%d"),RevealType,Duel.Target);
    }
    // La escena aún tapa la mesa (cuando la carta ya va de salida, lo que venga detrás puede empezar).
    bool RevealCovering() const {return RevealArm>=0||(bRevealActive&&!bRevealExit);}
    bool RevealHolding() const {return RevealArm>=0||bRevealActive;}
    bool RevealShown() const {return bRevealActive&&RevealAlpha>.05f;}
    bool RevealDropping() const {return bRevealActive&&RevealAge>=RevealHoldEnd;}
    // "Solo cuando me afecta": solo las balas que te apuntan a ti.
    bool RevealWanted(int32 Target,int32 Type) const {return DuelCamera!=1||Target==LocalPlayer||Type==2;} // @#$%! te afecta siempre
    void ArmReveal(int32 Type,int32 Shooter,int32 Target,float Delay)
    {
        RevealType=FMath::Clamp(Type,0,9);RevealShooter=Shooter;RevealTarget=Target;RevealArm=FMath::Max(0.f,Delay);bRevealActive=bRevealToDuel=bRevealExit=false;RevealAge=0;
        RevealHoldEnd=RevealRise()+RevealLength();
        UE_LOG(LogTemp,Display,TEXT("HOC_REVEAL_MOMENT armed type=%d shooter=%d target=%d"),RevealType,Shooter,Target);
    }
    // Saltar no corta la escena: la carta sale ya hacia su sitio (en cuanto la carta 3D termina su vuelo).
    void SkipReveal()
    {
        if(!RevealHolding())return;
        UE_LOG(LogTemp,Display,TEXT("HOC_REVEAL_MOMENT skipped type=%d age=%.2f"),RevealType,RevealAge);
        if(RevealArm>=0){RevealArm=-1;bRevealActive=true;RevealAge=0;}
        const bool Flying=Controller.IsValid()&&Controller->IsBulletFlying();
        RevealHoldEnd=FMath::Min(RevealHoldEnd,Flying?FMath::Max(RevealAge+.01f,(float)FHookRevealMotion::Duration+.05f):RevealAge);
    }
    void EndReveal(){bRevealActive=bRevealToDuel=bRevealExit=false;RevealArm=-1;RevealAlpha=0;}
    void TickReveal(float Delta)
    {
        const bool Busy=bDuel&&Controller.IsValid()&&Controller->IsBulletFlying();
        // La escena empieza con la revelación: la carta sale del tambor (antes esperaba a que girara en la mesa).
        if(!bRevealWasBusy&&Busy&&bDuel&&MenuScreen==0&&Duel.Phase!=EHookDuelPhase::Finished)
        {
            const int32 Type=Controller->CurrentBulletType();
            if(Type>=0&&Type<10&&RevealWanted(Duel.Target,Type))ArmReveal(Type,Duel.Active,Duel.Target,0.f);
        }
        bRevealWasBusy=Busy;
        if(!bDuel||MenuScreen!=0){EndReveal();if(Controller.IsValid())Controller->SetRevealOverlay(false);return;}
        if(!bPauseMenu&&!bShowHelp)
        {
            if(RevealArm>=0){RevealArm-=Delta;if(RevealArm<0){bRevealActive=true;RevealAge=0;}}
            if(bRevealActive)
            {
                RevealAge+=Delta;
                // La salida depende de lo que decida el motor, y el motor recibe la bala cuando la carta 3D aterriza.
                if(Duel.Phase==EHookDuelPhase::Revealing&&RevealAge>=RevealHoldEnd)RevealHoldEnd=RevealAge+.01f;
                if(RevealDropping()&&!bRevealExit)StartRevealExit();
                if(RevealAge>=RevealHoldEnd+RevealDrop()||Duel.Phase==EHookDuelPhase::Finished)EndReveal();
            }
        }
        if(bRevealActive)RevealAlpha=FMath::Min(1.f,RevealAlpha+Delta/.06f);
        if(Controller.IsValid())Controller->SetRevealOverlay(RevealHolding()||BulletInPlay());
    }

    // --- Dibujo ---
    static float RevealRnd(int32 I,float Seed){return FMath::Frac(FMath::Sin(I*12.9898f+Seed*78.233f)*43758.5453f);}
    FString RevealKicker() const
    {
        auto Upper=[&](int32 P){return UpperEs(CastInfo(CastOf(P)).Name);};
        const bool HasShooter=Duel.Valid(RevealShooter),HasTarget=Duel.Valid(RevealTarget)&&RevealTarget!=RevealShooter;
        if(HasShooter&&HasTarget)
        {
            if(RevealShooter==LocalPlayer)return (Duel.Active==LocalPlayer?FString(TEXT("TU DISPARO · A ")):FString(TEXT("DESVÍAS LA BALA · A ")))+Upper(RevealTarget);
            if(RevealTarget==LocalPlayer)return FString::Printf(TEXT("%s TE DISPARA"),*Upper(RevealShooter));
            return FString::Printf(TEXT("%s DISPARA A %s"),*Upper(RevealShooter),*Upper(RevealTarget));
        }
        return TEXT("BALA REVELADA");
    }
    void RevealLine(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D A,FVector2D B,FLinearColor C,float W) const
    {TArray<FVector2D> P={A,B};FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),P,ESlateDrawEffect::None,C,true,W);}
    void RevealSquare(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D C,float Size,float Deg,FLinearColor Color) const
    {
        const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(Size,Size),FSlateLayoutTransform(C-FVector2D(Size,Size)*.5f),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(Deg))),FVector2f(.5f,.5f)),White,ESlateDrawEffect::None,Color);
    }
    // Partículas de cada bala alrededor de la carta (centro C). Todo sale de la edad: no guarda estado.
    void DrawRevealParticles(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 Type,FLinearColor Tint,FVector2D C,float Age,float Alpha) const
    {
        auto Col=[&](float White,float A){FLinearColor K=FMath::Lerp(Tint,FLinearColor::White,White);K.A=FMath::Clamp(A,0.f,1.f)*Alpha;return K;};
        switch(Type)
        {
        case 0: // Eat Lead!: chispas que salen disparadas y brasas que suben.
            for(int32 I=0;I<44;++I)
            {
                const float T=FMath::Clamp(Age/.9f-RevealRnd(I,1)*.25f,0.f,1.f);if(T<=0||T>=1)continue;
                const float A=RevealRnd(I,2)*2*PI,R=260+1100*(1-FMath::Pow(1-T,3.f)),Len=70+110*RevealRnd(I,3);
                const FVector2D D(FMath::Cos(A),FMath::Sin(A));RevealLine(G,E,L,C+D*R,C+D*(R+Len),Col(.35f*RevealRnd(I,4),1-T),5+4*RevealRnd(I,5));
            }
            for(int32 I=0;I<26;++I)
            {
                const float Y=2200-FMath::Frac(Age*.22f+RevealRnd(I,6))*2400,X=C.X-900+1800*RevealRnd(I,7)+60*FMath::Sin(Age*2+I);
                RevealSquare(G,E,L,FVector2D(X,Y),8+8*RevealRnd(I,8),Age*90+I*30,Col(.2f,.55f*RevealRnd(I,9)));
            }
            break;
        case 1: // To the Bone!: un rayo atraviesa la pantalla y deja astillas de luz.
        {
            const FVector2D Dir=FVector2D(1,.55f).GetSafeNormal(),Side(-Dir.Y,Dir.X);
            const float Beam=FMath::Clamp(1-FMath::Abs(Age-.28f)/.28f,0.f,1.f);
            if(Beam>0)
            {
                const FVector2D From=C-Dir*2600,To=C+Dir*2600;
                RevealLine(G,E,L,From,To,Col(0,.35f*Beam),90*Beam);RevealLine(G,E,L,From,To,Col(.4f,.7f*Beam),34*Beam);RevealLine(G,E,L,From,To,Col(1,.95f*Beam),10*Beam);
            }
            for(int32 I=0;I<30;++I)
            {
                const float T=FMath::Clamp((Age-.2f)/.8f-RevealRnd(I,1)*.2f,0.f,1.f);if(T<=0||T>=1)continue;
                const float Along=(RevealRnd(I,2)-.5f)*2400,Out=(RevealRnd(I,3)>.5f?1:-1)*(40+520*T*RevealRnd(I,4));
                const FVector2D P=C+Dir*Along+Side*Out;RevealLine(G,E,L,P,P+Side*(Out>0?1:-1)*(30+40*RevealRnd(I,5)),Col(.5f,1-T),5);
            }
            break;
        }
        case 2: // @#$%!: la carta está a punto de reventar; ondas de presión, metralla de chispas y brasas.
            for(int32 I=0;I<3;++I)
            {
                const float T=FMath::Frac(Age*.9f+I/3.f);
                SignalCircle(G,E,L,C,430+900*T,Col(.15f,.55f*(1-T)*FMath::Min(1.f,Age*3)),26*(1-T)+4);
            }
            for(int32 I=0;I<54;++I)
            {
                const float T=FMath::Frac(Age*(.8f+.5f*RevealRnd(I,1))+RevealRnd(I,2)),A=RevealRnd(I,3)*2*PI,R=380+1000*T;
                const FVector2D D(FMath::Cos(A),FMath::Sin(A));RevealLine(G,E,L,C+D*R,C+D*(R+50+120*RevealRnd(I,4)),Col(.6f*RevealRnd(I,5),(1-T)*FMath::Min(1.f,Age*4)),4+5*RevealRnd(I,6));
            }
            for(int32 I=0;I<30;++I)
            {
                const float Y=2200-FMath::Frac(Age*.3f+RevealRnd(I,7))*2400,X=C.X-1000+2000*RevealRnd(I,8)+70*FMath::Sin(Age*2.4f+I);
                RevealSquare(G,E,L,FVector2D(X,Y),9+10*RevealRnd(I,9),Age*110+I*30,Col(.25f,.7f*RevealRnd(I,10)));
            }
            break;
        case 3: // Bite the Dust!: humo morado que sube en volutas y polvo.
            for(int32 I=0;I<14;++I)
            {
                TArray<FVector2D> P;const float X0=C.X-760+1520*RevealRnd(I,1),Phase=RevealRnd(I,2)*6,Rise=FMath::Frac(Age*.35f+RevealRnd(I,3));
                for(int32 K=0;K<=16;++K){const float S=K/16.f;P.Add(FVector2D(X0+70*FMath::Sin(S*7+Phase+Age*3),1900-Rise*900-S*700));}
                FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),P,ESlateDrawEffect::None,Col(.15f,.38f*FMath::Sin(Rise*PI)),true,10+8*RevealRnd(I,4));
            }
            for(int32 I=0;I<34;++I)
            {
                const float X=C.X-1100+2200*RevealRnd(I,5)+90*Age*(RevealRnd(I,6)-.5f),Y=C.Y-800+1600*RevealRnd(I,7)-60*Age;
                RevealSquare(G,E,L,FVector2D(X,Y),6+10*RevealRnd(I,8),I*20.f,Col(.1f,.45f*RevealRnd(I,9)*FMath::Min(1.f,Age*3)));
            }
            break;
        case 4: // Rattlesnake!: burbujas de veneno que suben temblando.
            for(int32 I=0;I<30;++I)
            {
                const float Rise=FMath::Frac(Age*(.25f+.2f*RevealRnd(I,1))+RevealRnd(I,2));
                const FVector2D P(C.X-900+1800*RevealRnd(I,3)+40*FMath::Sin(Age*4+I),2150-Rise*2300);
                SignalCircle(G,E,L,P,10+26*RevealRnd(I,4),Col(.2f,.7f*FMath::Sin(Rise*PI)),4+3*RevealRnd(I,5));
            }
            for(int32 I=0;I<10;++I)
            {
                const float T=FMath::Frac(Age*.6f+RevealRnd(I,6));const FVector2D P(C.X-420+840*RevealRnd(I,7),C.Y+560+T*520);
                RevealLine(G,E,L,P,P+FVector2D(0,40+50*T),Col(.1f,.8f*(1-T)),8);
            }
            break;
        case 5: // Freeze!: cristales que crecen desde la carta y nieve que cae.
            for(int32 I=0;I<22;++I)
            {
                const float A=I*2*PI/22+.2f*RevealRnd(I,1),Grow=FMath::SmoothStep(.05f+I*.012f,.45f+I*.012f,Age),Len=(220+260*RevealRnd(I,2))*Grow;
                const FVector2D D(FMath::Cos(A)*.85f,FMath::Sin(A));const FVector2D S=C+D*(470+60*RevealRnd(I,3));
                if(Len>1){RevealLine(G,E,L,S,S+D*Len,Col(.5f,.35f),22);RevealLine(G,E,L,S,S+D*Len,Col(.85f,.9f),7);
                    const FVector2D M=S+D*Len*.6f,Side(-D.Y,D.X);RevealLine(G,E,L,M,M+(D+Side)*.5f*Len*.35f,Col(.85f,.7f),5);RevealLine(G,E,L,M,M+(D-Side)*.5f*Len*.35f,Col(.85f,.7f),5);}
            }
            for(int32 I=0;I<60;++I)
            {
                const float Y=-60+FMath::Frac(Age*(.1f+.08f*RevealRnd(I,4))+RevealRnd(I,5))*2300,X=3840*RevealRnd(I,6)+50*FMath::Sin(Age*1.5f+I);
                RevealSquare(G,E,L,FVector2D(X,Y),6+8*RevealRnd(I,7),45,Col(.85f,.75f*RevealRnd(I,8)));
            }
            break;
        case 6: // Lucky Break!: rayos de luz desde arriba y destellos que suben.
            for(int32 I=0;I<5;++I)
            {
                const float X=C.X-600+300*I+40*FMath::Sin(Age+I),Glow=.10f+.06f*FMath::Sin(Age*2+I*1.7f);
                const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
                FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(120,2600),FSlateLayoutTransform(FVector2D(X-60,-300)),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(12.f))),FVector2f(.5f,.5f)),White,ESlateDrawEffect::None,Col(.4f,Glow*FMath::Min(1.f,Age*3)));
            }
            for(int32 I=0;I<40;++I)
            {
                const float Rise=FMath::Frac(Age*(.18f+.12f*RevealRnd(I,1))+RevealRnd(I,2)),Twinkle=.5f+.5f*FMath::Sin(Age*9+I*2.3f);
                const FVector2D P(C.X-820+1640*RevealRnd(I,3)+30*FMath::Sin(Age*2+I),C.Y+800-Rise*1700);
                RevealSquare(G,E,L,P,10+16*RevealRnd(I,4)*Twinkle,45,Col(.55f,.9f*FMath::Sin(Rise*PI)*Twinkle));
            }
            break;
        case 7: // Miss!: la bala pasa de largo con su estela y queda polvo flotando.
        {
            const float T=FMath::Clamp((Age-.15f)/.55f,0.f,1.f);
            if(T>0&&T<1)
            {
                const FVector2D Head(-300+4500*T,C.Y-640+120*T);
                RevealLine(G,E,L,Head-FVector2D(900,30),Head,Col(.3f,.35f),18);RevealLine(G,E,L,Head-FVector2D(500,16),Head,Col(.8f,.8f),6);
                RevealSquare(G,E,L,Head,22,0,Col(1,1));
            }
            for(int32 I=0;I<36;++I)
            {
                const FVector2D P(C.X-1000+2000*RevealRnd(I,1)+120*Age*RevealRnd(I,2),C.Y-700+1400*RevealRnd(I,3)+20*FMath::Sin(Age*1.3f+I));
                RevealSquare(G,E,L,P,6+8*RevealRnd(I,4),I*13.f,Col(.3f,.35f*RevealRnd(I,5)*FMath::Min(1.f,Age*2)));
            }
            break;
        }
        case 8: // Reload!: cartas que salen volando de la bala y giran.
            for(int32 I=0;I<9;++I)
            {
                const float T=FMath::Frac(Age*.55f+I/9.f);const float A=-.9f+1.8f*RevealRnd(I,1);
                const FVector2D P=C+FVector2D(FMath::Cos(A),FMath::Sin(A)*.6f)*(200+1100*T)+FVector2D(0,-380*FMath::Sin(T*PI));
                const FVector2D Size(150,210);
                FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(P-Size*.5f),FSlateRenderTransform(TQuat2<float>(T*5+I)),FVector2f(.5f,.5f)),&RevealCardBrush,ESlateDrawEffect::None,Col(.15f,.75f*FMath::Sin(T*PI)));
            }
            for(int32 I=0;I<24;++I)
            {
                const float T=FMath::Clamp(Age/.7f-RevealRnd(I,2)*.3f,0.f,1.f);if(T<=0||T>=1)continue;
                const float A=RevealRnd(I,3)*2*PI;const FVector2D D(FMath::Cos(A),FMath::Sin(A));
                RevealSquare(G,E,L,C+D*(200+700*T),10,A*57,Col(.5f,1-T));
            }
            break;
        case 9: // Shocker!: rayos en zigzag que bajan sobre la carta y parpadean.
        {
            const int32 Frame=FMath::FloorToInt(Age*12);const bool On=FMath::Frac(Age*7)<.6f&&Age<RevealLength()-.2f;
            if(On)for(int32 B=0;B<5;++B)
            {
                TArray<FVector2D> P;FVector2D Q(C.X-900+450*B+200*(RevealRnd(B,Frame)-.5f),-40);P.Add(Q);
                while(Q.Y<C.Y-200){Q+=FVector2D((RevealRnd(B*31+P.Num(),Frame)-.5f)*260,90+120*RevealRnd(B*17+P.Num(),Frame+.5f));Q.X=FMath::Lerp(Q.X,C.X,.08f);P.Add(Q);}
                FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),P,ESlateDrawEffect::None,Col(0,.35f),true,30);
                FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),P,ESlateDrawEffect::None,Col(.85f,.95f),true,8);
            }
            for(int32 I=0;I<20;++I)
            {
                const float T=FMath::Frac(Age*1.6f+RevealRnd(I,1));const float A=RevealRnd(I,2)*2*PI;const FVector2D D(FMath::Cos(A),FMath::Sin(A));
                RevealLine(G,E,L,C+D*(420+300*T),C+D*(460+340*T),Col(.6f,.9f*(1-T)),5);
            }
            break;
        }
        default:break;
        }
    }
    // Pose de la carta en la escena: centro, tamaño de la carta (sin el margen del brillo), giro, ancho del volteo
    // (1 de cara, 0 de canto) y si se ve el dorso. T es la edad desde que sale del tambor.
    struct FRevealPose {FVector2D Center;FVector2D Size;float Deg=0;float Flip=1;bool bBack=false;};
    static FVector2D RevealCardCenter(){return FVector2D(1180,890);} // deja sitio a tu mano, que no se va nunca
    static FVector2D RevealCardSize(){return FVector2D(768,1056)*1.15f;}
    FRevealPose RevealHoldPose(int32 Type,float T) const
    {
        const float Rise=RevealRise(),Len=RevealLength();
        FRevealPose P;P.Center=RevealCardCenter();P.Size=RevealCardSize();P.Deg=-3;
        if(T<Rise)
        {
            // Sube del tambor en arco, crece y se voltea en el aire; un leve giro le da vida.
            const float U=FMath::Clamp(T/Rise,0.f,1.f),M=FHookRevealMotion::Smooth(U),F=FHookRevealMotion::Smooth((U-.08f)/.62f);
            P.Center=FMath::Lerp(FHookTableLayout::DrumCenter(),RevealCardCenter(),M)+FVector2D(0,-320.f*FMath::Sin(PI*M));
            P.Size=FMath::Lerp(FVector2D(150,214),RevealCardSize(),FMath::Pow(M,1.4f));
            P.Deg=-3.f*M+14.f*FMath::Sin(PI*M);P.Flip=FMath::Abs(FMath::Cos(PI*F));P.bBack=F<.5f;
            return P;
        }
        // Lectura: cada bala le da su propio movimiento a la carta.
        const float Age=T-Rise;float Scale=1;FVector2D Shift(0,0);
        switch(Type)
        {
        case 0:Shift=FVector2D(FMath::Sin(Age*90),FMath::Cos(Age*70))*22*FMath::Exp(-Age*4);Scale*=1+.08f*FMath::Exp(-Age*6);break;
        case 1:Shift=FVector2D(-40,-22)*FMath::Exp(-Age*8);break;
        case 2:Shift=FVector2D(FMath::Sin(Age*83),FMath::Cos(Age*67))*(5+9*FMath::Min(1.f,Age/1.4f));Scale*=1+.03f*FMath::Sin(Age*13);break;
        case 3:P.Deg+=5*FMath::Sin(Age*6)*FMath::Exp(-Age*2);break;
        case 4:Scale*=1+.035f*FMath::Sin(Age*8);break;
        case 5:Scale=1+.06f*FMath::Exp(-Age*5);break;
        case 6:Shift.Y=-24*FMath::Sin(Age*2.5f);P.Deg=-2;break;
        case 7:Shift.X=70*Age;P.Deg-=4*Age;break;
        case 8:P.Deg=-3-10*FMath::Exp(-Age*6)*FMath::Sin(Age*20);break;
        case 9:if(FMath::Frac(Age*12)<.18f&&Age<Len-.2f)Shift=FVector2D(14,-9);break;
        default:break;
        }
        P.Center+=Shift;P.Size*=Scale;
        return P;
    }
    FRevealPose RevealPose(int32 Type) const
    {
        if(RevealAge<RevealHoldEnd)return RevealHoldPose(Type,RevealAge);
        if(bRevealToDuel)
        {
            // Vuela a su sitio del duelo y acaba exactamente como la dibuja DrawDuelScene.
            const FRevealPose Hold=RevealHoldPose(Type,RevealHoldEnd);const float D=FHookRevealMotion::Smooth((RevealAge-RevealHoldEnd)/RevealDrop());
            FRevealPose P;P.Center=FMath::Lerp(Hold.Center,DuelBulletPos,D)+FVector2D(0,-90.f*FMath::Sin(PI*D));
            P.Size=FMath::Lerp(Hold.Size,FVector2D(768,1056)*(DuelBulletW/768.f),D);P.Deg=FMath::Lerp(Hold.Deg,-3.f,D)+5.f*FMath::Sin(PI*D);
            return P;
        }
        // Baja a la pila de descarte: se encoge hasta su tamaño en la mesa y queda girada como la carta 3D (-4°).
        const FRevealPose From=RevealHoldPose(Type,RevealHoldEnd);
        const float D=FHookRevealMotion::Smooth((RevealAge-RevealHoldEnd)/RevealDrop());
        FRevealPose P;P.Center=FMath::Lerp(From.Center,FHookTableLayout::BulletDiscardCenter(),D)+FVector2D(0,-180.f*FMath::Sin(PI*D));
        P.Size=FMath::Lerp(From.Size,FHookTableLayout::BulletDiscardSize(),D);P.Deg=FMath::Lerp(From.Deg,-4.f,D);
        // Si se saltó antes de terminar el volteo, acaba de voltearse mientras baja.
        P.Flip=FMath::Lerp(From.bBack?0.f:From.Flip,1.f,FMath::Min(1.f,D*2));P.bBack=false;
        return P;
    }
    void DrawRevealCard(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 Type,const FRevealPose& P,float A) const
    {
        const FSlateBrush* Brush=P.bBack?&BulletBackBrush:BulletFaceBrushes.IsValidIndex(Type)?&BulletFaceBrushes[Type]:nullptr;
        if(!Brush||!Brush->GetResourceObject())return;
        // La textura de la cara lleva 80 px de margen para el brillo (768 → 928); el dorso no.
        const FVector2D Size=(P.bBack?P.Size:P.Size+FVector2D(160,160)*(P.Size.X/768.f))*FVector2D(FMath::Max(.02f,P.Flip),1.f);
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(P.Center-Size*.5f),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(P.Deg))),FVector2f(.5f,.5f)),Brush,ESlateDrawEffect::None,FLinearColor(1,1,1,A));
    }
    // La escena se arma alrededor de la carta cuando está llegando y se desarma en la primera parte de la salida.
    float RevealBuild() const {return FHookRevealMotion::Smooth((RevealAge-RevealRise()*.6f)/.45f);}
    float RevealSceneAlpha() const {return RevealBuild()*(1-DuelSmooth((RevealAge-RevealHoldEnd)/(RevealDrop()*(bRevealToDuel?.8f:.6f))));}
    void DrawRevealMoment(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const int32 Type=FMath::Clamp(RevealType,0,9);const FLinearColor Tint=AHookBulletRevealFX::TintFor(Type);
        const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
        const float Rise=RevealRise(),Len=RevealLength(),Age=RevealAge-Rise;
        const float Build=RevealBuild(),SceneA=Alpha*RevealSceneAlpha();
        const float Ease=1-FMath::Pow(1-FMath::Clamp(Age/.35f,0.f,1.f),3.f);
        auto Tinted=[&](float A){FLinearColor K=Tint;K.A=A*SceneA;return K;};
        const FVector2D C=RevealCardCenter();
        if(SceneA>0)
        {
            // Fondo oscuro; el halo del color de la bala se abre desde la carta y una franja diagonal cruza.
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),White,ESlateDrawEffect::None,Hex(TEXT("0A0503"),.96f*SceneA));
            // @#$%! trae su propia ilustración de fondo, que late.
            if(Type==2&&ImpactArtBrush.GetResourceObject())
            {
                const FVector2D S=FVector2D(3840,2160)*(1.03f+.02f*FMath::Sin(Age*6));
                FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(S,FSlateLayoutTransform(FVector2D(1920,1080)-S*.5f)),&ImpactArtBrush,ESlateDrawEffect::None,FLinearColor(1,1,1,.55f*SceneA));
            }
            for(int32 K=0;K<6;++K)
            {
                // Círculo de 1000 escalado: el pincel redondo solo es un círculo hasta 1024 de lado.
                const float S=2.7f*(1-K*.14f)*(.35f+.65f*Build)*(.9f+.1f*Ease);
                FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(1000,1000),FSlateLayoutTransform(C-FVector2D(500,500)),FSlateRenderTransform(TScale2<float>(S,S)),FVector2f(.5f,.5f)),&CircleBrush,ESlateDrawEffect::None,Tinted(.03f+.018f*K));
            }
            const float Stripe=(1-Build)*-2600.f;
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(5200,220),FSlateLayoutTransform(FVector2D(-680+Stripe,C.Y-100)),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(-8.f))),FVector2f(.5f,.5f)),White,ESlateDrawEffect::None,Tinted(.16f));
            if(Age>0)DrawRevealParticles(G,E,L+1,Type,Tint,C,Age,SceneA);
        }
        // Estela mientras sube: copias tenues de la carta un instante atrás.
        if(RevealAge<Rise)
            for(int32 K=3;K>=1;--K)
            {
                const float Back=RevealAge-K*.035f;if(Back<=0)continue;
                DrawRevealCard(G,E,L+2,Type,RevealHoldPose(Type,Back),Alpha*(.22f-.05f*K));
            }
        const FRevealPose Pose=RevealPose(Type);
        // Sombra bajo la carta mientras vuela sobre la mesa.
        if(SceneA<.9f)
        {
            const FVector2D SS=Pose.Size*FVector2D(Pose.Flip,1.f)*.98f;
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(SS,FSlateLayoutTransform(Pose.Center+FVector2D(26,34)-SS*.5f),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(Pose.Deg))),FVector2f(.5f,.5f)),&CardFrameBrush,ESlateDrawEffect::None,FLinearColor(0,0,0,.35f*Alpha*(1-SceneA)));
        }
        DrawRevealCard(G,E,L+3,Type,Pose,Alpha);
        // Llegada: destello del color de la bala y un aro que se abre desde la carta.
        if(Age>0&&Age<.6f)
        {
            const float Flash=FMath::Clamp(1-Age/.3f,0.f,1.f);
            if(Flash>0)FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(),White,ESlateDrawEffect::None,Tinted(.3f*Flash));
            const float R=FMath::Clamp(Age/.6f,0.f,1.f);
            FLinearColor Ring=FMath::Lerp(Tint,FLinearColor::White,.4f);Ring.A=Alpha*(1-R)*.8f;
            SignalCircle(G,E,L+4,C,420+900*(1-FMath::Pow(1-R,3.f)),Ring,16*(1-R)+3);
        }
        if(SceneA<=0)return;
        // Textos (columna derecha, centrada en x 2760); entran deslizándose cuando la carta ya llegó.
        const FHookBulletCardInfo& Info=FHookBulletCardInfo::ForType(Type);
        const float TextIn=1-FMath::Pow(1-FMath::Clamp((Age-.05f)/.35f,0.f,1.f),3.f),TA=SceneA*TextIn,X=2760+(1-TextIn)*120;
        const FString Kicker=RevealKicker();const FSlateFontInfo KF=SpacedBarlow(46,700);
        TextCentered(G,E,L+5,Kicker,KF,FVector2D(X,370),FLinearColor(UiGold().R,UiGold().G,UiGold().B,TA));
        const FString Name=Info.Name;float Px=250;FSlateFontInfo TF=Pirata(Px);while(Px>120&&Measure(Name,TF).X>1700){Px-=6;TF=Pirata(Px);}
        const float TitleTop=440;
        GlowText(G,E,L+5,Name,TF,X,TitleTop,Hex(TEXT("FFF4DE")),Hex(TEXT("1A0804")),12,Tint,26,TA);
        const float BelowTitle=TitleTop+Measure(Name,TF).Y*.95f;
        const FLinearColor Light=FMath::Lerp(Tint,FLinearColor::White,.35f);
        TextCentered(G,E,L+5,UpperEs(Info.Type),SpacedBarlow(56,700),FVector2D(X,BelowTitle+30),FLinearColor(Light.R,Light.G,Light.B,TA));
        FSlateDrawElement::MakeBox(E,L+5,G.ToPaintGeometry(FVector2D(520,4),FSlateLayoutTransform(FVector2D(X-260,BelowTitle+100))),White,ESlateDrawEffect::None,Hex(TEXT("C9973A"),.8f*TA));
        TextWrapped(G,E,L+5,Info.Effect,Barlow(66,500),FVector2D(X-760,BelowTitle+150),1520,84,FLinearColor(UiBody().R,UiBody().G,UiBody().B,TA),true);
        // Pie: cómo seguir y lo que queda de escena.
        TextCentered(G,E,L+5,TEXT("Clic o cualquier tecla para seguir"),Barlow(38,500),FVector2D(2760,1400),FLinearColor(UiMuted().R,UiMuted().G,UiMuted().B,TA));
        const float Left=FMath::Clamp(1-FMath::Max(0.f,Age)/Len,0.f,1.f);
        FSlateDrawElement::MakeBox(E,L+5,G.ToPaintGeometry(FVector2D(600,6),FSlateLayoutTransform(FVector2D(2460,1450))),White,ESlateDrawEffect::None,Hex(TEXT("3A2A1C"),TA));
        FSlateDrawElement::MakeBox(E,L+6,G.ToPaintGeometry(FVector2D(600*Left,6),FSlateLayoutTransform(FVector2D(2460,1450))),White,ESlateDrawEffect::None,FLinearColor(Light.R,Light.G,Light.B,TA));
        DrawTopButtons(G,E,L+7,false);
    }
