#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Types/SlateVector2.h"

/**
 * 主菜单视觉规范。
 * 与设计稿 ui/main-menu.html 一一对应：色值、字号、字距、层叠顺序都从这里取，
 * 改视觉只改这一个文件。
 */
namespace MenuStyle
{
	// ---- 色板（取自 HTML :root） ----
	inline const FLinearColor Bg(0.0275f, 0.0314f, 0.0392f, 1.0f);			// #07080A
	inline const FLinearColor BgCenter(0.0706f, 0.0784f, 0.1020f, 1.0f);	// #12141A
	inline const FLinearColor Accent(0.9098f, 0.6392f, 0.2392f, 1.0f);		// #E8A33D
	inline const FLinearColor Text(0.8471f, 0.8275f, 0.7843f, 1.0f);		// #D8D3C8
	inline const FLinearColor TextDim(0.4902f, 0.4667f, 0.4078f, 1.0f);		// #7D7768
	inline const FLinearColor TextBright(0.9569f, 0.9373f, 0.8902f, 1.0f);	// #F4EFE3

	/** 标题渐变的两端：#FFFAF0 → #8A5F24，Slate 不支持文字渐变，用上下两行分色模拟 */
	inline const FLinearColor TitleTop(0.9843f, 0.9804f, 0.9412f, 1.0f);	// #FBFAF0
	inline const FLinearColor TitleBottom(0.7882f, 0.5608f, 0.2431f, 1.0f);	// #C98F3E

	/** 二级页面补充色：危险操作（删除/覆盖）与分隔线 */
	inline const FLinearColor Danger(0.8627f, 0.2745f, 0.2588f, 1.0f);		// #DC4642
	inline const FLinearColor Line(1.0f, 1.0f, 1.0f, 0.07f);					// 1px 分隔线

	inline FLinearColor Alpha(const FLinearColor& Color, float A)
	{
		FLinearColor Out = Color;
		Out.A = A;
		return Out;
	}

	/** Slate 的 LetterSpacing 单位是 1/1000 em */
	inline FSlateFontInfo Font(int32 Size, int32 Tracking = 0)
	{
		FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle("Regular", Size);
		Info.LetterSpacing = Tracking;
		return Info;
	}

	/** 1x1 纯白画刷，所有实心色块都靠 tint 上色 */
	inline const FSlateBrush* WhiteBrush()
	{
		static const FSlateBrush Brush = FSlateColorBrush(FLinearColor::White);
		return &Brush;
	}

	// ---------------------------------------------------------------- 绘制工具

	inline void FillRect(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const FVector2f& Pos, const FVector2f& Size, const FLinearColor& Color)
	{
		if (Size.X <= 0.0f || Size.Y <= 0.0f || Color.A <= 0.0f)
		{
			return;
		}

		FSlateDrawElement::MakeBox(
			Out, Layer,
			G.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)),
			WhiteBrush(),
			ESlateDrawEffect::None,
			Color);
	}

	/**
	 * 线性渐变矩形。
	 * InGradientType 按直觉命名：Orient_Vertical = 自上而下，Orient_Horizontal = 自左而右。
	 *
	 * 两个坑都必须在这里统一处理，调用方不要绕过：
	 *  1. FSlateGradientStop::Position 是绘制几何的局部坐标（0..Size），不是控件绝对坐标。
	 *  2. UE 的 EOrientation 语义与名字相反：Orient_Vertical 的渐变实际沿 X 轴展开，
	 *     Orient_Horizontal 实际沿 Y 轴展开（见 ElementBatcher.cpp 的渐变顶点生成）。
	 */
	inline void GradientRect(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const FVector2f& Pos, const FVector2f& Size,
		const FLinearColor& From, const FLinearColor& To, EOrientation InGradientType)
	{
		if (Size.X <= 0.0f || Size.Y <= 0.0f)
		{
			return;
		}

		const EOrientation EngineType = (InGradientType == EOrientation::Orient_Vertical)
			? EOrientation::Orient_Horizontal	// 引擎里 Horizontal 才是自上而下
			: EOrientation::Orient_Vertical;	// 引擎里 Vertical 才是自左而右

		TArray<FSlateGradientStop> Stops;
		Stops.Emplace(FVector2f(0.0f, 0.0f), From);
		Stops.Emplace(Size, To);

		FSlateDrawElement::MakeGradient(
			Out, Layer,
			G.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)),
			Stops, EngineType, ESlateDrawEffect::None);
	}

	inline void Stroke(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const TArray<FVector2f>& Points, const FLinearColor& Color, float Thickness)
	{
		if (Points.Num() < 2 || Color.A <= 0.0f)
		{
			return;
		}

		FSlateDrawElement::MakeLines(
			Out, Layer, G.ToPaintGeometry(), Points,
			ESlateDrawEffect::None, Color, true, Thickness);
	}

	/** 沿路径逐个顶点给色，用来做“从中心向外淡出”的径向遮罩 */
	inline void StrokeFade(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const TArray<FVector2f>& Points, const TArray<FLinearColor>& Colors, float Thickness)
	{
		if (Points.Num() < 2 || Points.Num() != Colors.Num())
		{
			return;
		}

		FSlateDrawElement::MakeLines(
			Out, Layer, G.ToPaintGeometry(), Points, Colors,
			ESlateDrawEffect::None, FLinearColor::White, true, Thickness);
	}

	inline TArray<FVector2f> CirclePoints(const FVector2f& Center, float Radius, int32 Segments)
	{
		TArray<FVector2f> Points;
		Points.Reserve(Segments + 1);

		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float Angle = 2.0f * PI * static_cast<float>(Index) / static_cast<float>(Segments);
			Points.Emplace(Center.X + FMath::Cos(Angle) * Radius, Center.Y + FMath::Sin(Angle) * Radius);
		}

		return Points;
	}

	/**
	 * 椭圆径向光晕：用一圈圈同心描边叠出柔和衰减（Slate 没有径向渐变）。
	 * 环与环之间只贴边不重叠，所以第 i 环的 alpha 就是该半径处的实际亮度。
	 */
	inline void RadialGlow(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const FVector2f& Center, const FVector2f& Radii,
		const FLinearColor& Color, float MaxAlpha, int32 Rings = 36)
	{
		if (Radii.X <= 1.0f || Radii.Y <= 1.0f || MaxAlpha <= 0.0f)
		{
			return;
		}

		const float Step = Radii.X / static_cast<float>(Rings);
		// 厚度必须贴着步长，环与环之间不能重叠：重叠处 alpha 会二次叠加，
		// 在深色底上会显出一圈圈同心亮弧（1.02 只为盖住抗锯齿留下的 1px 缝）
		const float Thickness = FMath::Max(1.2f, Step * 1.02f);

		for (int32 Index = Rings; Index >= 1; --Index)
		{
			const float T = static_cast<float>(Index) / static_cast<float>(Rings);
			const float Falloff = FMath::Pow(1.0f - T, 2.0f);
			const float A = MaxAlpha * Falloff;

			if (A < 0.002f)
			{
				continue;
			}

			const float RadiusX = Radii.X * T;
			const float RadiusY = Radii.Y * T;
			const int32 Segments = FMath::Clamp(FMath::RoundToInt(RadiusX / 3.0f), 16, 96);

			TArray<FVector2f> Points;
			Points.Reserve(Segments + 1);

			for (int32 Seg = 0; Seg <= Segments; ++Seg)
			{
				const float Angle = 2.0f * PI * static_cast<float>(Seg) / static_cast<float>(Segments);
				Points.Emplace(Center.X + FMath::Cos(Angle) * RadiusX,
					Center.Y + FMath::Sin(Angle) * RadiusY);
			}

			FSlateDrawElement::MakeLines(
				Out, Layer, G.ToPaintGeometry(), Points,
				ESlateDrawEffect::None, Alpha(Color, A), true, Thickness);
		}
	}

	/**
	 * 径向暗角：用一圈圈同心椭圆描边叠出「中心透明、边缘压暗」的效果。
	 * CSS 原式 radial-gradient(ellipse 118% 100% at 50% 50%, transparent 38%, rgba(0,0,0,.74) 100%)。
	 * T 是相对椭圆半径的倍率：1.0 正好落在椭圆边缘，四角约在 1.31，所以外圈取到 1.38。
	 */
	inline void RadialVignette(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const FVector2f& Center, const FVector2f& Radii,
		float InnerT, float MaxAlpha, int32 Rings = 30)
	{
		if (Radii.X <= 1.0f || Radii.Y <= 1.0f || MaxAlpha <= 0.0f || InnerT >= 1.0f)
		{
			return;
		}

		const FLinearColor Black(0.0f, 0.0f, 0.0f, 1.0f);

		constexpr float OuterT = 1.38f;
		const float StepT = (OuterT - InnerT) / static_cast<float>(Rings);
		const float Thickness = FMath::Max(2.0f, Radii.Y * StepT * 1.08f);

		for (int32 Index = 0; Index < Rings; ++Index)
		{
			const float T = OuterT - StepT * (static_cast<float>(Index) + 0.5f);
			if (T <= 0.02f)
			{
				continue;
			}

			// 二次缓出，贴近 CSS 从 38% 到 100% 的过渡手感
			const float K = FMath::Clamp((T - InnerT) / (1.0f - InnerT), 0.0f, 1.0f);
			const float A = MaxAlpha * K * K;

			if (A < 0.003f)
			{
				continue;
			}

			const float RadiusX = Radii.X * T;
			const float RadiusY = Radii.Y * T;
			const int32 Segments = FMath::Clamp(FMath::RoundToInt(RadiusX / 4.0f), 16, 128);

			TArray<FVector2f> Points;
			Points.Reserve(Segments + 1);

			for (int32 Seg = 0; Seg <= Segments; ++Seg)
			{
				const float Angle = 2.0f * PI * static_cast<float>(Seg) / static_cast<float>(Segments);
				Points.Emplace(Center.X + FMath::Cos(Angle) * RadiusX,
					Center.Y + FMath::Sin(Angle) * RadiusY);
			}

			FSlateDrawElement::MakeLines(
				Out, Layer, G.ToPaintGeometry(), Points,
				ESlateDrawEffect::None, Alpha(Black, A), true, Thickness);
		}
	}

	inline void FillText(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const FVector2f& Pos, const FVector2f& Size, const FString& InText,
		const FSlateFontInfo& InFont, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeText(
			Out, Layer,
			G.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)),
			InText, InFont, ESlateDrawEffect::None, Color);
	}
}