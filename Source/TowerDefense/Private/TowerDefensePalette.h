#pragma once
#include "CoreMinimal.h"
#include "TowerDefenseSimulation.h"
namespace TDArt
{
using namespace TDGame;
constexpr uint32 Navy=0x233052, Purple=0x594399, Pink=0xFF5383, Yellow=0xFFCA39,
    Milk=0xFFF8DB, Snow=0xFFFFFF, Mint=0x22DFAC, Teal=0x137E84, Green=0x8DE35C,
    Blue=0x48D8FF, Sky=0x64D2FC, Berry=0xEF3755, Soil=0xBC6A51, Sand=0xFFD690,
    Pine=0x108E77, Bark=0x894741, Lilac=0xB18AFF;
constexpr uint32 Colors[]={0xFFAB28,0xFF5275,0x31C6FF,0xAC79FF,0x6BCC40};
constexpr int Ball=0,BoxMesh=1,Drum=2,PeakMesh=3;
inline FLinearColor Ink(uint32 h) {
    return FLinearColor::FromSRGBColor(FColor(h>>16,(h>>8)&255,h&255,255));
}
inline FVector W(Point p,float z=0){return FVector(414-p.y,p.x-800,z);}
inline FRotator VisitorFacing(const Game& game,const Critter& m){
    const Point v=game.heading(m.travel);
    // Board motion maps to (-v.y,v.x). Both models face local -X.
    return FVector(v.y,-v.x,0).Rotation();
}
inline FVector World(double x,double y,double z){return FVector(414-y,x-800,z);}
inline FVector Size(double x,double y,double z){return FVector(y,x,z);}
inline Point Dir(float a){return {FMath::Cos(a),FMath::Sin(a)};}
}
