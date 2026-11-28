#include "CombatHUD.h"

#include "CombatUnit.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "PrototypeGameMode.h"
#include "ResourceNode.h"
#include "StrategyPlayerController.h"

ACombatHUD::ACombatHUD()
{
	PrimaryActorTick.bCanEverTick = false;
	SelectionBoxColor = FLinearColor(0.91f, 0.64f, 0.24f, 0.12f);
}

void ACombatHUD::BeginPlay()
{
	AActor::BeginPlay();
}

void ACombatHUD::DrawHUD()
{
	if (!Canvas || !PlayerOwner)
	{
		return;
	}

	// 本 HUD 直接继承 AHUD 绘制，不调用会创建模板 UI 的 Super::DrawHUD()，
	// 因此需要自己清空每帧命中框，否则同名 AddHitBox 会一直报警。
	HitBoxMap.Reset();
	HitBoxHits.Reset();

	// 本类完全接管绘制，跳过会创建模板 UMG 的 AStrategyHUD::DrawHUD。
	DrawSidebarBackground();
	DrawSelectionBox();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const APrototypeGameMode* GameMode = GetWorld()->GetAuthGameMode<APrototypeGameMode>();
	if (GameMode)
	{
		PlayerFaction = GameMode->GetPlayerFaction();
	}

	int32 FriendlyAlive = 0;
	int32 EnemyAlive = 0;

	const FVector ViewLocation = PlayerOwner->GetPawn()
		? PlayerOwner->GetPawn()->GetActorLocation()
		: FVector::ZeroVector;

	for (TActorIterator<ACombatUnit> It(World); It; ++It)
	{
		ACombatUnit* Unit = *It;
		if (!IsValid(Unit) || Unit->IsDead())
		{
			continue;
		}

		if (Unit->GetFactionId() == PlayerFaction)
		{
			++FriendlyAlive;
		}
		else if (!Unit->GetFactionId().IsEmpty())
		{
			++EnemyAlive;
		}

		if (FVector::Dist(ViewLocation, Unit->GetActorLocation()) <= MaxDrawDistance)
		{
			DrawHealthBar(Unit);
		}
	}

	DrawForceCounter(FriendlyAlive, EnemyAlive);
	DrawMatchup(GameMode);
	DrawEconomyPanel(GameMode);
	DrawResourceNodes();
	DrawSelectionInfo();
	DrawTopBarControls();
	DrawPauseOverlay();
	DrawMatchResult();

	// 侧栏空白也吃掉点击，防止点面板边缘时把单位派到地图外。
	AddHitBox(FVector2D(GetSidebarLeft(), 0.0f),
		FVector2D(GetSidebarWidth(), Canvas->SizeY), FName("SidebarBlock"), true, 45);
}

float ACombatHUD::GetMapViewportRight() const
{
	return GetSidebarLeft();
}

float ACombatHUD::GetSidebarWidth() const
{
	return Canvas ? FMath::Clamp(Canvas->SizeX * 0.22f, 320.0f, 420.0f) : 360.0f;
}

float ACombatHUD::GetSidebarLeft() const
{
	return Canvas ? Canvas->SizeX - GetSidebarWidth() : 0.0f;
}

void ACombatHUD::DrawSidebarBackground()
{
	if (!Canvas)
	{
		return;
	}

	const float SidebarLeft = GetSidebarLeft();
	const float SidebarWidth = GetSidebarWidth();
	DrawRect(FLinearColor(0.025f, 0.032f, 0.040f, 0.96f), SidebarLeft, 0.0f, SidebarWidth, Canvas->SizeY);
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.70f), SidebarLeft, 0.0f, 2.0f, Canvas->SizeY);

	// 面板内部轻量分隔线，模拟红警侧栏分区，不引入贴图。
	for (float Y = 150.0f; Y < Canvas->SizeY - 90.0f; Y += 76.0f)
	{
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.035f), SidebarLeft + 14.0f, Y, SidebarWidth - 28.0f, 1.0f);
	}
}

void ACombatHUD::DrawSelectionBox()
{
	if (!bDrawBox || !Canvas || BoxStart.X >= GetSidebarLeft())
	{
		return;
	}

	const float DrawWidth = FMath::Min(BoxSize.X, GetSidebarLeft() - BoxStart.X);
	DrawRect(SelectionBoxColor, BoxStart.X, BoxStart.Y, DrawWidth, BoxSize.Y);

	if (AStrategyPlayerController* StrategyPC = Cast<AStrategyPlayerController>(PlayerOwner))
	{
		TArray<AStrategyUnit*> BoxedUnits;
		GetActorsInSelectionRectangle(BoxStart, BoxCurrentPosition, BoxedUnits, true);

		// 侧栏覆盖区域不参与框选。
		const float SidebarLeft = GetSidebarLeft();
		BoxedUnits.RemoveAll([this, SidebarLeft](const AStrategyUnit* Unit)
		{
			FVector2D ScreenPos;
			return !Unit || !PlayerOwner
				|| !PlayerOwner->ProjectWorldLocationToScreen(Unit->GetActorLocation(), ScreenPos, true)
				|| ScreenPos.X >= SidebarLeft;
		});
		StrategyPC->DragSelectUnits(BoxedUnits);
	}
}

void ACombatHUD::DrawHealthBar(ACombatUnit* Unit)
{
	if (!Unit || !PlayerOwner)
	{
		return;
	}

	const FVector WorldTop = Unit->GetActorLocation() + FVector(0.0f, 0.0f, 105.0f);

	FVector2D ScreenPos;
	if (!PlayerOwner->ProjectWorldLocationToScreen(WorldTop, ScreenPos, true))
	{
		return;
	}

	const float X = static_cast<float>(ScreenPos.X) - BarWidth * 0.5f;
	const float Y = static_cast<float>(ScreenPos.Y);
	const float Fraction = Unit->GetHealthFraction();

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), X, Y, BarWidth, BarHeight);

	FLinearColor Fill;
	if (Fraction > 0.6f)
	{
		Fill = FLinearColor(0.25f, 0.85f, 0.30f);
	}
	else if (Fraction > 0.3f)
	{
		Fill = FLinearColor(0.95f, 0.80f, 0.20f);
	}
	else
	{
		Fill = FLinearColor(0.90f, 0.25f, 0.20f);
	}

	const float FillWidth = BarWidth * Fraction;
	if (FillWidth > 0.5f)
	{
		DrawRect(Fill, X, Y, FillWidth, BarHeight);
	}
}

void ACombatHUD::DrawForceCounter(int32 FriendlyAlive, int32 EnemyAlive)
{
	if (!Canvas)
	{
		return;
	}

	const FString Text = FString::Printf(TEXT("剩余:  我方 %d  /  敌方 %d"), FriendlyAlive, EnemyAlive);
	const float TextWidth = static_cast<float>(Text.Len()) * 9.0f;
	const float MapWidth = GetSidebarLeft();
	DrawText(Text, FLinearColor(0.96f, 0.94f, 0.89f),
		(MapWidth - TextWidth) * 0.5f, 20.0f, nullptr, 1.5f);
}

void ACombatHUD::DrawMatchup(const APrototypeGameMode* GameMode)
{
	if (!Canvas || !GameMode)
	{
		return;
	}

	// 地图左上角只保留对局信息；建造/经济/设置全部移入右侧指挥栏。
	const FString Text = FString::Printf(TEXT("%s  vs  %s   ·   %s"),
		*GameMode->GetPlayerFaction(), *GameMode->GetEnemyFaction(), *GameMode->GetMapName());
	DrawText(Text, FLinearColor(0.91f, 0.64f, 0.24f),
		24.0f, 52.0f, nullptr, 1.15f);

	DrawText(TEXT("左键拖框选择 · 左键点地图移动 · 左键点敌人攻击 · 左键点矿脉采矿"),
		FLinearColor(0.62f, 0.60f, 0.55f),
		24.0f, Canvas->SizeY - 30.0f, nullptr, 0.95f);
}

void ACombatHUD::DrawBuildCategory(const APrototypeGameMode* GameMode, const TCHAR* Title,
	const TArray<FBuildOption>& Options, float& InOutY, float X, float Width,
	const TCHAR* HitBoxPrefix, int32 HotkeyBase)
{
	if (!Canvas || !GameMode)
	{
		return;
	}

	DrawText(Title, FLinearColor(0.91f, 0.64f, 0.24f), X, InOutY, nullptr, 0.92f);
	InOutY += 22.0f;

	const float RowHeight = 34.0f;
	const float RowGap = 4.0f;
	const float BottomLimit = Canvas->SizeY - 152.0f;
	const int32 VisibleRows = FMath::Max(1, FMath::FloorToInt((BottomLimit - InOutY) / (RowHeight + RowGap)));
	const int32 MaxOffset = FMath::Max(0, Options.Num() - VisibleRows);
	int32& ScrollOffset = FCString::Strcmp(HitBoxPrefix, TEXT("Unit")) == 0
		? UnitScrollOffset : BuildingScrollOffset;
	ScrollOffset = FMath::Clamp(ScrollOffset, 0, MaxOffset);

	for (int32 Index = ScrollOffset; Index < Options.Num() && Index < ScrollOffset + VisibleRows; ++Index)
	{
		const FBuildOption& Option = Options[Index];
		const float RowY = InOutY + (Index - ScrollOffset) * (RowHeight + RowGap);
		const bool bAffordable = GameMode->GetFactionGold(GameMode->GetPlayerFaction()) >= Option.Cost;
		const bool bUnlocked = Option.RequiredBuilding.IsEmpty()
			|| GameMode->HasCompletedBuilding(GameMode->GetPlayerFaction(), Option.RequiredBuilding)
			|| GameMode->HasBuildingRole(GameMode->GetPlayerFaction(), Option.RequiredBuilding);

		DrawRect(bAffordable && bUnlocked
			? FLinearColor(0.91f, 0.64f, 0.24f, 0.13f)
			: FLinearColor(0.15f, 0.15f, 0.15f, 0.48f),
			X, RowY, Width, RowHeight);
		DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, bAffordable && bUnlocked ? 0.55f : 0.15f),
			X, RowY + RowHeight - 1.0f, Width, 1.0f);

		const int32 Hotkey = HotkeyBase + (Index - ScrollOffset);
		if (Hotkey >= 1 && Hotkey <= 9)
		{
			DrawText(FString::FromInt(Hotkey), FLinearColor(0.96f, 0.90f, 0.68f),
				X + 6.0f, RowY + 9.0f, nullptr, 0.85f);
		}

		const FLinearColor TextColor = bAffordable && bUnlocked
			? FLinearColor(0.95f, 0.92f, 0.82f)
			: FLinearColor(0.47f, 0.45f, 0.41f);
		DrawText(Option.Name, TextColor, X + 25.0f, RowY + 4.0f, nullptr, 0.82f);
		DrawText(FString::Printf(TEXT("%d 金  %.0fs%s"), Option.Cost, Option.BuildSeconds,
			bUnlocked ? TEXT("") : TEXT("  未解锁")), TextColor, X + 25.0f, RowY + 18.0f, nullptr, 0.66f);

		AddHitBox(FVector2D(X, RowY), FVector2D(Width, RowHeight),
			FName(*(FString(HitBoxPrefix) + Option.AssetCode)), true, 70);
	}

	InOutY += VisibleRows * (RowHeight + RowGap) + 4.0f;
	if (MaxOffset > 0)
	{
		DrawText(FString::Printf(TEXT("滚动 %d/%d"), ScrollOffset + 1, MaxOffset + 1),
			FLinearColor(0.58f, 0.55f, 0.48f), X, InOutY, nullptr, 0.72f);
		InOutY += 16.0f;
	}
}

void ACombatHUD::DrawEconomyPanel(const APrototypeGameMode* GameMode)
{
	if (!Canvas || !GameMode)
	{
		return;
	}

	const float SidebarLeft = GetSidebarLeft();
	const float SidebarWidth = GetSidebarWidth();
	const float Pad = 14.0f;
	const float ContentX = SidebarLeft + Pad;
	const float ContentW = SidebarWidth - Pad * 2.0f;

	const int32 Gold = GameMode->GetFactionGold(GameMode->GetPlayerFaction());
	const int32 Income = GameMode->GetFactionIncome(GameMode->GetPlayerFaction());
	const int32 NodesLeft = GameMode->GetRemainingResourceNodeCount();
	const int32 Miners = GameMode->GetMiningVehicleCount(GameMode->GetPlayerFaction());
	const int32 Power = GameMode->GetPlayerPower();
	const int32 PowerCap = GameMode->GetPlayerPowerCapacity();
	const int32 PowerUse = GameMode->GetFactionPowerUse(GameMode->GetPlayerFaction());
	const int32 Pop = GameMode->GetPlayerPopulation();
	const int32 PopCap = GameMode->GetPlayerPopulationCap();

	// ---- 红警式侧栏头：资金、电力、人口 ----
	DrawText(TEXT("指挥中心 / COMMAND"), FLinearColor(0.91f, 0.64f, 0.24f),
		ContentX, 12.0f, nullptr, 1.0f);
	DrawText(FString::Printf(TEXT("$ %d"), Gold), FLinearColor(0.98f, 0.91f, 0.70f),
		ContentX, 35.0f, nullptr, 1.65f);
	DrawText(FString::Printf(TEXT("电力 %d/%d   人口 %d/%d"), PowerCap, PowerUse, Pop, PopCap),
		Power > 0 ? FLinearColor(0.54f, 0.86f, 0.52f) : FLinearColor(0.92f, 0.36f, 0.28f),
		ContentX, 67.0f, nullptr, 0.76f);
	DrawText(FString::Printf(TEXT("采矿 %d/秒  矿车 %d  矿脉 %d"), Income, Miners, NodesLeft),
		FLinearColor(0.68f, 0.66f, 0.60f), ContentX, 88.0f, nullptr, 0.72f);

	// ---- 页签 ----
	const float TabY = 112.0f;
	const float TabH = 30.0f;
	const float TabW = ContentW * 0.5f - 2.0f;
	auto DrawTab = [&](int32 Page, const TCHAR* Label)
	{
		const bool bSelected = BuildPage == Page;
		DrawRect(bSelected ? FLinearColor(0.91f, 0.64f, 0.24f, 0.28f)
			: FLinearColor(0.14f, 0.14f, 0.14f, 0.65f),
			ContentX + Page * (TabW + 4.0f), TabY, TabW, TabH);
		DrawText(Label, bSelected ? FLinearColor(0.98f, 0.91f, 0.70f)
			: FLinearColor(0.60f, 0.58f, 0.52f),
			ContentX + Page * (TabW + 4.0f) + 12.0f, TabY + 8.0f, nullptr, 0.84f);
	};
	DrawTab(0, TEXT("单位"));
	DrawTab(1, TEXT("建筑 / 防御"));
	AddHitBox(FVector2D(ContentX, TabY), FVector2D(TabW, TabH), FName("BuildPageUnits"), true, 75);
	AddHitBox(FVector2D(ContentX + TabW + 4.0f, TabY), FVector2D(TabW, TabH), FName("BuildPageBuildings"), true, 75);

	const TArray<FBuildOption>& Options = BuildPage == 0
		? GameMode->GetPlayerBuildOptions() : GameMode->GetPlayerBuildingOptions();
	const TCHAR* Title = BuildPage == 0 ? TEXT("生产单位") : TEXT("建造设施");
	const TCHAR* Prefix = BuildPage == 0 ? TEXT("Unit") : TEXT("Build");

	BuildListTop = TabY + TabH + 10.0f;
	float ListY = BuildListTop;
	DrawBuildCategory(GameMode, Title, Options, ListY, ContentX, ContentW, Prefix, 1);

	// 滚动按钮固定在列表底部，不遮挡选中面板。
	const float ScrollY = Canvas->SizeY - 116.0f;
	const float ScrollW = ContentW * 0.5f - 2.0f;
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.12f), ContentX, ScrollY, ScrollW, 24.0f);
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.12f), ContentX + ScrollW + 4.0f, ScrollY, ScrollW, 24.0f);
	DrawText(TEXT("▲ 上一页"), FLinearColor(0.74f, 0.70f, 0.60f), ContentX + 10.0f, ScrollY + 5.0f, nullptr, 0.72f);
	DrawText(TEXT("▼ 下一页"), FLinearColor(0.74f, 0.70f, 0.60f), ContentX + ScrollW + 14.0f, ScrollY + 5.0f, nullptr, 0.72f);
	AddHitBox(FVector2D(ContentX, ScrollY), FVector2D(ScrollW, 24.0f), FName("BuildScrollUp"), true, 72);
	AddHitBox(FVector2D(ContentX + ScrollW + 4.0f, ScrollY), FVector2D(ScrollW, 24.0f), FName("BuildScrollDown"), true, 72);

	const int32 QueueCount = GameMode->GetFactionQueueCount(GameMode->GetPlayerFaction())
		+ GameMode->GetFactionGenericQueueCount(GameMode->GetPlayerFaction());
	float StatusY = ScrollY + 29.0f;
	if (QueueCount > 0)
	{
		FString Head = GameMode->GetFactionGenericQueueName(GameMode->GetPlayerFaction());
		float Remaining = GameMode->GetFactionGenericQueueRemaining(GameMode->GetPlayerFaction());
		if (Head.IsEmpty())
		{
			Head = APrototypeGameMode::GetAssetName(APrototypeGameMode::GetInfantryCode(
				GameMode->GetPlayerFaction(), GameMode->GetFactionQueueTier(GameMode->GetPlayerFaction())));
			Remaining = GameMode->GetFactionQueueRemaining(GameMode->GetPlayerFaction());
		}
		DrawText(FString::Printf(TEXT("生产中 %s %.1fs · 队列 %d"), *Head, Remaining, QueueCount),
			FLinearColor(0.91f, 0.64f, 0.24f), ContentX, StatusY, nullptr, 0.72f);
		StatusY += 15.0f;
	}

	if (GameMode->IsPlacingBuilding())
	{
		DrawText(TEXT("左键放置建筑 · 右键取消"), FLinearColor(0.95f, 0.78f, 0.36f),
			ContentX, StatusY, nullptr, 0.76f);
	}
	else if (GameMode->GetPlayerBuildingCount() > 0)
	{
		const float Progress = GameMode->GetPlayerBuildingProgress();
		DrawText(FString::Printf(TEXT("建造中 %d%%"), FMath::RoundToInt(Progress * 100.0f)),
			FLinearColor(0.91f, 0.64f, 0.24f), ContentX, StatusY, nullptr, 0.72f);
		DrawRect(FLinearColor(0.12f, 0.12f, 0.12f, 0.75f), ContentX, StatusY + 15.0f, ContentW, 4.0f);
		DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.8f), ContentX, StatusY + 15.0f, ContentW * Progress, 4.0f);
	}
	else if (!GameMode->GetLastPlayerTrainMessage().IsEmpty())
	{
		DrawText(GameMode->GetLastPlayerTrainMessage(),
			GameMode->DidLastPlayerTrainSucceed()
				? FLinearColor(0.35f, 0.88f, 0.42f) : FLinearColor(0.90f, 0.32f, 0.26f),
			ContentX, StatusY, nullptr, 0.70f);
	}
}

void ACombatHUD::DrawSelectionInfo()
{
	if (!Canvas || !PlayerOwner)
	{
		return;
	}

	AStrategyPlayerController* PC = Cast<AStrategyPlayerController>(PlayerOwner);
	if (!PC)
	{
		return;
	}

	const TArray<AStrategyUnit*>& Selected = PC->GetSelectedUnits();
	if (Selected.Num() == 0)
	{
		return;
	}

	const float SidebarLeft = GetSidebarLeft();
	const float SidebarWidth = GetSidebarWidth();
	const float X = SidebarLeft + 18.0f;
	const float PanelW = SidebarWidth - 36.0f;
	const float PanelH = 32.0f + FMath::Min(Selected.Num(), 4) * 24.0f;
	const float Y = Canvas->SizeY - PanelH - 92.0f;
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.06f), X, Y, PanelW, PanelH);
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.55f), X, Y, PanelW, 1.0f);
	DrawText(FString::Printf(TEXT("选中 %d 个单位"), Selected.Num()),
		FLinearColor(0.91f, 0.64f, 0.24f), X + 10.0f, Y + 8.0f, nullptr, 0.95f);

	for (int32 Index = 0; Index < Selected.Num() && Index < 4; ++Index)
	{
		const ACombatUnit* Unit = Cast<ACombatUnit>(Selected[Index]);
		if (!IsValid(Unit) || Unit->IsDead())
		{
			continue;
		}

		const FString& Code = Unit->GetAssetCode();
		const TCHAR* Kind = Unit->IsHarvester() ? TEXT("采矿车")
			: Unit->IsEngineer() ? TEXT("工程师")
			: Unit->IsAir() ? TEXT("空军")
			: Unit->IsVehicle() ? TEXT("载具")
			: Unit->IsDefense() ? TEXT("防御")
			: Unit->IsBuilding() ? TEXT("建筑")
			: Code.EndsWith(TEXT("_INF_003")) ? TEXT("特种兵") : TEXT("步兵");
		DrawText(FString::Printf(TEXT("%s  %s  HP %d/%d"),
			*Unit->GetFactionId(), Kind, Unit->GetCurrentHp(), Unit->GetMaxHp()),
			FLinearColor(0.80f, 0.78f, 0.72f), X + 10.0f, Y + 30.0f + Index * 24.0f, nullptr, 0.86f);
	}
}

void ACombatHUD::DrawTopBarControls()
{
	const APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr;
	if (!Canvas || !PlayerOwner || !GameMode || GameMode->IsMatchOver())
	{
		return;
	}

	const bool bPaused = PlayerOwner->IsPaused();
	const float SidebarLeft = GetSidebarLeft();
	const float SidebarWidth = GetSidebarWidth();
	const float Gap = 6.0f;
	const float W = (SidebarWidth - 36.0f - Gap * 3.0f) / 4.0f;
	const float H = 30.0f;
	const float Y = Canvas->SizeY - 46.0f;
	PauseButtonPos = FVector2D(SidebarLeft + 18.0f, Y);
	RestartButtonPos = FVector2D(PauseButtonPos.X + W + Gap, Y);
	MenuButtonPos = FVector2D(RestartButtonPos.X + W + Gap, Y);
	const FVector2D SaveButtonPos(MenuButtonPos.X + W + Gap, Y);
	PauseButtonSize = RestartButtonSize = MenuButtonSize = FVector2D(W, H);

	const TCHAR* PauseLabel = bPaused ? TEXT("继续") : TEXT("暂停");
	const FLinearColor ButtonFill(0.91f, 0.64f, 0.24f, 0.14f);
	const FLinearColor ButtonText(0.92f, 0.89f, 0.80f);
	DrawRect(ButtonFill, PauseButtonPos.X, PauseButtonPos.Y, W, H);
	DrawRect(ButtonFill, RestartButtonPos.X, RestartButtonPos.Y, W, H);
	DrawRect(ButtonFill, MenuButtonPos.X, MenuButtonPos.Y, W, H);
	DrawRect(ButtonFill, SaveButtonPos.X, SaveButtonPos.Y, W, H);
	DrawText(PauseLabel, ButtonText, PauseButtonPos.X + W * 0.5f - 12.0f, PauseButtonPos.Y + 7.0f, nullptr, 0.78f);
	DrawText(TEXT("重开"), ButtonText, RestartButtonPos.X + W * 0.5f - 12.0f, RestartButtonPos.Y + 7.0f, nullptr, 0.78f);
	DrawText(TEXT("菜单"), ButtonText, MenuButtonPos.X + W * 0.5f - 12.0f, MenuButtonPos.Y + 7.0f, nullptr, 0.78f);
	DrawText(TEXT("存档"), ButtonText, SaveButtonPos.X + W * 0.5f - 12.0f, SaveButtonPos.Y + 7.0f, nullptr, 0.78f);

	AddHitBox(PauseButtonPos, PauseButtonSize, FName("PauseToggle"), true, 80);
	AddHitBox(RestartButtonPos, RestartButtonSize, FName("RestartMatch"), true, 80);
	AddHitBox(MenuButtonPos, MenuButtonSize, FName("ReturnMenuTop"), true, 80);
	AddHitBox(SaveButtonPos, FVector2D(W, H), FName("SaveMatchSlot1"), true, 80);
}

void ACombatHUD::DrawPauseOverlay()
{
	const APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr;
	if (!Canvas || !PlayerOwner || !GameMode || GameMode->IsMatchOver() || !PlayerOwner->IsPaused())
	{
		return;
	}

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	DrawRect(FLinearColor(0.02f, 0.025f, 0.03f, 0.70f), 0.0f, 0.0f, W, H);
	AddHitBox(FVector2D::ZeroVector, FVector2D(W, H), FName("PauseBlock"), true, 90);
	const float MapWidth = GetSidebarLeft();
	DrawText(TEXT("已暂停"), FLinearColor(0.95f, 0.72f, 0.25f), MapWidth * 0.5f - 45.0f, H * 0.38f, nullptr, 2.4f);
	DrawText(TEXT("空格继续 · Esc 返回菜单"), FLinearColor(0.80f, 0.78f, 0.72f), MapWidth * 0.5f - 105.0f, H * 0.47f, nullptr, 1.0f);
	const FVector2D ResumePos((MapWidth - 180.0f) * 0.5f, H * 0.54f);
	const FVector2D ResumeSize(180.0f, 44.0f);
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.22f), ResumePos.X, ResumePos.Y, ResumeSize.X, ResumeSize.Y);
	DrawText(TEXT("继续游戏"), FLinearColor(0.96f, 0.94f, 0.89f), ResumePos.X + 54.0f, ResumePos.Y + 13.0f, nullptr, 1.1f);
	AddHitBox(ResumePos, ResumeSize, FName("ResumeMatch"), true, 100);
}

void ACombatHUD::DrawResourceNodes()
{
	UWorld* World = GetWorld();
	if (!World || !PlayerOwner)
	{
		return;
	}

	for (TActorIterator<AResourceNode> It(World); It; ++It)
	{
		const AResourceNode* Node = *It;
		if (!IsValid(Node))
		{
			continue;
		}

		FVector2D ScreenPos;
		if (!PlayerOwner->ProjectWorldLocationToScreen(
			Node->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f), ScreenPos, true))
		{
			continue;
		}

		const FString Label = Node->IsDepleted()
			? FString::Printf(TEXT("%s · 已采空"), *Node->GetDisplayName())
			: FString::Printf(TEXT("%s · %d/%d"),
				*Node->GetDisplayName(), Node->GetRemainingAmount(), Node->GetMaxAmount());

		DrawText(Label, Node->GetTypeColor(), ScreenPos.X - 55.0f, ScreenPos.Y, nullptr, 1.0f);
	}
}

void ACombatHUD::DrawMatchResult()
{
	const APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr;
	if (!GameMode || !GameMode->IsMatchOver() || !Canvas)
	{
		return;
	}

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float MapWidth = GetSidebarLeft();
	DrawRect(FLinearColor(0.02f, 0.025f, 0.03f, 0.78f), 0.0f, 0.0f, MapWidth, H);

	const FString Title = GameMode->DidPlayerWin() ? TEXT("胜利") : TEXT("失败");
	const FString Sub = TEXT("按 Esc 返回主菜单");

	DrawText(Title, GameMode->DidPlayerWin()
		? FLinearColor(0.95f, 0.72f, 0.25f)
		: FLinearColor(0.88f, 0.28f, 0.24f),
		MapWidth * 0.5f - 90.0f, H * 0.42f, nullptr, 3.0f);

	DrawText(Sub, FLinearColor(0.86f, 0.84f, 0.79f),
		MapWidth * 0.5f - 130.0f, H * 0.52f, nullptr, 1.25f);

	RestartButtonSize = FVector2D(190.0f, 52.0f);
	RestartButtonPos = FVector2D(MapWidth * 0.5f - RestartButtonSize.X - 10.0f, H * 0.60f);
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.18f),
		RestartButtonPos.X, RestartButtonPos.Y, RestartButtonSize.X, RestartButtonSize.Y);
	DrawText(TEXT("再开一局"), FLinearColor(0.96f, 0.94f, 0.89f),
		RestartButtonPos.X + 58.0f, RestartButtonPos.Y + 15.0f, nullptr, 1.25f);

	ReturnButtonSize = FVector2D(190.0f, 52.0f);
	ReturnButtonPos = FVector2D(MapWidth * 0.5f + 10.0f, H * 0.60f);
	DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.18f),
		ReturnButtonPos.X, ReturnButtonPos.Y, ReturnButtonSize.X, ReturnButtonSize.Y);
	DrawText(TEXT("返回主菜单"), FLinearColor(0.96f, 0.94f, 0.89f),
		ReturnButtonPos.X + 48.0f, ReturnButtonPos.Y + 15.0f, nullptr, 1.25f);

	AddHitBox(RestartButtonPos, RestartButtonSize, FName("RestartMatch"), true, 100);
	AddHitBox(ReturnButtonPos, ReturnButtonSize, FName("ReturnToMenu"), true, 100);
}

void ACombatHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);

	if (!PlayerOwner)
	{
		return;
	}

	APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr;

	if (BoxName == FName("ReturnToMenu") || BoxName == FName("ReturnMenuTop"))
	{
		PlayerOwner->SetPause(false);
		UGameplayStatics::OpenLevel(PlayerOwner, FName(TEXT("/Game/Maps/LVL_MainMenu")));
		return;
	}

	if (BoxName == FName("RestartMatch") && GameMode)
	{
		PlayerOwner->SetPause(false);
		UGameplayStatics::OpenLevel(PlayerOwner, FName(TEXT("/Game/Maps/LVL_CombatPrototype")), true, GameMode->GetMatchOptions());
		return;
	}

	if (BoxName == FName("PauseToggle"))
	{
		PlayerOwner->SetPause(!PlayerOwner->IsPaused());
		return;
	}

	if (BoxName == FName("ResumeMatch"))
	{
		PlayerOwner->SetPause(false);
		return;
	}

	if (!GameMode)
	{
		return;
	}

	if (BoxName == FName("BuildPageUnits"))
	{
		BuildPage = 0;
		return;
	}
	if (BoxName == FName("BuildPageBuildings"))
	{
		BuildPage = 1;
		return;
	}
	if (BoxName == FName("BuildScrollUp"))
	{
		int32& Offset = BuildPage == 0 ? UnitScrollOffset : BuildingScrollOffset;
		Offset = FMath::Max(0, Offset - 4);
		return;
	}
	if (BoxName == FName("BuildScrollDown"))
	{
		int32& Offset = BuildPage == 0 ? UnitScrollOffset : BuildingScrollOffset;
		Offset += 4;
		return;
	}
	if (BoxName == FName("SaveMatchSlot1"))
	{
		GameMode->SaveMatchToSlot(0, TEXT("战场快照"), TEXT("中国"));
		return;
	}

	const FString Name = BoxName.ToString();
	if (Name.StartsWith(TEXT("Unit")))
	{
		GameMode->TryBuildPlayerAsset(Name.RightChop(4));
	}
	else if (Name.StartsWith(TEXT("Build")))
	{
		GameMode->TryBuildPlayerAsset(Name.RightChop(5));
	}
}