#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AMainMenuPlayerController;
class SMenuToast;

/**
 * 主菜单界面。
 * 纯 Slate 实现：不依赖 UMG 资产，构建即用，改文案只改这个文件。
 * 视觉按 ui/main-menu.html 逐层还原（背景 / 顶栏 / 标题 / 菜单 / 底栏 / 提示条）。
 */
class SMainMenuWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMainMenuWidget)
		: _Toast()
	{
	}
		SLATE_ARGUMENT(TWeakObjectPtr<AMainMenuPlayerController>, OwnerController)

		/** 控制器持有的提示条实例；为空时自建一个，保证单独使用也不崩 */
		SLATE_ARGUMENT(TSharedPtr<SMenuToast>, Toast)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 主菜单本身要可聚焦：SetWidgetToFocus 传进来才不会被引擎报 "Non-Focusable widget" */
	virtual bool SupportsKeyboardFocus() const override { return true; }

	/** 把键盘焦点放到第一项，方向键才可用 */
	void FocusFirstItem();

	/** 底部弹出提示条 */
	void ShowToast(const FString& Message);

private:
	/** 造一行菜单项 */
	TSharedRef<SWidget> BuildMenuItem(int32 Index, const FText& Label, const FText& SubLabel);

	/** 点击回调 */
	void HandleMenuClicked(int32 Index);

	TWeakObjectPtr<AMainMenuPlayerController> OwnerController;

	/** 菜单按钮，用于设置初始焦点 */
	TArray<TSharedPtr<SButton>> MenuButtons;

	/** 底部提示条，与二级页面共用同一个实例 */
	TSharedPtr<SMenuToast> Toast;
};
