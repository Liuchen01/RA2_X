#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * 底部居中提示条：带金色描边和淡入淡出。
 * 对应 ui/main-menu.html 里的 .toast。
 */
class SMenuToast : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuToast) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 弹出提示，重复调用会重置计时 */
	void Show(const FString& InMessage);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	FString Message;
	mutable float Elapsed = 0.0f;
	mutable bool bActive = false;

	/** 显示总时长：0.25s 淡入 + 1.6s 停留 + 0.25s 淡出 */
	static constexpr float FadeIn = 0.25f;
	static constexpr float Hold = 1.60f;
	static constexpr float FadeOut = 0.25f;
};
