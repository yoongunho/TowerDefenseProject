#pragma once
#include "CoreMinimal.h"

namespace TDAssets
{
    inline constexpr const TCHAR* Characters[] = {TEXT("SK_Sprout"), TEXT("SK_Dash"), TEXT("SK_Guard"), TEXT("SK_Crown")};
    inline constexpr const TCHAR* Clips[] = {TEXT("A_Hop"), TEXT("A_Sprint"), TEXT("A_Stomp"), TEXT("A_RoyalMarch"), TEXT("A_Idle"), TEXT("A_Hit")};
    inline constexpr const TCHAR* Towers[] = {TEXT("SM_Seed"), TEXT("SM_Berry"), TEXT("SM_Frost"), TEXT("SM_Volt"), TEXT("SM_Nectar"), TEXT("SM_Pedestal")};
    inline constexpr const TCHAR* Scenery[] = {TEXT("SM_Block"), TEXT("SM_Fir"), TEXT("SM_Gate"), TEXT("SM_Camp")};
    inline FString Package(const TCHAR* Folder,const TCHAR* Name){
        return FString::Printf(TEXT("/Game/%s/%s"),Folder,Name);
    }
    template<typename T> T* Read(const TCHAR* Folder,const TCHAR* Name) {
        const FString File=Package(Folder,Name);
        return LoadObject<T>(nullptr,*(File+TEXT(".")+Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
#if WITH_EDITOR
    void ImportMissing();
#endif
}