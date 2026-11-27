#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MenuData.h"
#include "MenuPage.h"
#include "MainMenuPlayerController.generated.h"

class SMainMenuWidget;
class SMenuToast;

/**
 * 主菜单玩家控制器。
 *
 * 只用一个控制器承载全部菜单页：内部维护「当前页面 + 返回栈」，
 * 切页时销毁旧控件、创建新控件，所有页面共用同一层 SBattleBackground。
 */
UCLASS()
class AMainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMainMenuPlayerController();

	/**
	 * 切换到指定页面。
	 * Page 与当前页面相同时不产生新历史，避免栈里堆重复项。
	 */
	void NavigateTo(EMenuPage Page);

	/** 回上一级；栈空时留在主菜单 */
	void NavigateBack();

	/** 当前页面 */
	EMenuPage GetCurrentPage() const { return CurrentPage; }

	/** 进入战役关卡（沿用默认配置） */
	void StartCampaign();

	/** 按自定义战役配置进入关卡，配置通过 URL 选项传给关卡 */
	void StartCampaignWithConfig();

	/** 尚未实现的功能，先给个屏幕提示 */
	void ShowPlaceholder(const FString& FeatureName);

	/** 在任意页面弹底部提示条 */
	void ShowToast(const FString& Message);

	/** 退出游戏 */
	void QuitToDesktop();

	/** 自定义战役配置，配置页直接改这里，开始战役时读取 */
	FMenuCampaignConfig& GetCampaignConfig() { return CampaignConfig; }
	const FMenuCampaignConfig& GetCampaignConfig() const { return CampaignConfig; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** 进入菜单（内部走 NavigateTo(Main)） */
	void ShowMenu();

	/** 从视口移除当前页面控件 */
	void HideMenu();

	/** 真正创建并挂载页面控件 */
	void MountPage(EMenuPage Page);

	/** 页面控件 */
	TSharedPtr<SWidget> PageWidget;

	/** 全程复用的提示条，跟着页面一起重挂，保证切页后仍能弹提示 */
	TSharedPtr<SMenuToast> Toast;

	/** 当前页面与返回栈 */
	EMenuPage CurrentPage = EMenuPage::Main;
	TArray<EMenuPage> PageHistory;

	/** 自定义战役配置 */
	FMenuCampaignConfig CampaignConfig;

	/** 启动时是否需要自动截图（-menushot 开发开关） */
	bool bScreenshotPending = false;
	EMenuPage ScreenshotPage = EMenuPage::Main;
};
