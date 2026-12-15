#include "TowerDefense.h"
#include "Modules/ModuleManager.h"

// The cooked-ready source project ships native assets. Opening it must not
// import FBX files or dirty packages during the editor's initial asset scan.
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, TowerDefense, "TowerDefense");