#include "MainMenuGameMode.h"

#include "MainMenuPlayerController.h"

AMainMenuGameMode::AMainMenuGameMode()
{
	// 菜单关卡只挂菜单控制器
	PlayerControllerClass = AMainMenuPlayerController::StaticClass();

	// 不要默认角色和 HUD，否则菜单地图里会多出一个人
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
}
