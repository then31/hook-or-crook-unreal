#include "HookBulletRevealFX.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

// Color de cada bala, tomado del brillo de su carta.
FLinearColor AHookBulletRevealFX::TintFor(int32 T)
{
    static const FLinearColor Tints[]={
        FLinearColor(1.f,.42f,.07f),   // Eat Lead!: fuego
        FLinearColor(.22f,.7f,1.f),    // To the Bone!: rayo azul
        FLinearColor(1.f,.3f,.04f),    // @#$%! (no se usa aquí)
        FLinearColor(.72f,.22f,1.f),   // Bite the Dust!: morado
        FLinearColor(.32f,1.f,.22f),   // Rattlesnake!: veneno
        FLinearColor(.6f,.88f,1.f),    // Freeze!: hielo
        FLinearColor(.25f,1.f,.72f),   // Lucky Break!: curación
        FLinearColor(.8f,.68f,.48f),   // Miss!: polvo
        FLinearColor(.72f,1.f,.18f),   // Reload!: verde lima
        FLinearColor(1.f,.84f,.22f)};  // Shocker!: eléctrico
    return Tints[FMath::Clamp(T,0,9)];
}

AHookBulletRevealFX::AHookBulletRevealFX()
{
    PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RevealRoot")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane")),Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Art(TEXT("/Game/HookOrCrook/Materials/IllustratedBullets/M_BulletRevealArt")),
        Ring(TEXT("/Game/HookOrCrook/Materials/IllustratedBullets/M_BulletRevealWave")),
        Spark(TEXT("/Game/HookOrCrook/Materials/IllustratedBullets/M_BulletRevealSpark")),
        Dark(TEXT("/Game/HookOrCrook/Materials/M_Backdrop"));
    auto Flat=[&](UStaticMeshComponent* C,UMaterialInterface* M,float Z,int32 Sort)
    {
        C->SetupAttachment(RootComponent);C->SetStaticMesh(Plane.Object);C->SetMaterial(0,M);C->SetRelativeLocation(FVector(0,0,Z));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->TranslucencySortPriority=Sort;
    };
    Illustration=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LivingCard"));Flat(Illustration,Art.Object,3,10);Illustration->SetRelativeScale3D(FVector(3.1,4.43,1));
    Wave=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LightRing"));Flat(Wave,Ring.Object,2,9);
    Light=CreateDefaultSubobject<UPointLightComponent>(TEXT("RevealLight"));Light->SetupAttachment(RootComponent);Light->SetRelativeLocation(FVector(0,0,160));
    Light->SetAttenuationRadius(800);Light->SetCastShadows(false);Light->SetIntensity(0);
    for(int32 I=0;I<20;++I)
    {
        auto C=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Mote_%02d"),I));C->SetupAttachment(RootComponent);C->SetStaticMesh(Cube.Object);
        C->SetMaterial(0,Spark.Object);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibility(false);Fragments.Add(C);
    }
    DarkMaterial=Dark.Object;
}

void AHookBulletRevealFX::Setup(int32 InType)
{
    Type=FMath::Clamp(InType,0,9);const FLinearColor Tint=TintFor(Type);
    ArtMID=Illustration->CreateDynamicMaterialInstance(0);WaveMID=Wave->CreateDynamicMaterialInstance(0);
    if(ArtMID)
    {
        ArtMID->SetScalarParameterValue(TEXT("Kind"),Type);ArtMID->SetVectorParameterValue(TEXT("Tint"),Tint);
        if(UTexture2D* Card=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Bullets/T_Bullet_%02d.T_Bullet_%02d"),Type,Type)))
            ArtMID->SetTextureParameterValue(TEXT("Artwork"),Card);
    }
    if(WaveMID){WaveMID->SetScalarParameterValue(TEXT("Kind"),Type);WaveMID->SetVectorParameterValue(TEXT("Tint"),Tint);}
    if(Fragments.Num())SparkMID=Fragments[0]->CreateDynamicMaterialInstance(0);
    if(SparkMID)SparkMID->SetVectorParameterValue(TEXT("Tint"),Tint);
    // Polvo oscuro entre las chispas de Eat Lead! y Bite the Dust!.
    for(int32 I=0;I<Fragments.Num();++I)
        Fragments[I]->SetMaterial(0,((Type==0&&I%3==1)||(Type==3&&I%2==0))&&DarkMaterial?DarkMaterial.Get():static_cast<UMaterialInterface*>(SparkMID));
    Light->SetLightColor(Tint);
    Tick(0);
}

void AHookBulletRevealFX::Pose(int32 I,float T,float Fade)
{
    UStaticMeshComponent* C=Fragments[I];const int32 N=Fragments.Num();
    const float A=I*2*PI/N+.15f*FMath::Sin(I*3.f);const FVector D(FMath::Cos(A),FMath::Sin(A),0);
    const float E3=1-FMath::Pow(1-T,3.f),E2=1-FMath::Square(1-T),Arc=FMath::Sin(T*PI);
    FVector P=FVector::ZeroVector,S=FVector::ZeroVector;FRotator R=FRotator::ZeroRotator;bool Show=T>0&&Fade>0;
    switch(Type)
    {
    case 0: // Eat Lead!: estallido de chispas y esquirlas.
        P=D*(60+(200+(I%5)*30)*E3)+FVector(0,0,14+60*Arc);R=FRotator(T*200,I*37+T*260,T*150);
        S=FVector((6+I%4*3)/100.f,2.5f/100,.025f)*Fade;break;
    case 1: // To the Bone!: astillas que salen en línea, como si la bala atravesara la carta.
    {
        const FVector Dir(FMath::Cos(PI*.2f),FMath::Sin(PI*.2f),0),Side(-Dir.Y,Dir.X,0);const float Sign=I%2?1.f:-1.f;
        P=Dir*Sign*(40+(I/2)*22+420*E3)+Side*((I%3-1)*10.f)+FVector(0,0,20);R=FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),0);
        S=FVector((18+I%3*6)/100.f,1.2f/100,.02f)*Fade;break;
    }
    case 3: // Bite the Dust!: nube de polvo que sube y se abre.
        P=D*(50+(120+(I%4)*25)*E2)+FVector(0,0,10+90*E2*(.5f+(I%3)*.25f));R=FRotator(T*90,I*29+T*80,T*60);
        S=FVector((6+8*E2)/100.f)*Fade;break;
    case 4: // Rattlesnake!: gotas de veneno en arco.
        P=D*(40+(150+(I%5)*25)*T)+FVector(0,0,10+140*Arc*(.6f+(I%3)*.2f));R=FRotator(T*120,I*41,0);
        S=FVector(6/100.f)*Fade;break;
    case 5: // Freeze!: cristales que crecen alrededor de la carta.
    {
        const float Grow=FMath::SmoothStep(I*.02f,I*.02f+.35f,T),Len=(25+(I%4)*10)*Grow;
        const float Pitch=FMath::DegreesToRadians(28.f);
        P=D*(150+(I%3)*35+Len*.5f*FMath::Cos(Pitch))+FVector(0,0,Len*.5f*FMath::Sin(Pitch));R=FRotator(28,FMath::RadiansToDegrees(A),0);
        S=FVector(Len/100.f,2.5f/100,2.5f/100)*Fade;Show=Show&&Grow>0;break;
    }
    case 6: // Lucky Break!: destellos que suben en espiral.
    {
        const float Spin=A+T*2.5f;
        P=FVector(FMath::Cos(Spin),FMath::Sin(Spin),0)*(90+(I%4)*30)+FVector(0,0,10+T*260*(.6f+(I%5)*.1f));R=FRotator(T*180,T*240,45);
        S=FVector(4/100.f)*Arc*Fade;break;
    }
    case 7: // Miss!: unas motas de polvo que pasan de largo.
        P=FVector(-150+(I%8)*40+260*T,((I%3)-1)*80.f,15+20*Arc);
        S=FVector(10/100.f,1.2f/100,.02f)*Fade*.8f;Show=Show&&I<8;break;
    case 8: // Reload!: cartas que salen volando y giran.
        P=D*(40+260*E3)+FVector(0,0,20+120*Arc);R=FRotator(10*FMath::Sin(T*7+I),T*360+I*60,8);
        S=FVector(.22f,.31f,.006f)*Fade;Show=Show&&I%3==0;break;
    case 9: // Shocker!: rayos en zigzag que parpadean.
    {
        const int32 Bolt=I/5,Seg=I%5;const float Base=Bolt*PI*.5f+.4f,Zig=(Seg%2?1.f:-1.f)*.45f;
        const FVector BD(FMath::Cos(Base),FMath::Sin(Base),0);const FVector SegD(FMath::Cos(Base+Zig),FMath::Sin(Base+Zig),0);
        P=BD*(80+Seg*48)+FVector(0,0,24);R=FRotator(0,FMath::RadiansToDegrees(Base+Zig),0);
        S=FVector(52/100.f,2.f/100,.02f)*Fade;Show=Show&&T<.85f&&FMath::Frac(Age*14+Bolt*.37f)<.55f;break;
    }
    default:Show=false;break;
    }
    // Desde la cámara de la mesa la carta mide ~130 px: chispas al doble para que se lean.
    C->SetRelativeLocation(P);C->SetRelativeRotation(R);C->SetRelativeScale3D(S*2.f);C->SetVisibility(Show);
}

void AHookBulletRevealFX::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);Age+=DeltaSeconds;
    if(ArtMID)ArtMID->SetScalarParameterValue(TEXT("Age"),Age);
    if(WaveMID)WaveMID->SetScalarParameterValue(TEXT("Age"),Age);
    // La carta viva crece un poco al salir (1,3 → 1,24 veces la carta de la mesa).
    const float Pop=1.f+.06f*FMath::Exp(-Age*5.f);Illustration->SetRelativeScale3D(FVector(3.1,4.43,1)*Pop);
    const float T=FMath::Clamp((Age-.1f)/1.05f,0.f,1.f),Fade=FMath::Clamp((Duration-Age)/.3f,0.f,1.f);
    const float Expand=1-FMath::Pow(1-T,3.f),RingMax=Type==7?300.f:540.f;
    Wave->SetRelativeScale3D(FVector((240+RingMax*Expand)/100,(240+RingMax*Expand)/100,1));
    static const float Power[]={22000,20000,0,16000,16000,18000,16000,4000,16000,22000};
    float Kick=FMath::Exp(-FMath::Square((Age-.2f)/.14f));
    if(Type==9)Kick=FMath::Max(Kick,(FMath::Frac(Age*14)<.5f?.6f:.1f)*Fade*(T<.85f?1.f:0.f));
    Light->SetIntensity(Power[Type]*Kick);
    for(int32 I=0;I<Fragments.Num();++I)Pose(I,T,Fade);
    if(Age>=Duration)Destroy();
}
