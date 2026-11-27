#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"

/**
 * 一行菜单项：左侧箭头 + 中文标题 + 右侧英文副标题。
 * 悬停/键盘聚焦时浮现金色底纹与左侧竖条，效果与 ui/main-menu.html 的 .item 一致。
 */
class SMenuItem : public SButton
{
public:
	SLATE_BEGIN_ARGS(SMenuItem)
		: _Label()
		, _SubLabel()
	{
	}
		/** 中文标题 */
		SLATE_ARGUMENT(FText, Label)

		/** 英文副标题 */
		SLATE_ARGUMENT(FText, SubLabel)

		/** 点击回调 */
		SLATE_EVENT(FOnClicked, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	/** 鼠标移入菜单行时给一声极轻的反馈音 */
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

	/** 悬停或持有键盘焦点时点亮 */
	bool IsHighlighted() const;

	FText Label;
	FText SubLabel;

	/** 按钮外观全透明，底纹由 OnPaint 自己画 */
	FButtonStyle TransparentStyle;
};
