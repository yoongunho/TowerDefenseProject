#include "TowerDefenseHUD.h"
#include "TowerDefensePalette.h"
#include "TowerDefenseArt.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Sound/SoundWaveProcedural.h"
#include "UnrealClient.h"
#include "Misc/ConfigCacheIni.h"
#if WITH_EDITOR
#include "Engine/GameViewportClient.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#endif

using namespace TDArt;

#if WITH_EDITOR
// Give the first Esc to the focused game viewport before PIE's Stop command.
class FTowerDefenseEscape final : public IInputProcessor
{
    TWeakObjectPtr<ATowerDefenseHUD> Owner;
    bool Consumed=false;
public:
    explicit FTowerDefenseEscape(ATowerDefenseHUD* InOwner):Owner(InOwner){}
    void Tick(float,FSlateApplication&,TSharedRef<ICursor>) override {}
    bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Event) override {
        if(Event.GetKey()!=EKeys::Escape || !Owner.IsValid())return false;
        if(Event.IsRepeat())return Consumed;
        Consumed=false;
        UWorld* World=Owner->GetWorld();
        auto* Viewport=World?World->GetGameViewport():nullptr;
        if(!Viewport)return false;
        auto Widget=Viewport->GetGameViewportWidget();
        if(Widget.IsValid() && (Widget->HasKeyboardFocus() || Widget->HasFocusedDescendants()))
            Consumed=Owner->DropSelection();
        return Consumed;
    }
    bool HandleKeyUpEvent(FSlateApplication&,const FKeyEvent& Event) override {
        if(Event.GetKey()!=EKeys::Escape || !Consumed)return false;
        Consumed=false;return true;
    }
};
#endif

void ATowerDefenseHUD::BeginPlay()
{
    Super::BeginPlay();
#if WITH_EDITOR
    if(GetWorld()->WorldType==EWorldType::PIE && FSlateApplication::IsInitialized()){
        EscapeHandler=MakeShared<FTowerDefenseEscape>(this);
        FSlateApplication::Get().RegisterInputPreProcessor(EscapeHandler,0);
    }
#endif
    int32 savedVolume=Hand.Volume;
    if(GConfig && GConfig->GetInt(TEXT("TowerDefense.Audio"),TEXT("Volume"),savedVolume,GGameUserSettingsIni))
        Hand.setVolume(savedVolume);
    PlayerOwner->bShowMouseCursor=true;
    PlayerOwner->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    Stage=GetWorld()->SpawnActor<AActor>();
    auto* root=NewObject<USceneComponent>(Stage);
    Stage->SetRootComponent(root);
    root->RegisterComponent();
    View=GetWorld()->SpawnActor<ACameraActor>();
    const FRotator tilt(-60,0,0);
    View->SetActorLocationAndRotation(-tilt.Vector()*7200,tilt);
    auto* camera=View->GetCameraComponent();
    camera->bConstrainAspectRatio=false;
    camera->SetFieldOfView(12.68f);
    camera->PostProcessSettings.bOverride_AutoExposureMethod=true;
    camera->PostProcessSettings.AutoExposureMethod=AEM_Manual;
    camera->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    camera->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
    camera->PostProcessSettings.bOverride_AutoExposureBias=true;
    camera->PostProcessSettings.AutoExposureBias=0;
    camera->PostProcessSettings.bOverride_VignetteIntensity=true;
    camera->PostProcessSettings.VignetteIntensity=.16f;
    camera->PostProcessSettings.bOverride_ColorSaturation=true;
    camera->PostProcessSettings.ColorSaturation=FVector4(1,1,1,1.17);
    PlayerOwner->SetViewTarget(View);
    auto light=[&](FRotator rot,float intensity,uint32 hue,int32 priority) {
        auto* sun=GetWorld()->SpawnActor<ADirectionalLight>();
        auto* lamp=CastChecked<UDirectionalLightComponent>(sun->GetLightComponent());
        lamp->SetMobility(EComponentMobility::Movable);
        sun->SetActorRotation(rot);
        const bool shadows=priority==3;
        lamp->SetForwardShadingPriority(priority);
        lamp->SetIntensity(intensity);
        lamp->SetLightColor(Ink(hue));
        lamp->SetCastShadows(shadows);
        if(shadows) {
            lamp->SetDynamicShadowDistanceMovableLight(10000);
            lamp->SetDynamicShadowCascades(3);
            lamp->SetLightSourceAngle(4);
        }
    };
    light(FRotator(-54,128,0),3.45f,0xFFF3DF,3);
    light(FRotator(-42,-35,0),1.95f,0xC3E9FF,2);
    light(FRotator(-15,-144,0),1.28f,0xFFE4EC,1);
    for(const TCHAR* name:{TEXT("Sphere"),TEXT("Cube"),TEXT("Cylinder"),TEXT("Cone")})
        Shapes.Add(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),name,name)));
    for(auto* name:TDAssets::Towers)Shapes.Add(TDAssets::Read<UStaticMesh>(TEXT("Towers"),name));
    for(auto* name:TDAssets::Scenery)Shapes.Add(TDAssets::Read<UStaticMesh>(TEXT("Environment"),name));
    for(auto* name:TDAssets::Characters)Visitors.Add(TDAssets::Read<USkeletalMesh>(TEXT("Characters"),name));
    for(auto* name:TDAssets::Clips)Moves.Add(TDAssets::Read<UAnimSequence>(TEXT("Animations"),name));
    Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    PrepareMonsterPaints();
    Face=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    if(!Face)Face=GEngine->GetLargeFont();
    White=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
    Sound=NewObject<USoundWaveProcedural>(this);
    Sound->SetSampleRate(24000);Sound->NumChannels=1;Sound->Duration=INDEFINITELY_LOOPING_DURATION;
    Sound->bLooping=false;
    UGameplayStatics::PlaySound2D(this,Sound);
    Island();Submit();Frozen=false;
    Hand.clear();
    Demo=FParse::Param(FCommandLine::Get(),TEXT("TowerDefenseTest"));
    if(Demo){
        G.wave=6;G.gold=814;
        for(int i=0;i<5;++i)G.build(std::array<int,5>{50,51,53,56,32}[i],i);
        for(int index:{17,31,48,68,54,87,70,23})G.put(index);
        G.start();
        for(int i=0;i<660;++i)G.tick(1.f/60);
    }
    Animate();Submit();
}

bool ATowerDefenseHUD::DropSelection()
{
    if(!Hand.holding() && Hand.Focus<0)return false;
    Hand.clear();
    Hover=-1;
    NoticeFor=0;
    return true;
}

void ATowerDefenseHUD::EndPlay(const EEndPlayReason::Type Reason)
{
#if WITH_EDITOR
    if(EscapeHandler && FSlateApplication::IsInitialized())
        FSlateApplication::Get().UnregisterInputPreProcessor(EscapeHandler);
    EscapeHandler.Reset();
#endif
    Super::EndPlay(Reason);
}

void ATowerDefenseHUD::Mesh(int shape,uint32 tint,FVector pos,FVector size,FRotator rot)
{
    if(!Shapes.IsValidIndex(shape)||!Shapes[shape]||(shape<4&&!Paint))return;
    uint64 id=(uint64(Frozen)<<40)|(uint64(shape)<<32)|tint;
    FTowerDefenseBatch& b=Batches.FindOrAdd(id);
    if(!b.Part){
        auto* part=NewObject<UInstancedStaticMeshComponent>(Stage);
        part->SetupAttachment(Stage->GetRootComponent());
        part->SetMobility(EComponentMobility::Movable);
        part->SetStaticMesh(Shapes[shape]);
        part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        part->SetCanEverAffectNavigation(false);
        if(shape<4){
            auto* dyn=UMaterialInstanceDynamic::Create(Paint,part);
            dyn->SetVectorParameterValue(TEXT("Color"),Ink(tint));
            part->SetMaterial(0,dyn);
        }
        part->RegisterComponent();
        b.Part=part;
    }
    b.Poses.Emplace(rot,pos,size*.01);
}

bool ATowerDefenseHUD::Model(int shape,FVector pos,float scale,float yaw)
{
    if(!Shapes.IsValidIndex(shape)||!Shapes[shape])return false;
    Mesh(shape,0,pos,FVector(100*scale),FRotator(0,yaw,0));
    return true;
}

// BasicShapeMaterial supports the instanced scenery, but its shader map does
// not contain the GPU skinning permutation. Keep the two palettes separate.
void ATowerDefenseHUD::PrepareMonsterPaints()
{
    MonsterPaints.Reset();
    PaintStarts.Init(INDEX_NONE,Visitors.Num());
    UMaterialInterface* Parent=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/TemplateResources/M_Template_Master.M_Template_Master"));
    const FName Diffuse(TEXT("DiffuseColor"));
    FLinearColor Probe;
    if(!Parent || !Parent->CheckMaterialUsage(MATUSAGE_SkeletalMesh) ||
        !Parent->GetVectorParameterValue(FMaterialParameterInfo(Diffuse),Probe)){
        UE_LOG(LogTemp,Warning,TEXT("TowerDefense: skeletal palette unavailable. Using procedural visitors."));
        return;
    }
    Parent->EnsureIsComplete();
    TMap<FColor,UMaterialInstanceDynamic*> Palette;
    for(int32 Type=0;Type<Visitors.Num();++Type){
        USkeletalMesh* ModelAsset=Visitors[Type];
        if(!ModelAsset)continue;
        const auto& Slots=ModelAsset->GetMaterials();
        if(Slots.IsEmpty())continue;
        const int32 Start=MonsterPaints.Num();
        for(const FSkeletalMaterial& Slot:Slots){
            UMaterialInterface* Original=Slot.MaterialInterface;
            FString Label=Original?Original->GetName():Slot.MaterialSlotName.ToString();
            if(!Label.RemoveFromStart(TEXT("MI_Paint")) && !Label.RemoveFromStart(TEXT("Paint"))){
                // Preserve hand-authored replacement materials that support skinning.
                if(Original && Original->CheckMaterialUsage(MATUSAGE_SkeletalMesh)){
                    MonsterPaints.Add(Original);
                    continue;
                }
                break;
            }
            if(Label.Len()!=6)break;
            FLinearColor Shade=FLinearColor::FromSRGBColor(FColor::FromHex(Label));
            if(Original){
                FLinearColor OverrideColor;
                if(Original->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")),OverrideColor,true))
                    Shade=OverrideColor;
            }
            Shade.A=1;
            const FColor Key=Shade.ToFColor(true);
            UMaterialInstanceDynamic*& PaintSlot=Palette.FindOrAdd(Key);
            if(!PaintSlot){
                PaintSlot=UMaterialInstanceDynamic::Create(Parent,this);
                if(!PaintSlot)break;
                PaintSlot->SetVectorParameterValue(Diffuse,Shade);
                PaintSlot->SetScalarParameterValue(TEXT("Metallic"),0.f);
                PaintSlot->SetScalarParameterValue(TEXT("Roughness"),.62f);
            }
            if(!PaintSlot->CheckMaterialUsage(MATUSAGE_SkeletalMesh))break;
            MonsterPaints.Add(PaintSlot);
        }
        if(MonsterPaints.Num()-Start==Slots.Num()){
            PaintStarts[Type]=Start;
            UE_LOG(LogTemp,Display,TEXT("TowerDefense: %s ready with %d skeletal paint slots."),*ModelAsset->GetName(),Slots.Num());
        }else{
            MonsterPaints.SetNum(Start);
            UE_LOG(LogTemp,Warning,TEXT("TowerDefense: incomplete palette for %s. Using procedural visitor."),*ModelAsset->GetName());
        }
    }
}

bool ATowerDefenseHUD::AnimatedModel(const Critter& m)
{
    if(!Visitors.IsValidIndex(m.type)||!Visitors[m.type]||!Moves[m.type])return false;
    if(!PaintStarts.IsValidIndex(m.type)||PaintStarts[m.type]==INDEX_NONE)return false;
    const int32 First=PaintStarts[m.type];
    const int32 SlotCount=Visitors[m.type]->GetMaterials().Num();
    if(SlotCount<=0 || !MonsterPaints.IsValidIndex(First+SlotCount-1))return false;
    const float size=m.type==3?1.70f:m.type==2?1.21f:m.type==1?.82f:1.f;
    auto& Ref=ActorsById.FindOrAdd(m.id);
    if(!Ref){
        Ref=NewObject<USkeletalMeshComponent>(Stage);
        Ref->SetupAttachment(Stage->GetRootComponent());
        Ref->SetSkeletalMesh(Visitors[m.type]);
        // Install the full palette before registration creates the scene proxy.
        for(int32 Slot=0;Slot<SlotCount;++Slot)
            Ref->SetMaterial(Slot,MonsterPaints[First+Slot]);
        Ref->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ref->SetCanEverAffectNavigation(false);
        Ref->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        Ref->RegisterComponent();
        PreviousClip.Add(m.id,-1);
        PreviousTravel.Add(m.id,m.travel);
    }
    USkeletalMeshComponent* Part=Ref.Get();
    int32 Clip=m.type;
    bool Waiting=FMath::IsNearlyEqual(PreviousTravel.FindRef(m.id),m.travel,.001f);
    if(m.flash>0 && Moves[5])Clip=5;
    else if(Waiting && Moves[4])Clip=4;
    PreviousTravel.Add(m.id,m.travel);
    if(PreviousClip.FindRef(m.id)!=Clip){
        Part->PlayAnimation(Moves[Clip],Clip!=5);
        Part->SetPlayRate(0);
        PreviousClip.Add(m.id,Clip);
    }
    float phase=Clip==5?FMath::Clamp(1.f-m.flash/.105f,0.f,1.f):
        FMath::Fmod((Clip==4?G.clock*.625f:m.travel/(m.type==1?80.f:66.f))+.27f*m.id,1.f);
    Part->SetPosition(phase*Moves[Clip]->GetPlayLength(),false);
    Part->SetWorldTransform(FTransform(VisitorFacing(G,m),W(m.p,2.5f),FVector(size)));
    if(m.ice>0||m.venom>0){
        const uint32 tint=m.ice>0?Blue:Green;
        for(int i=0;i<3;++i)Mesh(Ball,tint,W(m.p+Dir(G.clock*3+i*2.0944f)*(18*size),42*size),FVector(5*size));
    }
    return true;
}

void ATowerDefenseHUD::ClearDeparted()
{
    for(auto it=ActorsById.CreateIterator();it;++it){
        const int32 id=it.Key();
        if(std::any_of(G.mobs.begin(),G.mobs.end(),[id](const Critter& m){return m.id==id;}))continue;
        if(it.Value())it.Value()->DestroyComponent();
        PreviousClip.Remove(id);
        PreviousTravel.Remove(id);
        it.RemoveCurrent();
    }
}

void ATowerDefenseHUD::Link(uint32 tint,FVector a,FVector b,float width)
{
    FVector delta=b-a;
    Mesh(Drum,tint,(a+b)*.5,FVector(width,width,delta.Length()),FRotationMatrix::MakeFromZ(delta).Rotator());
}
void ATowerDefenseHUD::Submit()
{
    for(auto& it:Batches){
        if(bool(it.Key>>40)!=Frozen)continue;
        FTowerDefenseBatch& b=it.Value;
        int n=b.Poses.Num();
        if(n!=b.Part->GetInstanceCount()){
            b.Part->ClearInstances();
            if(n)b.Part->AddInstances(b.Poses,false,false,false);
        }
        else if(n)b.Part->BatchUpdateInstancesTransforms(0,b.Poses,false,true,true);
        b.Poses.Reset();
    }
}
void ATowerDefenseHUD::Tone(float hz,float seconds,float gain,float end)
{
    if(!Sound||Hand.Volume==0||Sound->GetAvailableAudioByteCount()>9600)return;
    gain*=Hand.gain();
    TArray<int16> samples;
    int n=int(seconds*24000);
    samples.SetNumUninitialized(n);
    for(int i=0;i<n;++i){
        float u=i/float(n),phase=2*PI*hz*(i/24000.f)*(1+(end-1)*u*.5f);
        samples[i]=int16(30000*gain*FMath::Min(1.f,u*24)*(1-u)*(1-u)*(FMath::Sin(phase)+.25f*FMath::Sin(phase*2)));
    }
    Sound->QueueAudio(reinterpret_cast<uint8*>(samples.GetData()),n*2);
}
void ATowerDefenseHUD::Tell(FString message,FString detail){
    Notice=MoveTemp(message);
    NoticeDetail=MoveTemp(detail);
    NoticeFor=NoticeDetail.IsEmpty()?1.9f:2.4f;
}
void ATowerDefenseHUD::Choose(int i){Hand.select(i);NoticeFor=0;Tone(480+50*i,.075f);}
void ATowerDefenseHUD::Launch(){
    if(G.running||Pause||G.ended())return;
    if(!G.wave&&G.gold>=70&&std::none_of(G.pads.begin(),G.pads.end(),[](const Pad& p){return p.kind>=0;})){Tell(TEXT("먼저 잔디에 타워를 세워 보세요"));return;}
    G.start();Hand.clear();NoticeFor=0;WaveIntroFor=WaveIntroDuration;Tone(420,.24f,.16f,2);
}
void ATowerDefenseHUD::ResetRun(){
    G=Game();ClearDeparted();Pause=false;Fast=false;Hand.clear();NoticeFor=0;WaveIntroFor=0;Remainder=0;Tone(660);
}
void ATowerDefenseHUD::Tick(float dt)
{
    Super::Tick(dt);
    if(!View||!PlayerOwner)return;
    if(PlayerOwner->GetViewTarget()!=View)PlayerOwner->SetViewTarget(View);
    int32 x=0,y=0;PlayerOwner->GetViewportSize(x,y);
    float aspect=x/float(FMath::Max(y,1));
    float fov=FMath::RadiansToDegrees(2*FMath::Atan(FMath::Max(1600.f,900*aspect)/14400));
    View->GetCameraComponent()->SetFieldOfView(fov);
    if(!Pause&&!G.ended()){
        // HUD timing stays readable at both simulation speeds.
        NoticeFor=FMath::Max(0.f,NoticeFor-dt);
        WaveIntroFor=FMath::Max(0.f,WaveIntroFor-dt);
        int kills=G.kills,life=G.lives;
        bool active=G.running;
        Remainder+=FMath::Min(.15f,dt)*(Fast?2:1);
        while(Remainder>=1.f/60){G.tick(1.f/60);Remainder-=1.f/60;}
        Tune-=dt;
        if(G.ended())Tone(G.won?520:370,.55f,.19f,G.won?2.f:.33f);
        else if(active&&!G.running){
            Tone(540,.25f,.16f,2.2f);
            Tell(FString::Printf(TEXT("웨이브 완료   +%d 골드"),35+G.wave*4));
        }else if(life!=G.lives)Tone(265,.22f,.17f,.45f);
        else if(kills!=G.kills)Tone(700+35*(G.kills%5),.09f,.085f,1.8f);
        else if(Tune<=0){
            for(const auto& p:G.pads)if(p.kick>.15f){
                Tone(290+65*p.kind,.058f,.047f,.53f);Tune=.095f;break;
            }
        }
        Animate();Submit();
    }
    if(Demo&&++Frame==90)FScreenshotRequest::RequestScreenshot(TEXT("TowerDefense.png"),true,false);
}
