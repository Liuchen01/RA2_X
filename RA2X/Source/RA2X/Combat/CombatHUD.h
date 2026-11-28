#pragma once

#include "CoreMinimal.h"
#include "StrategyHUD.h"
#include "PrototypeGameMode.h"
#include "CombatHUD.generated.h"

class ACombatUnit;
class APrototypeGameMode;

/**
 * 战斗原型 HUD：血条 + 存活计数 + 经济面板 + 胜负结算。
 * 不创建 UMG，全部使用 AHUD 即时绘制。
 */
UCLASS()
class ACombatHUD : public AStrategyHUD
{
	GENERATED_BODY()

public:
	ACombatHUD();

	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	/** 左侧地图区域的右边界；右侧指挥栏从这里开始。 */
	float GetMapViewportRight() const;

protected:
	virtual void NotifyHitBoxClick(FName BoxName) override;

	void DrawHealthBar(ACombatUnit* Unit);
	void DrawForceCounter(int32 FriendlyAlive, int32 EnemyAlive);
	void DrawSelectionBox();
	void DrawSidebarBackground();
	float GetSidebarWidth() const;
	float GetSidebarLeft() const;
	void DrawMatchup(const APrototypeGameMode* GameMode);
	void DrawEconomyPanel(const APrototypeGameMode* GameMode);
	void DrawBuildCategory(const APrototypeGameMode* GameMode, const TCHAR* Title,
		const TArray<FBuildOption>& Options, float& InOutY, float X, float Width,
		const TCHAR* HitBoxPrefix, int32 HotkeyBase);
	void DrawResourceNodes();
	void DrawSelectionInfo();
	void DrawTopBarControls();
	void DrawPauseOverlay();
	void DrawMatchResult();

	static constexpr float BarWidth = 46.0f;
	static constexpr float BarHeight = 4.0f;
	static constexpr float MaxDrawDistance = 5000.0f;

	FString PlayerFaction = TEXT("CN");

	/** 右侧建造栏当前页：0=单位，1=建筑 */
	int32 BuildPage = 0;

	/** 每个分类的滚动偏移 */
	int32 UnitScrollOffset = 0;
	int32 BuildingScrollOffset = 0;

	/** 当前分类列表顶部，用于滚动按钮命中判断 */
	float BuildListTop = 210.0f;

	FVector2D ReturnButtonPos = FVector2D::ZeroVector;
	FVector2D ReturnButtonSize = FVector2D::ZeroVector;

	FVector2D PauseButtonPos = FVector2D::ZeroVector;
	FVector2D PauseButtonSize = FVector2D::ZeroVector;
	FVector2D RestartButtonPos = FVector2D::ZeroVector;
	FVector2D RestartButtonSize = FVector2D::ZeroVector;
	FVector2D MenuButtonPos = FVector2D::ZeroVector;
	FVector2D MenuButtonSize = FVector2D::ZeroVector;
};