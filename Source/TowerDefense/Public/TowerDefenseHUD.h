#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TowerDefenseSimulation.h"
#include "TowerDefenseControls.h"
#include "TowerDefenseHUD.generated.h"

class UInstancedStaticMeshComponent;
class USoundWaveProcedural;
class ACameraActor;
class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimSequence;

struct FTowerDefenseBatch
{
    UInstancedStaticMeshComponent* Part=nullptr;
    TArray<FTransform> Poses;
};

UCLASS()
class TOWERDEFENSE_API ATowerDefenseHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool DropSelection();
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
private:
    TDGame::Game G;
    TDGame::Controls Hand;
    TSharedPtr<class IInputProcessor> EscapeHandler;
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TObjectPtr<ACameraActor> View;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TArray<TObjectPtr<USkeletalMesh>> Visitors;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Moves;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> MonsterPaints;
    TArray<int32> PaintStarts;
    void PrepareMonsterPaints();
    UPROPERTY() TMap<int32,TObjectPtr<USkeletalMeshComponent>> ActorsById;
    TMap<int32,float> PreviousTravel;
    TMap<int32,int32> PreviousClip;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Sound;
    UPROPERTY() TObjectPtr<UFont> Face;
    UPROPERTY() TObjectPtr<UTexture2D> White;
    TMap<uint64,FTowerDefenseBatch> Batches;
    bool Frozen=true, Pause=false, Fast=false, Demo=false;
    int Hover=-1, Frame=0;
    float NoticeFor=0, Remainder=0, Tune=0;
    FString Notice, NoticeDetail;
    static constexpr float WaveIntroDuration=1.65f;
    float WaveIntroFor=0;
    float ScaleUI=1,DX=0,DY=0,MX=0,MY=0;
    void Mesh(int shape,uint32 tint,FVector pos,FVector size,FRotator rot=FRotator::ZeroRotator);
    bool Model(int shape,FVector pos,float scale=1.f,float yaw=0.f);
    bool AnimatedModel(const TDGame::Critter& m);
    void ClearDeparted();
    void Link(uint32 tint,FVector a,FVector b,float width);
    void Submit();
    void Island();
    void Animate();
    void Tower(const TDGame::Pad& pad);
    void Visitor(const TDGame::Critter& mob);
    void Tone(float hz,float seconds=.11f,float gain=.1f,float end=1.1f);
    void Choose(int i);
    void Launch();
    void Tell(FString message,FString detail=FString());
    void DrawAnnouncements();
    void DrawAttacks();
    void ResetRun();
    void Box(float x,float y,float w,float h,uint32 color,float radius=12,float alpha=1);
    void Line(float x,float y,float u,float v,float width,uint32 color);
    void Label(float x,float y,const FString& msg,float size,uint32 color,bool center=true);
    void Icon(int i,float x,float y,float s);
    FVector2D Screen(TDGame::Point p,float height=0) const;
};
