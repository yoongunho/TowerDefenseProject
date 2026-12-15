#include "TowerDefenseArt.h"

#if WITH_EDITOR
#include "Editor.h"
#include "HAL/IConsoleManager.h"
#include "AssetImportTask.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/FbxFactory.h"
#include "Factories/FbxImportUI.h"
#include "Factories/FbxStaticMeshImportData.h"
#include "Factories/FbxSkeletalMeshImportData.h"
#include "Factories/FbxAnimSequenceImportData.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/ScopedSlowTask.h"

namespace TDAssets
{
static bool OnDisk(const FString& Path) {
    return IFileManager::Get().FileExists(*FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension()));
}

// Author only missing assets. A saved mesh, material or clip belongs to the artist.
static bool SaveNew(UObject* Asset){
    if(!Asset)return false;
    auto* Pkg=Asset->GetOutermost();
    const FString Path=Pkg->GetName();
    if(!Path.StartsWith(TEXT("/Game/"))||OnDisk(Path))return false;
    Asset->SetFlags(RF_Public|RF_Standalone);
    if(!Asset->IsA<USkeleton>())FAssetRegistryModule::AssetCreated(Asset);
    Pkg->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    Args.SaveFlags=SAVE_NoError;
    const FString Filename=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename),true);
    bool ok=UPackage::SavePackage(Pkg,Asset,*Filename,Args);
    if(!ok)UE_LOG(LogTemp,Warning,TEXT("TowerDefense: could not save %s"),*Path);
    return ok;
}
static UMaterialInterface* PaintFor(FName Slot){
    FString Label=Slot.ToString();
    if(!Label.StartsWith(TEXT("Paint"))||Label.Len()<11)return nullptr;
    const FString Hex=Label.Mid(5,6);
    const FString Name=TEXT("MI_Paint")+Hex;
    const FString Path=Package(TEXT("Materials"),*Name);
    if(OnDisk(Path))return Read<UMaterialInstanceConstant>(TEXT("Materials"),*Name);
    auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Parent)return nullptr;
    UPackage* Pkg=CreatePackage(*Path);
    auto* Material=NewObject<UMaterialInstanceConstant>(Pkg,FName(*Name),RF_Public|RF_Standalone);
    Material->SetParentEditorOnly(Parent);
    Material->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")),FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
    Material->PostEditChange();
    SaveNew(Material);
    return Material;
}
static UObject* BringIn(const TCHAR* Folder,const TCHAR* Name,EFBXImportType Type,USkeleton* Rig){
    const FString Path=Package(Folder,Name);
    if(OnDisk(Path))return nullptr;
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/Folder/(FString(Name)+TEXT(".fbx")));
    if(!IFileManager::Get().FileExists(*File)){
        UE_LOG(LogTemp,Warning,TEXT("TowerDefense: no source %s"),*File);
        return nullptr;
    }
    TStrongObjectPtr<UFbxFactory> Factory(NewObject<UFbxFactory>());
    auto* Task=NewObject<UAssetImportTask>(Factory.Get());
    Task->bAutomated=true;
    Task->Filename=File;
    Task->DestinationName=Name;
    Task->DestinationPath=FPackageName::GetLongPackagePath(Path);
    Factory->AssetImportTask=Task;
    Factory->SetDetectImportTypeOnImport(false);
    UFbxImportUI* Opt=Factory->ImportUI;
    Task->Options=Opt;
    Opt->bAutomatedImportShouldDetectType=false;
    Opt->OriginalImportType=Type;
    Opt->MeshTypeToImport=Type;
    Opt->bImportAsSkeletal=Type!=FBXIT_StaticMesh;
    Opt->bImportMesh=Type!=FBXIT_Animation;
    Opt->bImportAnimations=Type==FBXIT_Animation;
    Opt->bImportTextures=false;
    Opt->bImportMaterials=false;
    Opt->bCreatePhysicsAsset=false;
    Opt->bOverrideFullName=true;
    Opt->Skeleton=Rig;
    Opt->StaticMeshImportData->bCombineMeshes=true;
    Opt->StaticMeshImportData->bBuildNanite=false;
    Opt->StaticMeshImportData->bAutoGenerateCollision=false;
    Opt->StaticMeshImportData->bGenerateLightmapUVs=false;
    Opt->SkeletalMeshImportData->bUseT0AsRefPose=false;
    Opt->SkeletalMeshImportData->bImportMorphTargets=false;
    Opt->SkeletalMeshImportData->bUpdateSkeletonReferencePose=false;
    Opt->AnimSequenceImportData->AnimationLength=FBXALIT_ExportedTime;
    Opt->AnimSequenceImportData->bImportBoneTracks=true;
    Opt->AnimSequenceImportData->bUseDefaultSampleRate=true;
    for(UFbxMeshImportData* Data:{static_cast<UFbxMeshImportData*>(Opt->SkeletalMeshImportData.Get()),static_cast<UFbxMeshImportData*>(Opt->StaticMeshImportData.Get())}){
        Data->bTransformVertexToAbsolute=true;
        Data->bBakePivotInVertex=false;
        Data->NormalImportMethod=FBXNIM_ImportNormals;
        Data->bImportMeshLODs=false;
    }
    for(UFbxAssetImportData* Data:{static_cast<UFbxAssetImportData*>(Opt->StaticMeshImportData.Get()),static_cast<UFbxAssetImportData*>(Opt->SkeletalMeshImportData.Get()),static_cast<UFbxAssetImportData*>(Opt->AnimSequenceImportData.Get())}){
        Data->ImportTranslation=FVector::ZeroVector;
        Data->ImportRotation=FRotator::ZeroRotator;
        Data->ImportUniformScale=1;
        Data->bConvertScene=true;Data->bForceFrontXAxis=false;Data->bConvertSceneUnit=true;
    }
    UClass* Class=Type==FBXIT_StaticMesh?UStaticMesh::StaticClass():Type==FBXIT_SkeletalMesh?USkeletalMesh::StaticClass():UAnimSequence::StaticClass();
    UPackage* Pkg=CreatePackage(*Path);
    Pkg->FullyLoad();
    bool Canceled=false;
    UObject* Result=Factory->ImportObject(Class,Pkg,FName(Name),RF_Public|RF_Standalone,File,TEXT(""),Canceled);
    Factory->CleanUp();
    if(!Result||Canceled){
        UE_LOG(LogTemp,Warning,TEXT("TowerDefense: FBX import failed for %s"),*File);return nullptr;
    }
    if(auto* SM=Cast<UStaticMesh>(Result)){
        for(FStaticMaterial& Slot:SM->GetStaticMaterials()){
            if(auto* Mat=PaintFor(Slot.ImportedMaterialSlotName.IsNone()?Slot.MaterialSlotName:Slot.ImportedMaterialSlotName))
                Slot.MaterialInterface=Mat;
        }
    }
    if(auto* SK=Cast<USkeletalMesh>(Result)){
        for(FSkeletalMaterial& Slot:SK->GetMaterials()){
            if(auto* Mat=PaintFor(Slot.ImportedMaterialSlotName.IsNone()?Slot.MaterialSlotName:Slot.ImportedMaterialSlotName))
                Slot.MaterialInterface=Mat;
        }
        if(!Rig&&SK->GetSkeleton())SaveNew(SK->GetSkeleton());
    }
    SaveNew(Result);
    return Result;
}
void ImportMissing(){
    if(!GIsEditor || !GEditor || IsRunningCommandlet() || GEditor->PlayWorld)return;
    // TD.ImportArt is an explicit recovery command only. Saving packages
    // before asset discovery finishes can run validation before registration.
    if(IAssetRegistry::GetChecked().IsLoadingAssets()){
        UE_LOG(LogTemp,Display,TEXT("TowerDefense: wait for asset discovery to finish, then retry TD.ImportArt."));
        return;
    }
    static bool Busy=false;
    if(Busy)return;
    TGuardValue<bool> Guard(Busy,true);
    int32 Missing=0;
    auto Count=[&](const TCHAR* folder,auto& names){
        for(const auto* name:names)if(!OnDisk(Package(folder,name)))++Missing;
    };
    Count(TEXT("Characters"),Characters);Count(TEXT("Animations"),Clips);
    Count(TEXT("Towers"),Towers);Count(TEXT("Environment"),Scenery);
    if(!Missing){UE_LOG(LogTemp,Display,TEXT("TowerDefense: all 20 art assets are present."));return;}
    FScopedSlowTask Work(Missing,FText::FromString(TEXT("타워디펜스 · 그래픽과 애니메이션 가져오는 중")));
    Work.MakeDialog(false);
    USkeleton* Shared=nullptr;
    for(const auto* Name:Characters){
        USkeletalMesh* Mesh=nullptr;
        if(OnDisk(Package(TEXT("Characters"),Name)))Mesh=Read<USkeletalMesh>(TEXT("Characters"),Name);
        else{
            Work.EnterProgressFrame(1,FText::FromString(Name));
            Mesh=Cast<USkeletalMesh>(BringIn(TEXT("Characters"),Name,FBXIT_SkeletalMesh,Shared));
        }
        if(Mesh && !Shared)Shared=Mesh->GetSkeleton();
    }
    auto Group=[&](const TCHAR* Folder,auto& Set,EFBXImportType Type){
        for(const auto* Name:Set)if(!OnDisk(Package(Folder,Name))){
            Work.EnterProgressFrame(1,FText::FromString(Name));
            BringIn(Folder,Name,Type,Type==FBXIT_Animation?Shared:nullptr);
        }
    };
    if(Shared)Group(TEXT("Animations"),Clips,FBXIT_Animation);
    Group(TEXT("Towers"),Towers,FBXIT_StaticMesh);
    Group(TEXT("Environment"),Scenery,FBXIT_StaticMesh);
    Missing=0;
    Count(TEXT("Characters"),Characters);Count(TEXT("Animations"),Clips);
    Count(TEXT("Towers"),Towers);Count(TEXT("Environment"),Scenery);
    if(Missing){UE_LOG(LogTemp,Warning,TEXT("TowerDefense: %d assets missing. Inspect FBX errors and retry TD.ImportArt."),Missing);}
    else {UE_LOG(LogTemp,Display,TEXT("TowerDefense: all 20 art assets are present."));}
}
static FAutoConsoleCommand ImportCommand(
    TEXT("TD.ImportArt"),
    TEXT("Import only missing Tower Defense models and animations outside Play mode."),
    FConsoleCommandDelegate::CreateStatic(&ImportMissing));
}
#endif