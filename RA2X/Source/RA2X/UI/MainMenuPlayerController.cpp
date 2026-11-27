#include "MainMenuPlayerController.h"

#include "MainMenuWidget.h"
#include "MenuAudio.h"
#include "MenuStore.h"
#include "SCampaignSetupPage.h"
#include "SCodexPage.h"
#include "SOptionsPage.h"
#include "SSavesPage.h"
#include "SMenuToast.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "UnrealClient.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AMainMenuPlayerController::AMainMenuPlayerController()
{
	bShowMouseCursor = true;
}

void AMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 启动时把上次保存的设置对齐一次。故意不碰分辨率：
	// 一进菜单就改窗口尺寸会让玩家觉得游戏「自己动了」，分辨率留到玩家点应用时再生效。
	if (IsLocalPlayerController())
	{
		MenuAudio::Initialize(this);
		MenuStore::ApplySettings(MenuStore::LoadSettings(), false);
	}

	// -menushot[=page] 开发开关：等页面画完自动截图再退出，方便无人值守验收
	const TCHAR* CommandLine = FCommandLine::Get();

	if (FParse::Param(CommandLine, TEXT("menushot")))
	{
		bScreenshotPending = true;
	}

	// -menushot=codex 这种形式 FParse::Param 不认（等号后还有内容），单独解析一次
	FString ShotValue;
	if (FParse::Value(CommandLine, TEXT("menushot="), ShotValue) && !ShotValue.IsEmpty())
	{
		bScreenshotPending = true;
		ScreenshotPage = MenuPageUtil::FromCommandLineValue(ShotValue);
	}

	if (IsLocalPlayerController())
	{
		ShowMenu();

		// 从命令行进来的目标页面要等菜单挂载完再切，否则 CurrentPage 会被 ShowMenu 重置
		if (bScreenshotPending && ScreenshotPage != EMenuPage::Main)
		{
			NavigateTo(ScreenshotPage);
		}

		// -autostartcampaign：无人值守验证「菜单 → 战斗」纵向切片
		if (FParse::Param(CommandLine, TEXT("autostartcampaign")))
		{
			FTimerHandle StartTimer;
			GetWorldTimerManager().SetTimer(StartTimer,
				FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					StartCampaignWithConfig();
				}), 0.5f, false);
		}
	}

	if (bScreenshotPending)
	{
		FTimerHandle ShotTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			FScreenshotRequest::RequestScreenshot(TEXT("MenuShot.png"), true, false);

			FTimerHandle QuitTimer;
			GetWorldTimerManager().SetTimer(QuitTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				QuitToDesktop();
			}), 2.0f, false);
		}), 4.0f, false);
	}
}

void AMainMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideMenu();

	Super::EndPlay(EndPlayReason);
}

void AMainMenuPlayerController::ShowMenu()
{
	if (PageWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	// 提示条只建一次，之后每个页面共用同一个实例，切页时从旧页面摘下来再挂到新页面
	Toast = SNew(SMenuToast);

	CurrentPage = EMenuPage::Main;
	PageHistory.Reset();

	MountPage(EMenuPage::Main);

	bShowMouseCursor = true;

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(PageWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void AMainMenuPlayerController::HideMenu()
{
	if (PageWidget.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(PageWidget.ToSharedRef());
		}

		PageWidget.Reset();
	}

	Toast.Reset();
}

void AMainMenuPlayerController::MountPage(EMenuPage Page)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}

	// 先把旧页面从视口摘掉：Slate 的控件树里同时存在两个整屏页面会互相抢焦点
	if (PageWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(PageWidget.ToSharedRef());
		PageWidget.Reset();
	}

	TSharedPtr<SWidget> NewWidget;

	switch (Page)
	{
	case EMenuPage::Campaign:
		NewWidget = SNew(SCampaignSetupPage)
			.OwnerController(this)
			.Toast(Toast);
		break;

	case EMenuPage::Codex:
		NewWidget = SNew(SCodexPage)
			.OwnerController(this)
			.Toast(Toast);
		break;

	case EMenuPage::Saves:
		NewWidget = SNew(SSavesPage)
			.OwnerController(this)
			.Toast(Toast);
		break;

	case EMenuPage::Options:
		NewWidget = SNew(SOptionsPage)
			.OwnerController(this)
			.Toast(Toast);
		break;

	case EMenuPage::Main:
	default:
		NewWidget = SNew(SMainMenuWidget)
			.OwnerController(this)
			.Toast(Toast);
		break;
	}

	if (!NewWidget.IsValid())
	{
		return;
	}

	PageWidget = NewWidget;
	CurrentPage = Page;

	GEngine->GameViewport->AddViewportWidgetContent(PageWidget.ToSharedRef(), 10);

	// 重新设置输入模式与焦点，否则切页后方向键会落到已经被销毁的旧控件上
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(PageWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	// 主菜单有自己的首焦点逻辑，二级页面统一走 FocusInitial
	if (Page == EMenuPage::Main)
	{
		if (TSharedPtr<SMainMenuWidget> MainMenu = StaticCastSharedPtr<SMainMenuWidget>(PageWidget))
		{
			MainMenu->FocusFirstItem();
		}
	}
	else if (TSharedPtr<SMenuPageBase> BasePage = StaticCastSharedPtr<SMenuPageBase>(PageWidget))
	{
		BasePage->FocusInitial();
	}
}

void AMainMenuPlayerController::NavigateTo(EMenuPage Page)
{
	if (Page == CurrentPage)
	{
		// 同页跳转不压栈，避免 Esc 要按好几次才回到主菜单
		return;
	}

	PageHistory.Push(CurrentPage);
	MountPage(Page);
}

void AMainMenuPlayerController::NavigateBack()
{
	if (PageHistory.Num() == 0)
	{
		// 已经在主菜单：无动作
		return;
	}

	const EMenuPage Previous = PageHistory.Pop();
	MountPage(Previous);
}

void AMainMenuPlayerController::StartCampaign()
{
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/LVL_CombatPrototype")), true, TEXT("?game=PrototypeCombat"));
}

void AMainMenuPlayerController::StartCampaignWithConfig()
{
	// 配置通过 URL 选项带过去，关卡侧用 UGameplayStatics::ParseOption 读取即可，
	// 这样菜单不需要依赖关卡模块的类
	FString EnemyFaction = CampaignConfig.EnemyFaction;

	if (EnemyFaction == TEXT("RANDOM") || !MenuData::IsRealFaction(EnemyFaction))
	{
		// 「随机」在开局这一刻定死，保证局内 AI 阵营是确定的
		const TArray<FFactionInfo>& Factions = MenuData::GetFactions();

		TArray<FString> Candidates;
		for (const FFactionInfo& Faction : Factions)
		{
			if (Faction.Id != CampaignConfig.PlayerFaction)
			{
				Candidates.Add(Faction.Id);
			}
		}

		if (Candidates.Num() > 0)
		{
			const int64 Ticks = FDateTime::Now().GetTicks();
			EnemyFaction = Candidates[static_cast<int32>(Ticks % static_cast<int64>(Candidates.Num()))];
		}
		else
		{
			EnemyFaction = TEXT("RU");
		}
	}

	const FString Options = FString::Printf(TEXT("?game=PrototypeCombat?PlayerFaction=%s?EnemyFaction=%s?StartMoney=%d?MapId=%s"),
		*CampaignConfig.PlayerFaction, *EnemyFaction, CampaignConfig.StartMoney, *CampaignConfig.MapId);

	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/LVL_CombatPrototype")), true, Options);
}

void AMainMenuPlayerController::ShowToast(const FString& Message)
{
	if (Toast.IsValid())
	{
		Toast->Show(Message);
		return;
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Silver, Message);
	}
}

void AMainMenuPlayerController::ShowPlaceholder(const FString& FeatureName)
{
	ShowToast(FString::Printf(TEXT("%s · 功能尚未实现"), *FeatureName));
}

void AMainMenuPlayerController::QuitToDesktop()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
