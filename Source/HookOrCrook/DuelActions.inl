// Rules and decisions shared by human players, bots and deterministic tests.
struct FActionEntry {int32 Serial,Actor,Card;TArray<int32> Targets;int32 Context;};
struct FEffect {int32 Player,Type,Kind;}; // 0 bullet, 1 directed, 2 piercing Snakebite, 3 retaliation, 4 global
enum class EChoice {None,Target,SecondTarget,CancelAction,WindDiscard,GunsDiscard,PeekHand,PeekBullet,ViewHand,PoisonDraw};
TArray<FActionEntry> Stack;
TArray<FEffect> Effects;
TArray<int32> Targets,GlobalTargets,RollFaces;
bool Shield[6]={},bPrevented=false,bSnakeDamage=false,bInitial=true,bPaybackUsed=false,bPrimaryDirect=false;
bool bBulletResolved=false; // v0.8: some target already resolved the revealed bullet (closes Sleight of Hand).
TArray<int32> BulletRecipients; // v0.8: players who received any effect of the current bullet (Trick Shot cannot add them).
int32 BotPlays[6]={},Noon=0,Snake=0,RevealIndex=0,GlobalIndex=0,Serial=0,Priority=0,Passes=0;
EHookDuelPhase WindowPhase=EHookDuelPhase::Attack,ChoiceReturn=EHookDuelPhase::Attack;
int32 WindowOwner=0,ResolvingCard=INDEX_NONE,EffectSerial=0;
int32 Sender=INDEX_NONE,DuelRepeats=0; // v0.8: who sent the effect now resolving (INDEX_NONE = active player); Bullseyes duel repeats.
FHookBulletDeckState* Bullets=nullptr; // Controller owns the physical deck; tests supply the same authoritative state.
int32 BulletRevision=0,Blasts=0; // Blasts: how many @#$%! have gone off (the table plays the explosion when it grows).
EChoice Choice=EChoice::None;
int32 ChoiceActor=0,ChoiceCard=INDEX_NONE,ChoiceOther=INDEX_NONE,ChoiceRemaining=0,GunsActor=0,GunsIndex=0,GunsDraw=0;
TArray<int32> ChoiceOptions,ChoiceTargets;
FString ChoiceTitle;
bool ChoiceOptional=false;

void ResetActionsForTurn()
{
    for(int32 P=0;P<6;++P){Shield[P]=false;BotPlays[P]=0;BotQuickDrawUsed[P]=false;KnownTopBullet[P]=INDEX_NONE;}
    Targets.Reset();Effects.Reset();GlobalTargets.Reset();BulletRecipients.Reset();bBulletResolved=false;Noon=Snake=DuelRepeats=0;Sender=INDEX_NONE;bInitial=true;bPaybackUsed=false;bPrevented=bSnakeDamage=false;
}
EHookDuelPhase ActionWindow() const {return Phase==EHookDuelPhase::Response?WindowPhase:Phase;}
int32 ActionOwner() const {return Phase==EHookDuelPhase::Response?WindowOwner:DecisionPlayer();}
bool IsInitialWindow() const {return bInitial;}
int32 EffectSender() const {return Sender==INDEX_NONE?Active:Sender;}
bool Roll(int32 P)
{
    const int32 Face=Random.RandRange(0,5);RollFaces.Add(Face);
    Log(TEXT("DADO"),Subject(P)+FString::Printf(TEXT(" · %d · %s"),Face+1,Face<2?TEXT("ÉXITO"):TEXT("FALLO")));return Face<2;
}
TArray<int32> ActionTargets(int32 P,int32 Type) const
{
    TArray<int32> Out;
    // v0.8: Switcheroo may pick any living player; No Target no longer filters action targets.
    for(int32 I=0;I<PlayerCount;++I)
    {
        if(!Alive(I)||I==P)continue;
        if((Type==6||Type==10)&&Hands[I].IsEmpty())continue;
        if(Type==0&&Targets.Contains(I))continue;
        Out.Add(I);
    }
    return Out;
}
FString CardReason(int32 P,int32 Id) const
{
    if(!Alive(P)||!Hands[P].Contains(Id))return TEXT("Esta carta no está en tu mano.");
    if(P!=DecisionPlayer())return FString::Printf(TEXT("Ahora decide %s. Espera tu oportunidad."),*Name(DecisionPlayer()));
    if(Phase==EHookDuelPhase::DiscardChoice)return FString();
    const int32 Type=Id/4;const auto W=ActionWindow();
    if(Type==4)return Phase==EHookDuelPhase::Response&&!Stack.IsEmpty()?FString():TEXT("Necesita una acción pendiente para cancelar.");
    // v0.8 golden rule: an action and its Outlawed check resolve before anyone plays another card.
    if(Phase==EHookDuelPhase::Response)return TEXT("Hasta que se resuelva la acción pendiente solo puede jugarse Outlawed.");
    const bool Quick=Type==1||Type==2||Type==12;
    if(Phase==EHookDuelPhase::ActionChoice)return TEXT("Completa primero la selección pendiente.");
    if(P!=ActionOwner()&&!Quick)return TEXT("En esta respuesta puedes usar cartas rápidas.");
    const bool Attack=W==EHookDuelPhase::Attack,Defense=W==EHookDuelPhase::Defense;
    if(!(Attack||Defense||W==EHookDuelPhase::StartStates||W==EHookDuelPhase::RevealResponse||W==EHookDuelPhase::Retaliation||W==EHookDuelPhase::GlobalResponse))return TEXT("No disponible en esta fase.");
    if(Type==1)return Wounds[P]||Poison[P]||Frozen[P]?FString():TEXT("No tienes heridas ni estados que curar.");
    if(W==EHookDuelPhase::StartStates)return TEXT("En inicio solo puedes curar estados.");
    if(Type==2)return FString(); // Quick: legal pauses are not limited to the attack window.
    if(Type==7)return W==EHookDuelPhase::Retaliation&&!bPaybackUsed?FString():TEXT("Solo tras recibir daño de bala; una represalia por turno.");
    if(Type==12)
    {
        // v0.8: only in the reveal window, before any target has resolved the bullet.
        const bool PendingBullet=W==EHookDuelPhase::RevealResponse||(Defense&&!bSecondary&&!bSnakeDamage&&!bBulletResolved);
        if(!PendingBullet)return TEXT("Solo antes de que algún objetivo resuelva la bala revelada.");
        if(!Bullets||Bullets->Current==INDEX_NONE||!Bullets->Discard.Contains(Bullets->Current))return TEXT("No hay una bala revelada que cambiar.");
        return !Bullets->DrawPile.IsEmpty()||Bullets->Discard.Num()>1?FString():TEXT("No quedan otras balas para intercambiar.");
    }
    if(W==EHookDuelPhase::RevealResponse)return TEXT("En esta pausa solo puedes usar cartas rápidas.");
    if(W==EHookDuelPhase::Retaliation)return TEXT("Después del daño: represalia o cartas rápidas.");
    if(W==EHookDuelPhase::GlobalResponse)return TEXT("Daño inevitable: solo cartas rápidas; no admite defensa.");
    if(Type==6||Type==10)return ActionTargets(P,Type).IsEmpty()?TEXT("No hay rivales elegibles con cartas."):FString();
    if(Type==11)return FString();
    if(Type==0)return Attack&&bInitial&&(LivingCount()==2||!ActionTargets(P,Type).IsEmpty())?FString():TEXT("Necesita otro objetivo elegible durante el ataque.");
    if(Type==3||Type==8||Type==13)return Attack&&bInitial?(Type==8&&!Bullets?FString(TEXT("Mazo de balas no disponible.")):FString()):FString(TEXT("Solo durante el ataque."));
    if(Type==16)return (Attack||Defense)&&bInitial&&!bSecondary&&!bSnakeDamage?FString():TEXT("Solo puede ampliar los objetivos de la bala inicial.");
    if(Type==9)
    {
        if(Attack)return Alive(Active)&&Primary!=Active?FString():TEXT("El atacante ya es el objetivo.");
        const int32 S=EffectSender();
        return Defense&&!bSnakeDamage&&S!=P&&Alive(S)&&Frozen[P]==0?FString():TEXT("No puedes devolver este efecto a quien te lo envió.");
    }
    if(!Defense||Frozen[P]>0)return TEXT("Solo durante tu defensa contra una bala.");
    if(Type==14)
    {
        if(bSecondary)return TEXT("El daño dirigido no se puede bloquear.");
        if(bSnakeDamage||BulletType==1)return TEXT("El daño perforante atraviesa el escudo.");
        if(bPrevented||Shield[P])return TEXT("Este daño normal ya está prevenido.");
        return NormalDamage()?FString():TEXT("Esta bala no causa daño normal que bloquear.");
    }
    if(Type==5)return !bSecondary&&(bSnakeDamage||BulletType<=4)&&!bPrevented&&!(NormalDamage()&&Shield[P])?FString():TEXT("Solo previene daño normal o perforante pendiente.");
    if(Type==15)return !bSnakeDamage&&!ActionTargets(P,Type).IsEmpty()?FString():TEXT("No hay jugador elegible o el daño no es de bala.");
    return TEXT("No disponible en esta fase.");
}
void OpenChoice(EChoice Kind,int32 P,const FString& Title,const TArray<int32>& Options,bool Optional=false)
{
    Choice=Kind;ChoiceActor=P;ChoiceTitle=Title;ChoiceOptions=Options;ChoiceOptional=Optional;Phase=EHookDuelPhase::ActionChoice;
}
bool CanCancelChoice() const {return Choice==EChoice::Target||Choice==EChoice::SecondTarget||Choice==EChoice::CancelAction;}
bool CancelChoice(int32 P)
{
    if(Phase!=EHookDuelPhase::ActionChoice||P!=ChoiceActor||!CanCancelChoice())return false;
    Phase=ChoiceReturn;Choice=EChoice::None;ChoiceOptions.Reset();ChoiceTargets.Reset();ChoiceCard=INDEX_NONE;return true;
}
bool Play(int32 P,int32 Id)
{
    if(!CardReason(P,Id).IsEmpty())return false;
    if(Phase==EHookDuelPhase::DiscardChoice){DiscardCard(P,Id);Log(TEXT("DESCARTE"),Subject(P)+TEXT(" descarta ")+FHookActionCardInfo::ForId(Id).Name);EffectDone(TEXT("Shocker!: carta descartada."));return true;}
    const int32 Type=Id/4;
    ChoiceReturn=Phase;ChoiceCard=Id;ChoiceTargets.Reset();
    if((Type==0&&LivingCount()>2)||Type==6||Type==10||Type==15)
    {OpenChoice(EChoice::Target,P,FString(FHookActionCardInfo::ForId(Id).Name)+TEXT(" · elige objetivo"),ActionTargets(P,Type));return true;}
    if(Type==4)
    {TArray<int32> Options;for(const auto& Entry:Stack)Options.Add(Entry.Serial);OpenChoice(EChoice::CancelAction,P,TEXT("Outlawed · elige la acción que quieres cancelar"),Options);return true;}
    return SubmitAction(P,Id,{});
}
bool SubmitAction(int32 P,int32 Id,const TArray<int32>& Selected)
{
    if(!Hands[P].Contains(Id))return false;
    if(Phase!=EHookDuelPhase::Response){WindowPhase=Phase;WindowOwner=DecisionPlayer();}
    Hands[P].RemoveSingle(Id);Stack.Add({++Serial,P,Id,Selected,EffectSerial});++BotPlays[P];++PlaysByType[Id/4];Priority=NextLiving(P);Passes=0;Phase=EHookDuelPhase::Response;
    FString To;for(int32 Other:Selected)if(Id/4!=4)To+=TEXT(" → ")+Name(Other);
    Log(TEXT("ACCIÓN"),Subject(P)+TEXT(" juega ")+FHookActionCardInfo::ForId(Id).Name+To+TEXT(" · pendiente de respuesta."));
    Message=TEXT("Outlawed puede cancelar una acción pendiente. Pasa para continuar.");return true;
}
void PutInDiscard(int32 Id){Discard.Add(Id);PublicDiscards.Add(Id);}
void CompleteAction()
{
    if(ResolvingCard!=INDEX_NONE){PutInDiscard(ResolvingCard);ResolvingCard=INDEX_NONE;}
    Choice=EChoice::None;ChoiceOptions.Reset();Passes=0;
    if(Stack.IsEmpty()){Phase=WindowPhase;Message=TEXT("Acción resuelta. Puedes jugar otra carta o continuar.");}
    else {Phase=EHookDuelPhase::Response;Priority=NextLiving(Stack.Last().Actor);}
}
// v0.8: the Outlawed round starts with the player after whoever played the last card and ends with them.
int32 NextLiving(int32 P) const
{for(int32 K=1;K<=PlayerCount;++K){const int32 I=(P+K)%PlayerCount;if(Alive(I))return I;}return P;}
bool PassResponse(int32 P)
{
    if(Phase!=EHookDuelPhase::Response||P!=Priority)return false;
    int32 Living=0;for(int32 I=0;I<PlayerCount;++I)if(Alive(I))++Living;
    if(++Passes<Living){do{Priority=(Priority+1)%PlayerCount;}while(!Alive(Priority));return true;}
    Passes=0;
    if(Stack.IsEmpty()){Phase=WindowPhase;return true;}
    const FActionEntry Entry=Stack.Pop();ResolvingCard=Entry.Card;++ResolvedByType[Entry.Card/4];
    Log(TEXT("RESUELVE"),FHookActionCardInfo::ForId(Entry.Card).Name);
    if(Entry.Card/4==4)
    {
        const int32 Index=Stack.IndexOfByPredicate([&](const FActionEntry& E){return !Entry.Targets.IsEmpty()&&E.Serial==Entry.Targets[0];});
        if(Index!=INDEX_NONE){Log(TEXT("CANCELADA"),FHookActionCardInfo::ForId(Stack[Index].Card).Name);++CanceledByType[Stack[Index].Card/4];PutInDiscard(Stack[Index].Card);Stack.RemoveAt(Index);}
        CompleteAction();return true;
    }
    ResolveAction(Entry);return true;
}
bool ChooseAction(int32 P,int32 Value)
{
    if(Phase!=EHookDuelPhase::ActionChoice||P!=ChoiceActor||(!ChoiceOptions.Contains(Value)&&!(Value==INDEX_NONE&&ChoiceOptional)))return false;
    const EChoice Kind=Choice;
    if(Kind==EChoice::PoisonDraw)
    {
        Choice=EChoice::None;ChoiceOptions.Reset();Target=P;
        if(Value==1){DrawOne(P);Wound(P);Log(TEXT("VENENO"),Subject(P)+TEXT(" roba y recibe 1 daño inevitable."));}
        else {++PoisonDrawsSkipped;Log(TEXT("VENENO"),Subject(P)+TEXT(" omite el robo para evitar el daño."));}
        if(CheckVictory())return true;
        if(!Alive(P)){Result(TEXT("El veneno causó la cuarta herida."));return true;}
        Target=INDEX_NONE;Phase=EHookDuelPhase::ChooseTarget;Message=TEXT("Elige un rival. El veneno permanece.");return true;
    }
    if(Kind==EChoice::Target||Kind==EChoice::SecondTarget||Kind==EChoice::CancelAction)
    {
        if(Value!=INDEX_NONE)ChoiceTargets.Add(Value);
        const auto Selected=ChoiceTargets;const int32 Card=ChoiceCard;Phase=ChoiceReturn;Choice=EChoice::None;ChoiceOptions.Reset();return SubmitAction(P,Card,Selected);
    }
    if(Kind==EChoice::WindDiscard)
    {
        DiscardCard(P,Value);--ChoiceRemaining;
        if(ChoiceRemaining>0&&!Hands[P].IsEmpty()){OpenChoice(Kind,P,TEXT("Second Wind · elige otra carta para descartar"),Hands[P]);return true;}
    }
    if(Kind==EChoice::GunsDiscard)
    {
        if(Value!=INDEX_NONE){DiscardCard(P,Value);++GunsDraw;--ChoiceRemaining;}
        if(Value!=INDEX_NONE&&ChoiceRemaining>0&&!Hands[P].IsEmpty()){OpenChoice(Kind,P,TEXT("Guns Down · descarta otra o termina"),Hands[P],true);return true;}
        for(int32 I=0;I<GunsDraw;++I)DrawOne(P);++GunsIndex;NextGunsChoice();return true;
    }
    if(Kind==EChoice::PeekHand){Hands[ChoiceOther].RemoveSingle(Value);Hands[P].Add(Value);Log(TEXT("ROBO"),Subject(P)+TEXT(" toma 1 acción de ")+Name(ChoiceOther)+TEXT("."));}
    if(Kind==EChoice::PeekBullet&&Bullets)
    {Bullets->DrawPile.RemoveSingle(Value);Bullets->DrawPile.Add(Value);++BulletRevision;for(int32 I=0;I<PlayerCount;++I)KnownTopBullet[I]=INDEX_NONE;KnownTopBullet[P]=Value;Log(TEXT("ACCIÓN"),Subject(P)+TEXT(" ordena en privado las dos primeras balas."));}
    CompleteAction();return true;
}
void RefillBulletForAction(int32 Minimum,bool KeepCurrent)
{
    if(!Bullets||Bullets->DrawPile.Num()>=Minimum)return;
    TArray<int32> Refill;for(int32 Id:Bullets->Discard)if(!KeepCurrent||Id!=Bullets->Current)Refill.Add(Id);
    for(int32 I=Refill.Num()-1;I>0;--I)Refill.Swap(I,Random.RandRange(0,I));
    for(int32 Id:Refill)Bullets->Discard.RemoveSingle(Id);
    // Existing top cards keep their order; replenishment goes underneath.
    Refill.Append(Bullets->DrawPile);Bullets->DrawPile=MoveTemp(Refill);++BulletRevision;
}
// v0.8: Guns Down starts with whoever played it and continues clockwise; GunsIndex counts steps from that seat.
int32 GunsSeat() const {return (GunsActor+GunsIndex)%PlayerCount;}
void NextGunsChoice()
{
    while(GunsIndex<PlayerCount&&(!Alive(GunsSeat())||Hands[GunsSeat()].IsEmpty()))++GunsIndex;
    if(GunsIndex>=PlayerCount){DrawOne(GunsActor);CompleteAction();return;}
    GunsDraw=0;ChoiceRemaining=2;
    OpenChoice(EChoice::GunsDiscard,GunsSeat(),TEXT("Guns Down · descarta hasta 2 y roba la misma cantidad"),Hands[GunsSeat()],true);
}
void ResolveAction(const FActionEntry& Entry)
{
    const int32 P=Entry.Actor,Type=Entry.Card/4,Other=Entry.Targets.IsEmpty()?INDEX_NONE:Entry.Targets[0];
    if(!Alive(P)){CompleteAction();return;}
    if((Type==14||Type==5||Type==15||(Type==9&&WindowPhase!=EHookDuelPhase::Attack))&&(Entry.Context!=EffectSerial||Target!=P))
    {Log(TEXT("SIN EFECTO"),TEXT("La bala ya no está dirigida al jugador que declaró la defensa."));CompleteAction();return;}
    switch(Type)
    {
    case 0:
        // v0.8: one extra target; in a duel the initial bullet resolves once more against the target.
        if(LivingCount()==2)++DuelRepeats;
        else for(int32 I:Entry.Targets)if(Alive(I))Targets.AddUnique(I);break;
    case 1:Wounds[P]=FMath::Max(0,Wounds[P]-1);Frozen[P]=0;Poison[P]=false;break;
    case 2:GunsActor=P;GunsIndex=0;NextGunsChoice();return;
    case 3:++Noon;break;
    case 5:bPrevented=true;if(Roll(P))DrawOne(P);break;
    case 6:
        if(Alive(Other)&&!Hands[Other].IsEmpty())
        {ChoiceOther=Other;const bool Success=Roll(P);OpenChoice(Success?EChoice::PeekHand:EChoice::ViewHand,P,Success?TEXT("Peacemaker Peek · elige una carta para tomar"):TEXT("Peacemaker Peek · solo tú puedes ver esta mano"),Hands[Other],!Success);return;}break;
    case 7:if(!bPaybackUsed){bPaybackUsed=true;Effects.Insert({P,0,4},0);}break;
    case 8:
        BotQuickDrawUsed[P]=true;RefillBulletForAction(2,false);
        if(Bullets&&!Bullets->DrawPile.IsEmpty())
        {TArray<int32> Top;for(int32 I=Bullets->DrawPile.Num()-1;I>=FMath::Max(0,Bullets->DrawPile.Num()-2);--I)Top.Add(Bullets->DrawPile[I]);OpenChoice(EChoice::PeekBullet,P,TEXT("Quick Draw · elige la próxima bala (privado)"),Top);return;}break;
    case 9:
        // v0.8 (user decision 08/12/2026): the active player becomes primary; the previous primary remains a target.
        if(WindowPhase==EHookDuelPhase::Attack){Primary=Active;Target=Active;Targets.AddUnique(Active);}
        else if(Alive(EffectSender())){const int32 Back=EffectSender();Sender=P;Target=Back;++EffectSerial;bBlocked=bPrevented=false;WindowPhase=EHookDuelPhase::AwaitDefense;WindowOwner=Target;}break;
    case 10:
        if(Alive(Other)&&!Hands[Other].IsEmpty()){int32 I=Random.RandRange(0,Hands[Other].Num()-1);int32 Id=Hands[Other][I];Hands[Other].RemoveAt(I);Hands[P].Add(Id);Log(TEXT("ROBO"),Subject(P)+TEXT(" roba 1 acción al azar de ")+Name(Other)+TEXT("."));}break;
    case 11:
        for(int32 I=0;I<3;++I)DrawOne(P);ChoiceRemaining=FMath::Min(2,Hands[P].Num());
        if(ChoiceRemaining){OpenChoice(EChoice::WindDiscard,P,TEXT("Second Wind · elige 2 cartas para descartar"),Hands[P]);return;}break;
    case 12:
        RefillBulletForAction(1,true);
        if(Bullets&&!Bullets->DrawPile.IsEmpty())
        {
            const int32 Old=Bullets->Current,New=Bullets->DrawPile[0];
            Bullets->DrawPile[0]=Old;Bullets->Discard.RemoveSingle(Old);Bullets->Discard.Add(New);Bullets->Current=New;
            BulletType=FHookBulletDeckState::TypeOf(New);++BulletRevision;
            for(int32 I=0;I<PlayerCount;++I)KnownTopBullet[I]=INDEX_NONE;
            Log(TEXT("BALA"),FString(TEXT("Sleight of Hand revela "))+FHookBulletCardInfo::ForType(BulletType).Name);
            if(WindowPhase==EHookDuelPhase::Defense)
            {
                // Replace only unresolved bullet effects, never replay completed recipients.
                for(auto& E:Effects)if(E.Kind==0)E.Type=BulletType;
                ++EffectSerial;bPrevented=false;bBlocked=Shield[Target];
                if(BulletType==2)
                {
                    // @#$%! (user decision 22/12/2026) hits everybody at once, so there is no single defender: its reveal
                    // window opens again. Unresolved recipients go back to Targets in case it is swapped once more.
                    Targets={Target};for(const auto& E:Effects)if(E.Kind==0)Targets.AddUnique(E.Player);
                    Effects.RemoveAll([](const FEffect& E){return E.Kind==0;});
                    CompleteAction();RevealIndex=0;NextRevealWindow();return;
                }
            }
        }break;
    case 13:++Snake;break;
    case 14:Shield[P]=true;bBlocked=true;break;
    case 15:
        if(Alive(Other)){Sender=P;Target=Other;++EffectSerial;bBlocked=bPrevented=false;WindowPhase=EHookDuelPhase::AwaitDefense;WindowOwner=Target;}break;
    case 16:
        // v0.8: rolls and new targets go clockwise from the primary; in defense they queue after the waiting targets.
        // Never adds the player resolving now nor anyone who already received an effect of this bullet.
        for(int32 K=0;K<PlayerCount;++K)
        {
            const int32 I=((Valid(Primary)?Primary:Active)+K)%PlayerCount;
            if(!Alive(I)||!Roll(I)||Targets.Contains(I))continue;
            if(WindowPhase==EHookDuelPhase::Defense&&(I==Target||BulletRecipients.Contains(I)))continue;
            Targets.Add(I);if(WindowPhase==EHookDuelPhase::Defense)Effects.Add({I,BulletType,0});
        }break;
    }
    CompleteAction();
}
void NextRevealWindow()
{
    while(RevealIndex<PlayerCount&&!Alive(RevealPlayer()))++RevealIndex;
    if(RevealIndex<PlayerCount){Phase=EHookDuelPhase::RevealResponse;Message=TEXT("Bala revelada. Puedes jugar una carta rápida o pasar.");return;}
    if(BulletType==2){Explode();return;}
    Targets.Sort([this](int32 A,int32 B){return (A-Primary+PlayerCount)%PlayerCount<(B-Primary+PlayerCount)%PlayerCount;});
    for(int32 P:Targets)if(Alive(P))Effects.Add({P,BulletType,0});
    if(bInitial)for(int32 I=0;I<DuelRepeats;++I)if(Alive(Primary))Effects.Add({Primary,BulletType,0});
    NextEffect();
}
// @#$%! (user decision 22/12/2026): one simultaneous, unpreventable wound to every living player that is not frozen.
// Pending effects continue, survivors may answer with Purrfect Payback and the bullet stays in the deck like any other.
void Explode()
{
    ++Blasts;bBulletResolved=true;Sender=INDEX_NONE;bSecondary=bSnakeDamage=bPrevented=false;Target=Primary;
    TArray<int32> Hurt;const int32 First=Valid(Primary)?Primary:Active;
    for(int32 K=0;K<PlayerCount;++K)
    {
        const int32 P=(First+K)%PlayerCount;if(!Alive(P))continue;
        BulletRecipients.AddUnique(P);if(Wound(P))Hurt.Add(P);
    }
    // Bullseyes in a duel repeats the initial bullet against the primary.
    if(bInitial)for(int32 I=0;I<DuelRepeats;++I)Wound(Primary);
    Message=TEXT("@#$%!: 1 herida inevitable para todos los que no estaban congelados.");Log(TEXT("EFECTO"),Message);
    if(CheckVictory())return;
    if(Hurt.Contains(Primary)&&Alive(Primary)&&LivingCount()>=3){for(int32 I=0;I<6;++I)NoTarget[I]=false;NoTarget[Primary]=true;}
    for(int32 P:Hurt)if(Alive(P)&&!bPaybackUsed)Effects.Add({P,2,3});
    NextEffect();
}
void EffectDone(const FString& Text,bool ReceivedBulletDamage=false)
{
    Message=Text;Log(TEXT("EFECTO"),Text);
    if(ReceivedBulletDamage&&Alive(Target)&&!bPaybackUsed){Phase=EHookDuelPhase::Retaliation;Message=TEXT("Puedes jugar Purrfect Payback o continuar.");return;}
    NextEffect();
}
void NextEffect()
{
    while(!Effects.IsEmpty())
    {
        const FEffect E=Effects[0];Effects.RemoveAt(0);
        if(E.Kind==4)
        {GlobalTargets.Reset();for(int32 I=0;I<PlayerCount;++I)if(I!=E.Player&&Alive(I)&&!Frozen[I])GlobalTargets.Add(I);GlobalIndex=0;NextGlobal();return;}
        if(!Alive(E.Player))continue;
        if(E.Kind==3){if(!bPaybackUsed){Target=E.Player;Phase=EHookDuelPhase::Retaliation;return;}continue;}
        Target=E.Player;Sender=INDEX_NONE;BulletType=E.Type;++EffectSerial;bPrimaryDirect=E.Kind==0&&E.Player==Primary;bSecondary=E.Kind==1;bSnakeDamage=E.Kind==2;bPrevented=false;bBlocked=Shield[Target];Phase=EHookDuelPhase::AwaitDefense;return;
    }
    while(bInitial&&Snake>0&&BulletType>=5&&Alive(Primary))
    {--Snake;if(!Roll(Primary)){Target=Primary;Sender=INDEX_NONE;bSecondary=false;bSnakeDamage=true;bPrevented=bBlocked=false;Phase=EHookDuelPhase::AwaitDefense;return;}}
    if(bInitial&&BulletType>=5)Noon=0;
    // v0.8: after the initial bullet and its mandatory effects, check for a winner before any extra bullet.
    if(Noon>0&&CheckVictory())return;
    if(Noon>0&&Alive(Primary))
    {--Noon;bInitial=false;Targets={Primary};Target=Primary;bSnakeDamage=bSecondary=false;Phase=EHookDuelPhase::ExtraShot;Message=TEXT("High Noon: revela otra bala contra el objetivo principal.");return;}
    Result(TEXT("Todos los efectos del disparo se han resuelto."));
}
void NextGlobal()
{
    while(GlobalTargets.IsValidIndex(GlobalIndex)&&!Alive(GlobalTargets[GlobalIndex]))++GlobalIndex;
    if(GlobalTargets.IsValidIndex(GlobalIndex)){Target=GlobalTargets[GlobalIndex];Phase=EHookDuelPhase::GlobalResponse;Message=TEXT("Purrfect Payback: 1 daño inevitable pendiente.");return;}
    for(int32 P:GlobalTargets)Wound(P);GlobalTargets.Reset();NextEffect();
}
