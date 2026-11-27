#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * 主菜单背景层，完全程序化绘制，不依赖任何贴图。
 *
 * 层叠顺序与 ui/main-menu.html 的 .bg 一致：
 *   底色渐变 → 暖色光晕 → 战术网格 → 径向暗角 → 雷达同心圆 → 雷达扫描 → 余烬粒子 → 扫描线
 */
class SBattleBackground : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBattleBackground) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	struct FEmber
	{
		FVector2f Pos = FVector2f::ZeroVector;
		float Radius = 1.0f;
		float VelocityY = 0.0f;
		float VelocityX = 0.0f;
		float Life = 0.0f;
		float MaxLife = 500.0f;
		float Hue = 34.0f;
	};

	void SeedEmbers(const FVector2f& Size);
	void RespawnEmber(FEmber& Ember, const FVector2f& Size, bool bSpreadVertically) const;

	void PaintBaseGradients(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FVector2f& Size) const;
	void PaintGrid(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FVector2f& Size) const;
	void PaintVignette(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FVector2f& Size) const;
	void PaintRadar(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FVector2f& Size) const;
	void PaintEmbers(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FVector2f& Size) const;
	void PaintScanlines(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FVector2f& Size) const;

	mutable TArray<FEmber> Embers;
	mutable FVector2f LastSize = FVector2f::ZeroVector;
	mutable float Elapsed = 0.0f;
};
