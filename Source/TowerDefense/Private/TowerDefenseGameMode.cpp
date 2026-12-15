#include "TowerDefenseGameMode.h"
#include "TowerDefenseHUD.h"

ATowerDefenseGameMode::ATowerDefenseGameMode()
{
    bStartPlayersAsSpectators=true;
    HUDClass=ATowerDefenseHUD::StaticClass();
}
