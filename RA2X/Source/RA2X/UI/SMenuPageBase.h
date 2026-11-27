#pragma once

#include "CoreMinimal.h"
#include "MenuData.h"
#include "SMenuWidgets.h"
#include "Widgets/SCompoundWidget.h"

class AMainMenuPlayerController;
class SMenuToast;

/**
 * 二级页面的公共外壳。
 *
 * 所有子页面（战役配置 / 资产一览 / 存档 / 设置）都从它派生，共用：
 *   · 同一层 SBattleBackground 做底
 *   · 左上返回按钮 + 页面标题
 *   · 底部键位提示条
 *   · Esc 返回、焦点管理
 *
 * 子类只需实现 BuildBody()（中间内容）、可选的 BuildBottomBar()（主操作按钮）
 * 与 GetHints()（键位提示）。
 */
class SMenuPageBase : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuPageBase)
		: _TitleZh()
		, _TitleEn()
	{
	}
		SLATE_ARGUMENT(TWeakObjectPtr<AMainMenuPlayerController>, OwnerController)
		SLATE_ARGUMENT(FString, TitleZh)
		SLATE_ARGUMENT(FString, TitleEn)
		SLATE_ARGUMENT(TSharedPtr<SMenuToast>, Toast)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 挂载完成后由控制器调用，把键盘焦点放到第一个可操作控件 */
	void FocusInitial();

	/** 底部弹提示 */
	void ShowToast(const FString& Message);

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	/** 中间内容区 */
	virtual TSharedRef<SWidget> BuildBody() = 0;

	/** 中间内容与提示条之间的主操作区，默认没有 */
	virtual TSharedRef<SWidget> BuildBottomBar();

	/** 底部键位提示 */
	virtual TArray<FKeyHint> GetHints() const;

	/** 提示条右端的状态文案。用 TAttribute 是因为槽位占用数等统计会随操作变化 */
	virtual TAttribute<FText> GetStatusAttribute() const;

	/** 一次性取状态文案（子类内部使用） */
	virtual FString GetStatusText() const;

	/** 回到上一级 */
	void NavigateBack();

	AMainMenuPlayerController* GetOwner() const { return OwnerController.Get(); }

	/** 记录一个可聚焦控件，FocusInitial() 用第一个 */
	void TrackFocusable(const TSharedPtr<SWidget>& Widget);

	TWeakObjectPtr<AMainMenuPlayerController> OwnerController;

	/** 按顺序记录的可聚焦控件，决定初始焦点 */
	TArray<TSharedPtr<SWidget>> Focusables;

private:
	TSharedPtr<SMenuToast> Toast;
	FString TitleZh;
	FString TitleEn;
};
