    // Que se entienda la partida (22/12/2026), 1: al mirar una carta, el pie de su ficha dice qué pasaría si la juegas ahora o,
    // si no se puede, por qué y cuándo sí. Solo presentación: lee el estado público, tu mano y Duel.CardReason.
    FString JoinNames(const TArray<int32>& Who_) const
    {
        FString Out;for(int32 I=0;I<Who_.Num();++I)Out+=(I==0?TEXT(""):I+1==Who_.Num()?TEXT(" y "):TEXT(", "))+Who(Who_[I]);return Out;
    }
    static FString CardWhen(int32 Type)
    {
        switch(Type)
        {
        case 0:case 3:case 8:case 13:return TEXT("Se juega en tu ataque, antes de disparar.");
        case 1:return TEXT("Se juega cuando tengas una herida, veneno o congelación.");
        case 2:return TEXT("Se juega en cualquier pausa en la que te toque decidir.");
        case 4:return TEXT("Se juega cuando alguien acaba de jugar otra carta.");
        case 5:case 14:return TEXT("Se juega cuando una bala te va a herir.");
        case 7:return TEXT("Se juega justo después de que una bala te hiera.");
        case 12:return TEXT("Se juega al salir una bala, antes de que haga efecto.");
        case 15:return TEXT("Se juega cuando una bala va contra ti.");
        default:return TEXT("Se juega en tu ataque o en tu defensa.");
        }
    }
    // Motivo en palabras sencillas; vacío si se puede jugar. Los motivos concretos del reglamento se muestran tal cual.
    FString PlainReason(int32 Id) const
    {
        const FString Rule=Duel.CardReason(LocalPlayer,Id);if(Rule.IsEmpty())return Rule;
        const int32 Type=Id/4;
        if(Duel.DecisionPlayer()!=LocalPlayer)return TEXT("Todavía no te toca. ")+CardWhen(Type);
        if(Duel.Phase==EHookDuelPhase::Response&&Type!=4)return TEXT("Hay una carta sin resolver: ahora solo vale Outlawed.");
        if(Duel.Frozen[LocalPlayer]>0&&(Type==5||Type==9||Type==14||Type==15)&&Duel.ActionWindow()==EHookDuelPhase::Defense)return TEXT("Con la congelación no puedes defenderte.");
        if(Duel.Phase==EHookDuelPhase::StartStates&&Type!=1)return TEXT("Al empezar el turno solo puedes curar tus estados.");
        if(Type==0&&Duel.ActionWindow()!=EHookDuelPhase::Attack)return CardWhen(Type);
        if(Duel.Phase==EHookDuelPhase::GlobalResponse)return TEXT("De este daño no te puedes defender: solo valen cartas rápidas.");
        static const TCHAR* Generic[]={TEXT("Necesita una acción"),TEXT("En esta respuesta"),TEXT("No disponible en esta fase"),TEXT("En inicio solo"),TEXT("Solo tras recibir"),TEXT("Solo antes de que"),TEXT("En esta pausa"),TEXT("Después del daño"),TEXT("Solo durante")};
        if(Type==7&&Duel.bPaybackUsed)return TEXT("Ya hubo una represalia en este turno.");
        for(const TCHAR* Start:Generic)if(Rule.StartsWith(Start))return CardWhen(Type);
        return CastNames(Rule);
    }
    // Qué pasaría ahora mismo. No revela nada oculto: ni la próxima bala ni las manos de los demás.
    FString CardForecast(int32 Id) const
    {
        const int32 Me=LocalPlayer;const bool Attack=Duel.ActionWindow()==EHookDuelPhase::Attack;
        const FString Main=Duel.Valid(Duel.Primary)?(Duel.Primary==Me?FString(TEXT("ti")):Who(Duel.Primary)):FString(TEXT("el objetivo"));
        const FString Bullet=FHookBulletCardInfo::ForType(Duel.BulletType).Name;
        switch(Id/4)
        {
        case 0:return Duel.LivingCount()==2?FString::Printf(TEXT("La bala se resolverá una vez más contra %s."),*Main)
            :FString::Printf(TEXT("Eliges un rival más: la bala irá contra %d jugadores."),Duel.Targets.Num()+1);
        case 1:
        {
            TArray<FString> Parts;
            if(Duel.Wounds[Me]>0)Parts.Add(FString::Printf(TEXT("bajas de %d a %d %s"),Duel.Wounds[Me],Duel.Wounds[Me]-1,Duel.Wounds[Me]==2?TEXT("herida"):TEXT("heridas")));
            if(Duel.Poison[Me])Parts.Add(TEXT("se te quita el veneno"));
            if(Duel.Frozen[Me]>0)Parts.Add(TEXT("te descongelas"));
            FString Out=FString::Join(Parts,TEXT(" y "));if(!Out.IsEmpty())Out[0]=FChar::ToUpper(Out[0]);return Out+TEXT(".");
        }
        case 2:return TEXT("Cada jugador puede cambiar hasta 2 cartas. Tú robas 1 más.");
        case 3:return FString::Printf(TEXT("Si la bala hace daño, saldrá otra más contra %s."),*Main);
        case 4:
        {
            if(Duel.Stack.IsEmpty())return FString();
            if(Duel.Stack.Num()>1)return FString::Printf(TEXT("Eliges cuál de las %d cartas en juego cancelas."),Duel.Stack.Num());
            const auto& Last=Duel.Stack.Last();const FString Name=FHookActionCardInfo::ForId(Last.Card).Name;
            return Last.Actor==Me?FString::Printf(TEXT("Ojo: cancelas tu propia carta, %s."),*Name):FString::Printf(TEXT("Cancelas %s de %s."),*Name,*Who(Last.Actor));
        }
        case 5:return TEXT("Evitas este daño. Si además sacas 1 o 2 en el dado, robas 1 carta.");
        case 6:return TEXT("Eliges un rival y ves su mano. Con 1 o 2 en el dado te quedas una de sus cartas.");
        case 7:
        {
            TArray<int32> Hit,Last;for(int32 P=0;P<Duel.PlayerCount;++P)if(P!=Me&&Duel.Alive(P)&&Duel.Frozen[P]==0){Hit.Add(P);if(Duel.Wounds[P]>=3)Last.Add(P);}
            if(Hit.IsEmpty())return TEXT("Ahora mismo no heriría a nadie.");
            return (Hit.Num()==1?FString::Printf(TEXT("%s recibe 1 herida."),*JoinNames(Hit)):FString::Printf(TEXT("%s reciben 1 herida cada uno."),*JoinNames(Hit)))
                +(Last.IsEmpty()?FString():FString::Printf(TEXT(" Puede eliminar a %s."),*JoinNames(Last)));
        }
        case 8:return TEXT("Miras las 2 próximas balas y eliges cuál sale primero.");
        case 9:return Attack?FString::Printf(TEXT("Ojo: pasas a ser el objetivo principal. La bala también irá contra %s."),*Main)
            :FString::Printf(TEXT("Se lo devuelves a %s: ahora le toca defenderse."),*Who(Duel.EffectSender()));
        case 10:return TEXT("Eliges un rival y le quitas 1 carta al azar.");
        case 11:return TEXT("Robas 3 cartas y luego descartas 2 de tu mano.");
        case 12:return FString::Printf(TEXT("Cambias %s por la bala del fondo del mazo."),*Bullet);
        case 13:return FString::Printf(TEXT("Si la bala no hace daño, %s tira el dado: con 3 o más recibe 1 herida."),*Main);
        case 14:return TEXT("Bloqueas este daño y todo el daño normal que te llegue en este turno.");
        case 15:return FString::Printf(TEXT("Eliges a otro jugador para que reciba %s en tu lugar."),*Bullet);
        case 16:return Attack?TEXT("Todos tiran el dado, tú también. A quien saque 1 o 2 también le llega la bala."):TEXT("Todos tiran el dado. A quien saque 1 o 2 también le llega la bala.");
        }
        return FString();
    }
    // Pie de la ficha: título y texto. bOk = se puede jugar.
    FString CardHelp(int32 Id,bool& bOk,FString& Head) const
    {
        bOk=false;Head.Reset();if(!bDuel||HandChoosing()||!State.Hand.Contains(Id))return FString();
        const FString Why=PlainReason(Id);bOk=Why.IsEmpty();
        Head=bOk?TEXT("SI LA JUEGAS AHORA"):TEXT("AHORA NO PUEDES");return bOk?CardForecast(Id):Why;
    }
