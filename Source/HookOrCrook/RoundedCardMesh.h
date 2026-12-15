#pragma once
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

// Shared closed card stock. Mini artwork has 20 px corners on a 280 x 400 canvas.
// Matching normalized radii keep the silhouette consistent while the card scales.
inline UStaticMesh* HookRoundedCardStock()
{
    static TWeakObjectPtr<UStaticMesh> Cached;
    if(Cached.IsValid())return Cached.Get();
    FMeshDescription D;FStaticMeshAttributes Attr(D);Attr.Register();
    auto Positions=Attr.GetVertexPositions();auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();auto Signs=Attr.GetVertexInstanceBinormalSigns();
    auto UVs=Attr.GetVertexInstanceUVs();auto Colors=Attr.GetVertexInstanceColors();UVs.SetNumChannels(1);
    const auto Group=D.CreatePolygonGroup();Attr.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("CardStock");
    constexpr float RX=100.f*20/280,RY=100.f*20/400;
    TArray<FVector2f> Outline;
    for(int32 Corner=0;Corner<4;++Corner)
    {
        const float A0=Corner*PI*.5f;
        const FVector2f Center((Corner==0||Corner==3)?50-RX:-50+RX,Corner<2?50-RY:-50+RY);
        for(int32 Step=0;Step<=16;++Step)
        {const float A=A0+Step/16.f*PI*.5f;Outline.Add(Center+FVector2f(RX*FMath::Cos(A),RY*FMath::Sin(A)));}
    }
    TArray<FVertexID> Top,Bottom;
    auto Vertex=[&](FVector3f P){auto V=D.CreateVertex();Positions[V]=P;return V;};
    for(auto P:Outline){Top.Add(Vertex(FVector3f(P.X,P.Y,50)));Bottom.Add(Vertex(FVector3f(P.X,P.Y,-50)));}
    const auto CT=Vertex(FVector3f(0,0,50)),CB=Vertex(FVector3f(0,0,-50));
    auto Triangle=[&](FVertexID A,FVertexID B,FVertexID C,FVector3f N)
    {
        TArray<FVertexInstanceID> VIs;
        for(auto V:{A,B,C})
        {
            const auto VI=D.CreateVertexInstance(V);VIs.Add(VI);Normals[VI]=N;
            Tangents[VI]=FMath::Abs(N.Z)>.5f?FVector3f(1,0,0):FVector3f(-N.Y,N.X,0);
            Signs[VI]=1;Colors[VI]=FVector4f(1,1,1,1);
            UVs.Set(VI,0,FVector2f(Positions[V].X/100+.5f,Positions[V].Y/100+.5f));
        }
        D.CreatePolygon(Group,VIs);
    };
    for(int32 I=0;I<Outline.Num();++I)
    {
        const int32 J=(I+1)%Outline.Num();const auto Edge=Outline[J]-Outline[I];
        const FVector3f N=FVector3f(Edge.Y,-Edge.X,0).GetSafeNormal();
        // UE normals use cross(edge2, edge1).
        Triangle(CT,Top[J],Top[I],FVector3f(0,0,1));Triangle(CB,Bottom[I],Bottom[J],FVector3f(0,0,-1));
        Triangle(Top[I],Bottom[J],Bottom[I],N);Triangle(Top[I],Top[J],Bottom[J],N);
    }
    auto Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->GetStaticMaterials().Add(FStaticMaterial());
    UStaticMesh::FBuildMeshDescriptionsParams Params;Params.bFastBuild=true;Params.bBuildSimpleCollision=true;Params.bAllowCpuAccess=true;
    Params.bCommitMeshDescription=false;Params.bMarkPackageDirty=false;
    if(!Mesh->BuildFromMeshDescriptions({&D},Params))return nullptr;
    Cached=Mesh;return Mesh;
}
