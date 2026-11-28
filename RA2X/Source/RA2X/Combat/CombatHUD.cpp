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

void ACombatHUD::DrawEconomyPanel(const APrototypeGameMode* GameMode)
{
	if (!Canvas || !GameMode)
	{
		return;
	}

	const float SidebarLeft = GetSidebarLeft();
	const float SidebarWidth = GetSidebarWidth();
	const float Pad = 18.0f;
	const float ContentX = SidebarLeft + Pad;
	const float ContentW = SidebarWidth - Pad * 2.0f;

	const int32 Gold = GameMode->GetFactionGold(GameMode->GetPlayerFaction());
	const int32 Income = GameMode->GetFactionIncome(GameMode->GetPlayerFaction());
	const int32 NodesLeft = GameMode->GetRemainingResourceNodeCount();
	const int32 Miners = GameMode->GetMiningVehicleCount(GameMode->GetPlayerFaction());

	// ---- 经济头 ----
	DrawText(TEXT("经济 / ECONOMY"), FLinearColor(0.91f, 0.64f, 0.24f),
		ContentX, 18.0f, nullptr, 1.15f);
	DrawText(FString::Printf(TEXT("资金  %d"), Gold),
		FLinearColor(0.98f, 0.91f, 0.70f), ContentX, 48.0f, nullptr, 1.8f);
	DrawText(FString::Printf(TEXT("采矿 %d/秒   矿车 %d   矿脉 %d"), Income, Miners, NodesLeft),
		FLinearColor(0.72f, 0.70f, 0.64f), ContentX, 82.0f, nullptr, 0.95f);

	// ---- 建造栏 ----
	DrawText(TEXT("建造 / BUILD"), FLinearColor(0.91f, 0.64f, 0.24f),
		ContentX, 126.0f, nullptr, 1.1f);

	const float ButtonX = ContentX;
	const float ButtonW = ContentW;
	const float ButtonH = 56.0f;
	const float ButtonGap = 8.0f;
	const float ButtonTop = 154.0f;
	const int32 Costs[] = {
		GameMode->GetInfantryCost(GameMode->GetPlayerFaction(), 0),
		GameMode->GetInfantryCost(GameMode->GetPlayerFaction(), 1),
		GameMode->GetInfantryCost(GameMode->GetPlayerFaction(), 2)
	};
	const TCHAR* Labels[] = { TEXT("基础步兵"), TEXT("工程师"), TEXT("特种兵") };
	const TCHAR* Hotkeys[] = { TEXT("1"), TEXT("2"), TEXT("3") };
	const float Durations[] = { 1.0f, 2.0f, 5.0f };

	for (int32 Tier = 0; Tier < 3; ++Tier)
	{
		const float ButtonY = ButtonTop + Tier * (ButtonH + ButtonGap);
		const bool bAffordable = Gold >= Costs[Tier];
		DrawRect(bAffordable ? FLinearColor(0.91f, 0.64f, 0.24f, 0.16f)
			: FLinearColor(0.18f, 0.18f, 0.17f, 0.42f),
			ButtonX, ButtonY, ButtonW, ButtonH);
		DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, bAffordable ? 0.65f : 0.16f),
			ButtonX, ButtonY + ButtonH - 2.0f, ButtonW, 2.0f);
		DrawRect(FLinearColor(0.91f, 0.64f, 0.24f, 0.20f), ButtonX, ButtonY, 30.0f, ButtonH);
		DrawText(Hotkeys[Tier], FLinearColor(0.96f, 0.92f, 0.78f),
			ButtonX + 10.0f, ButtonY + 18.0f, nullptr, 1.1f);
		DrawText(Labels[Tier], FLinearColor(0.96f, 0.93f, 0.84f),
			ButtonX + 42.0f, ButtonY + 10.0f, nullptr, 1.0f);
		DrawText(FString::Printf(TEXT("%d 金   %.0f 秒"), Costs[Tier], Durations[Tier]),
			bAffordable ? FLinearColor(0.70f, 0.67f, 0.58f) : FLinearColor(0.45f, 0.43f, 0.39f),
			ButtonX + 42.0f, ButtonY + 32.0f, nullptr, 0.82f);
		AddHitBox(FVector2D(ButtonX, ButtonY), FVector2D(ButtonW, ButtonH),
			FName(*FString::Printf(TEXT("Train%d"), Tier)), true, 70);
	}

	float StatusY = ButtonTop + 3.0f * (ButtonH + ButtonGap) + 4.0f;
	const int32 QueueCount = GameMode->GetFactionQueueCount(GameMode->GetPlayerFaction());
	if (QueueCount > 0)
	{
		const int32 QueueTier = GameMode->GetFactionQueueTier(GameMode->GetPlayerFaction());
		const float Remaining = GameMode->GetFactionQueueRemaining(GameMode->GetPlayerFaction());
		DrawText(FString::Printf(TEXT("生产中：%s  %.1fs  队列 %d"),
			Labels[FMath::Clamp(QueueTier, 0, 2)], Remaining, QueueCount),
			FLinearColor(0.91f, 0.64f, 0.24f), ContentX, StatusY, nullptr, 0.9f);
		StatusY += 24.0f;
	}

	if (!GameMode->GetLastPlayerTrainMessage().IsEmpty())
	{
		DrawText(GameMode->GetLastPlayerTrainMessage(),
			GameMode->DidLastPlayerTrainSucceed()
				? FLinearColor(0.35f, 0.88f, 0.42f)
				: FLinearColor(0.90f, 0.32f, 0.26f),
			ContentX, StatusY, nullptr, 0.88f);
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
		const TCHAR* Kind = Code == TEXT("GEN_VEH_001") ? TEXT("采矿车")
			: Code.EndsWith(TEXT("_INF_001")) ? TEXT("基础步兵")
			: Code.EndsWith(TEXT("_INF_002")) ? TEXT("工程师") : TEXT("特种兵");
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
	const float Gap = 8.0f;
	const float W = (SidebarWidth - 36.0f - Gap * 2.0f) / 3.0f;
	const float H = 34.0f;
	const float Y = Canvas->SizeY - 52.0f;
	PauseButtonPos = FVector2D(SidebarLeft + 18.0f, Y);
	RestartButtonPos = FVector2D(PauseButtonPos.X + W + Gap, Y);
	MenuButtonPos = FVector2D(RestartButtonPos.X + W + Gap, Y);
	PauseButtonSize = RestartButtonSize = MenuButtonSize = FVector2D(W, H);

	const TCHAR* PauseLabel = bPaused ? TEXT("继续") : TEXT("暂停");
	const FLinearColor ButtonFill(0.91f, 0.64f, 0.24f, 0.14f);
	const FLinearColor ButtonText(0.92f, 0.89f, 0.80f);
	DrawRect(ButtonFill, PauseButtonPos.X, PauseButtonPos.Y, W, H);
	DrawRect(ButtonFill, RestartButtonPos.X, RestartButtonPos.Y, W, H);
	DrawRect(ButtonFill, MenuButtonPos.X, MenuButtonPos.Y, W, H);
	DrawText(PauseLabel, ButtonText, PauseButtonPos.X + W * 0.5f - 16.0f, PauseButtonPos.Y + 9.0f, nullptr, 0.9f);
	DrawText(TEXT("重开"), ButtonText, RestartButtonPos.X + W * 0.5f - 16.0f, RestartButtonPos.Y + 9.0f, nullptr, 0.9f);
	DrawText(TEXT("菜单"), ButtonText, MenuButtonPos.X + W * 0.5f - 16.0f, MenuButtonPos.Y + 9.0f, nullptr, 0.9f);

	AddHitBox(PauseButtonPos, PauseButtonSize, FName("PauseToggle"), true, 80);
	AddHitBox(RestartButtonPos, RestartButtonSize, FName("RestartMatch"), true, 80);
	AddHitBox(MenuButtonPos, MenuButtonSize, FName("ReturnMenuTop"), true, 80);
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

	if (GameMode && BoxName.ToString().StartsWith(TEXT("Train")))
	{
		const FString TierText = BoxName.ToString().RightChop(5);
		GameMode->TryTrainPlayerInfantry(FCString::Atoi(*TierText));
	}
}