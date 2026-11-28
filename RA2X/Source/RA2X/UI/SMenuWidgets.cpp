#include "SMenuWidgets.h"
#include "MenuAudio.h"

#include "MenuStyle.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** 键帽与标签片的公共描边画刷 */
	const FSlateRoundedBoxBrush GKbdBrushWidgets(
		FLinearColor(1.0f, 1.0f, 1.0f, 0.03f), 2.0f,
		FLinearColor(1.0f, 1.0f, 1.0f, 0.14f), 1.0f);

	/** 把按钮样式统一置成全透明：底与描边由各自的 OnPaint 负责 */
	void MakeTransparent(FButtonStyle& Style)
	{
		const FSlateBrush NoBrush = FSlateColorBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		Style.SetNormal(NoBrush);
		Style.SetHovered(NoBrush);
		Style.SetPressed(NoBrush);
		Style.SetDisabled(NoBrush);
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
	}

	/**
	 * 画一个带 1px 描边的面板。
	 *
	 * 这里刻意不用 FSlateRoundedBoxBrush：在本引擎版本上，把「圆角 + 描边」的
	 * RoundedBox 画刷直接丢给 MakeBox 会整块渲染成不透明白色（圆角半径为 0 时才正常），
	 * 卡片、标签片、按钮全都会被涂白并盖住文字。用实心矩形 + 四条边拼出来最稳。
	 */
	void PaintPanel(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const FVector2f& Pos, const FVector2f& Size,
		const FLinearColor& Fill, const FLinearColor& Outline, float OutlineWidth)
	{
		if (Size.X <= 0.0f || Size.Y <= 0.0f)
		{
			return;
		}

		MenuStyle::FillRect(Out, Layer, G, Pos, Size, Fill);

		if (Outline.A > 0.0f && OutlineWidth > 0.0f)
		{
			const float T = FMath::Min(OutlineWidth, FMath::Min(Size.X, Size.Y) * 0.5f);

			// 上下两条横边
			MenuStyle::FillRect(Out, Layer + 1, G, Pos, FVector2f(Size.X, T), Outline);
			MenuStyle::FillRect(Out, Layer + 1, G,
				FVector2f(Pos.X, Pos.Y + Size.Y - T), FVector2f(Size.X, T), Outline);

			// 左右两条竖边
			MenuStyle::FillRect(Out, Layer + 1, G, Pos, FVector2f(T, Size.Y), Outline);
			MenuStyle::FillRect(Out, Layer + 1, G,
				FVector2f(Pos.X + Size.X - T, Pos.Y), FVector2f(T, Size.Y), Outline);
		}
	}
}

// ==================================================================== SFlatButton

void SFlatButton::Construct(const FArguments& InArgs)
{
	using namespace MenuStyle;

	Variant = InArgs._Variant;
	MinWidth = InArgs._MinWidth;
	MinHeight = InArgs._MinHeight;

	MakeTransparent(TransparentStyle);

	// 主按钮是金底深字，其余是深底浅字
	const FLinearColor TextColor = (Variant == EFlatButtonVariant::Primary) ? Bg : TextBright;

	SButton::Construct(SButton::FArguments()
		.ButtonStyle(&TransparentStyle)
		.ContentPadding(FMargin(20.0f, 11.0f, 20.0f, 11.0f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked(MenuAudio::WrapClick(InArgs._OnClicked, InArgs._Sound))
		[
			SNew(STextBlock)
			.Text(InArgs._Label)
			.Font(Font(Variant == EFlatButtonVariant::Primary ? 14 : 13, 180))
			.ColorAndOpacity_Lambda([this, TextColor]()
			{
				if (!IsEnabled())
				{
					return FSlateColor(MenuStyle::Alpha(TextColor, 0.32f));
				}
				return FSlateColor(TextColor);
			})
		]);
}

bool SFlatButton::IsLit() const
{
	return IsHovered() || HasAnyUserFocus();
}

FVector2D SFlatButton::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const FVector2D Base = SCompoundWidget::ComputeDesiredSize(LayoutScaleMultiplier);
	return FVector2D(FMath::Max(static_cast<float>(Base.X), MinWidth),
		FMath::Max(static_cast<float>(Base.Y), MinHeight));
}

int32 SFlatButton::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());

	if (Size.X > 1.0f && Size.Y > 1.0f)
	{
		const bool bEnabled = IsEnabled();
		const bool bLit = bEnabled && IsLit();
		const bool bDown = bEnabled && IsPressed();

		FLinearColor Fill = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
		FLinearColor Outline = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
		float OutlineWidth = 1.0f;

		switch (Variant)
		{
		case EFlatButtonVariant::Primary:
			// 金色实底：按下压暗、悬停提亮，形成可感知的按压回馈
			Fill = bDown ? Alpha(Accent, 0.78f)
				: (bLit ? Alpha(Accent, 1.0f) : Alpha(Accent, 0.92f));
			Outline = Alpha(Accent, 0.0f);
			break;

		case EFlatButtonVariant::Secondary:
			Fill = bDown ? Alpha(Accent, 0.16f)
				: (bLit ? Alpha(Accent, 0.10f) : FLinearColor(1.0f, 1.0f, 1.0f, 0.045f));
			Outline = bLit ? Accent : FLinearColor(1.0f, 1.0f, 1.0f, 0.16f);
			break;

		case EFlatButtonVariant::Danger:
			Fill = bDown ? Alpha(Danger, 0.18f)
				: (bLit ? Alpha(Danger, 0.12f) : FLinearColor(1.0f, 1.0f, 1.0f, 0.03f));
			Outline = bLit ? Danger : Alpha(Danger, 0.55f);
			break;

		case EFlatButtonVariant::Ghost:
			Fill = bDown ? Alpha(Accent, 0.14f)
				: (bLit ? Alpha(Accent, 0.08f) : FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
			Outline = bLit ? Alpha(Accent, 0.6f) : FLinearColor(1.0f, 1.0f, 1.0f, 0.12f);
			break;
		}

		if (!bEnabled)
		{
			Fill = FLinearColor(1.0f, 1.0f, 1.0f, 0.03f);
			Outline = FLinearColor(1.0f, 1.0f, 1.0f, 0.07f);
		}

		PaintPanel(OutDrawElements, LayerId, AllottedGeometry,
			FVector2f::ZeroVector, Size, Fill, Outline, OutlineWidth);
	}

	return SButton::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle, bParentEnabled);
}

// ==================================================================== SChoiceChip

void SChoiceChip::Construct(const FArguments& InArgs)
{
	using namespace MenuStyle;

	SelectedAttr = InArgs._Selected;
	MinWidth = InArgs._MinWidth;

	MakeTransparent(TransparentStyle);

	SButton::Construct(SButton::FArguments()
		.ButtonStyle(&TransparentStyle)
		.ContentPadding(FMargin(16.0f, 8.0f, 16.0f, 8.0f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked(MenuAudio::WrapClick(InArgs._OnClicked))
		[
			SNew(STextBlock)
			.Text(InArgs._Label)
			.Font(Font(12, 200))
			.ColorAndOpacity_Lambda([this]()
			{
				if (!IsEnabled())
				{
					return FSlateColor(MenuStyle::Alpha(MenuStyle::TextDim, 0.45f));
				}

				const bool bSelected = SelectedAttr.Get(false);
				return FSlateColor(bSelected ? MenuStyle::Bg : MenuStyle::Text);
			})
		]);
}

FVector2D SChoiceChip::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const FVector2D Base = SCompoundWidget::ComputeDesiredSize(LayoutScaleMultiplier);
	return FVector2D(FMath::Max(static_cast<float>(Base.X), MinWidth), Base.Y);
}

int32 SChoiceChip::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());
	const bool bSelected = SelectedAttr.Get(false);
	const bool bEnabled = IsEnabled();
	const bool bLit = bEnabled && (IsHovered() || HasAnyUserFocus());

	if (Size.X > 1.0f && Size.Y > 1.0f)
	{
		FLinearColor Fill = FLinearColor(1.0f, 1.0f, 1.0f, 0.025f);
		FLinearColor Outline = FLinearColor(1.0f, 1.0f, 1.0f, 0.10f);

		if (bSelected && bEnabled)
		{
			Fill = Accent;
			Outline = Accent;
		}
		else if (!bEnabled)
		{
			Fill = FLinearColor(1.0f, 1.0f, 1.0f, 0.015f);
			Outline = FLinearColor(1.0f, 1.0f, 1.0f, 0.05f);
		}
		else if (bLit)
		{
			Fill = Alpha(Accent, 0.12f);
			Outline = Alpha(Accent, 0.65f);
		}

		PaintPanel(OutDrawElements, LayerId, AllottedGeometry,
			FVector2f::ZeroVector, Size, Fill, Outline, 1.0f);
	}

	return SButton::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle, bParentEnabled);
}

// ==================================================================== SPortraitPanel

void SPortraitPanel::Construct(const FArguments& InArgs)
{
	Cat = InArgs._AssetCat;
	AspectRatio = FMath::Max(InArgs._AspectRatio, 0.1f);

	// 图片画刷必须在这个时机建：Slate 已初始化，且只建一次，OnPaint 里只读
	if (!InArgs._ImageFile.IsEmpty())
	{
		const FString AbsolutePath =
			FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Assets/Portraits") / InArgs._ImageFile);

		if (FPaths::FileExists(AbsolutePath))
		{
			Brush = MakeShared<FSlateDynamicImageBrush>(
				FName(*AbsolutePath), FVector2D(512.0f, 384.0f));
		}
	}
}

FVector2D SPortraitPanel::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	// 立绘按 4:3 占位，宽度由外层 SBox 决定
	return FVector2D(180.0f, 180.0f / AspectRatio);
}

int32 SPortraitPanel::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());

	if (Size.X <= 1.0f || Size.Y <= 1.0f)
	{
		return LayerId;
	}

	if (Brush.IsValid())
	{
		FSlateDrawElement::MakeBox(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(FVector2f::ZeroVector)),
			Brush.Get(), ESlateDrawEffect::None, FLinearColor::White);

		return LayerId;
	}

	// ---- 降级：按分类画几何剪影 ----
	PaintSilhouette(OutDrawElements, LayerId, AllottedGeometry,
		FVector2f::ZeroVector, Size, Alpha(TextDim, 0.55f), 1.6f);

	return LayerId;
}

void SPortraitPanel::PaintSilhouette(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
	const FVector2f& Pos, const FVector2f& Size, const FLinearColor& Color, float Thickness) const
{
	using namespace MenuStyle;

	// 统一在 100×75 的虚拟画布上构图，最后等比缩放并居中，避免各分类比例不一致
	constexpr float CanvasW = 100.0f;
	constexpr float CanvasH = 75.0f;

	const float Scale = FMath::Min(Size.X / CanvasW, Size.Y / CanvasH);
	const FVector2f Origin(
		Pos.X + (Size.X - CanvasW * Scale) * 0.5f,
		Pos.Y + (Size.Y - CanvasH * Scale) * 0.5f);

	// 虚拟坐标 → 局部坐标
	auto P = [&](float X, float Y)
	{
		return FVector2f(Origin.X + X * Scale, Origin.Y + Y * Scale);
	};

	auto Box = [&](float X, float Y, float W, float H, float Alpha01 = 0.14f)
	{
		FillRect(Out, Layer, G, P(X, Y), FVector2f(W * Scale, H * Scale), Alpha(Color, Alpha01));
	};

	auto Seg = [&](std::initializer_list<FVector2f> Points, float Width = 1.0f)
	{
		TArray<FVector2f> Mapped;
		Mapped.Reserve(static_cast<int32>(Points.size()));
		for (const FVector2f& Point : Points)
		{
			Mapped.Emplace(Origin.X + Point.X * Scale, Origin.Y + Point.Y * Scale);
		}
		Stroke(Out, Layer, G, Mapped, Color, Width * Thickness);
	};

	switch (Cat)
	{
	case EAssetCat::Infantry:
	{
		// 人形：头 + 躯干 + 双腿 + 一支步枪
		Stroke(Out, Layer, G, CirclePoints(P(50.0f, 20.0f), 6.0f * Scale, 24), Color, Thickness);
		Box(44.0f, 27.0f, 12.0f, 22.0f, 0.16f);
		Seg({ FVector2f(50.0f, 49.0f), FVector2f(42.0f, 66.0f) });
		Seg({ FVector2f(50.0f, 49.0f), FVector2f(58.0f, 66.0f) });
		Seg({ FVector2f(36.0f, 33.0f), FVector2f(64.0f, 33.0f) });
		Seg({ FVector2f(64.0f, 33.0f), FVector2f(72.0f, 27.0f) });
		break;
	}

	case EAssetCat::Vehicle:
	{
		// 载具：履带 + 车体 + 炮塔 + 炮管
		Box(24.0f, 52.0f, 52.0f, 9.0f, 0.20f);
		Box(28.0f, 40.0f, 44.0f, 12.0f, 0.16f);
		Box(40.0f, 30.0f, 20.0f, 10.0f, 0.18f);
		Seg({ FVector2f(60.0f, 34.0f), FVector2f(82.0f, 34.0f) }, 2.0f);
		// 负重轮
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Stroke(Out, Layer, G,
				CirclePoints(P(32.0f + Index * 12.0f, 56.5f), 3.0f * Scale, 16), Color, Thickness);
		}
		break;
	}

	case EAssetCat::Air:
	{
		// 空军：机翼三角 + 机身 + 尾翼
		Seg({ FVector2f(50.0f, 20.0f), FVector2f(18.0f, 52.0f), FVector2f(82.0f, 52.0f), FVector2f(50.0f, 20.0f) });
		Seg({ FVector2f(50.0f, 14.0f), FVector2f(50.0f, 66.0f) }, 1.6f);
		Seg({ FVector2f(41.0f, 62.0f), FVector2f(59.0f, 62.0f) });
		Box(48.0f, 26.0f, 4.0f, 26.0f, 0.12f);
		break;
	}

	case EAssetCat::Building:
	{
		// 建筑：墙体 + 斜屋顶 + 门
		Box(26.0f, 38.0f, 48.0f, 28.0f, 0.15f);
		Seg({ FVector2f(20.0f, 38.0f), FVector2f(50.0f, 18.0f), FVector2f(80.0f, 38.0f) }, 1.6f);
		Box(44.0f, 50.0f, 12.0f, 16.0f, 0.24f);
		Seg({ FVector2f(26.0f, 38.0f), FVector2f(26.0f, 66.0f) });
		Seg({ FVector2f(74.0f, 38.0f), FVector2f(74.0f, 66.0f) });
		break;
	}

	case EAssetCat::Defense:
	{
		// 防御：塔座 + 枪口 + 基座
		Box(34.0f, 48.0f, 32.0f, 20.0f, 0.16f);
		Box(41.0f, 30.0f, 18.0f, 18.0f, 0.22f);
		Seg({ FVector2f(59.0f, 36.0f), FVector2f(78.0f, 28.0f) }, 2.2f);
		Seg({ FVector2f(41.0f, 36.0f), FVector2f(28.0f, 30.0f) }, 2.2f);
		Seg({ FVector2f(28.0f, 66.0f), FVector2f(72.0f, 66.0f) }, 1.6f);
		break;
	}

	case EAssetCat::Effect:
	default:
	{
		// 特效：八向星芒 + 中心亮点
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const float Angle = 2.0f * PI * static_cast<float>(Index) / 8.0f;
			const float Inner = (Index % 2 == 0) ? 6.0f : 11.0f;
			const float Outer = (Index % 2 == 0) ? 30.0f : 22.0f;
			Seg({
				FVector2f(50.0f + FMath::Cos(Angle) * Inner, 40.0f + FMath::Sin(Angle) * Inner * 0.75f),
				FVector2f(50.0f + FMath::Cos(Angle) * Outer, 40.0f + FMath::Sin(Angle) * Outer * 0.75f)
			});
		}
		Stroke(Out, Layer, G, CirclePoints(P(50.0f, 40.0f), 9.0f * Scale, 20), Alpha(Color, 0.5f), Thickness);
		break;
	}
	}
}

// ==================================================================== SFactionCard

void SFactionCard::Construct(const FArguments& InArgs)
{
	using namespace MenuStyle;

	SelectedAttr = InArgs._Selected;
	CardColor = InArgs._CardColor;

	MakeTransparent(TransparentStyle);

	const int32 Count = InArgs._AssetCount;
	const FText CountLabel = InArgs._CountLabel;

	SButton::Construct(SButton::FArguments()
		.ButtonStyle(&TransparentStyle)
		.ContentPadding(FMargin(18.0f, 16.0f, 18.0f, 16.0f))
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.OnClicked(MenuAudio::WrapClick(InArgs._OnClicked))
		[
			SNew(SVerticalBox)

			// 代表色条
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SBox)
				.HeightOverride(3.0f)
				[
					SNew(SImage)
					.Image(WhiteBrush())
					.ColorAndOpacity_Lambda([this]()
					{
						return FSlateColor(IsEnabled()
							? CardColor
							: MenuStyle::Alpha(MenuStyle::TextDim, 0.3f));
					})
				]
			]

			// 中文名
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.Text(InArgs._Name)
				.Font(Font(21, 140))
				.ColorAndOpacity_Lambda([this]()
				{
					if (!IsEnabled())
					{
						return FSlateColor(MenuStyle::Alpha(MenuStyle::TextDim, 0.4f));
					}
					return FSlateColor(SelectedAttr.Get(false)
						? MenuStyle::TextBright
						: MenuStyle::Text);
				})
			]

			// 英文名
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.Text(InArgs._En)
				.Font(Font(9, 300))
				.ColorAndOpacity_Lambda([this]()
				{
					if (!IsEnabled())
					{
						return FSlateColor(MenuStyle::Alpha(MenuStyle::TextDim, 0.28f));
					}
					return FSlateColor(SelectedAttr.Get(false)
						? MenuStyle::Alpha(MenuStyle::Accent, 0.92f)
						: MenuStyle::Alpha(MenuStyle::TextDim, 0.9f));
				})
			]

			// 资产数
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
			[
				CountLabel.IsEmpty()
				? StaticCastSharedRef<SWidget>(
					SNew(SHorizontalBox)

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("%d"), Count)))
						.Font(Font(14, 60))
						.ColorAndOpacity_Lambda([this]()
						{
							return FSlateColor(IsEnabled()
								? MenuStyle::Accent
								: MenuStyle::Alpha(MenuStyle::TextDim, 0.35f));
						})
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(6.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("项资产")))
						.Font(Font(9, 120))
						.ColorAndOpacity(FSlateColor(MenuStyle::TextDim))
					])
				: StaticCastSharedRef<SWidget>(
					SNew(STextBlock)
					.Text(CountLabel)
					.Font(Font(9, 120))
					.ColorAndOpacity_Lambda([this]()
					{
						return FSlateColor(IsEnabled()
							? MenuStyle::Alpha(MenuStyle::Accent, 0.78f)
							: MenuStyle::Alpha(MenuStyle::TextDim, 0.35f));
					}))
			]
		]);
}

FVector2D SFactionCard::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const FVector2D Base = SCompoundWidget::ComputeDesiredSize(LayoutScaleMultiplier);
	return FVector2D(FMath::Max(static_cast<float>(Base.X), 178.0f),
		FMath::Max(static_cast<float>(Base.Y), 138.0f));
}

int32 SFactionCard::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());

	if (Size.X > 1.0f && Size.Y > 1.0f)
	{
		const bool bSelected = SelectedAttr.Get(false);
		const bool bEnabled = IsEnabled();
		const bool bLit = bEnabled && (IsHovered() || HasAnyUserFocus());

		FLinearColor Fill = FLinearColor(1.0f, 1.0f, 1.0f, 0.022f);
		FLinearColor Outline = FLinearColor(1.0f, 1.0f, 1.0f, 0.10f);
		float OutlineWidth = 1.0f;

		if (bSelected && bEnabled)
		{
			Fill = Alpha(CardColor, 0.13f);
			Outline = Accent;
			OutlineWidth = 2.0f;
		}
		else if (!bEnabled)
		{
			Fill = FLinearColor(1.0f, 1.0f, 1.0f, 0.010f);
			Outline = FLinearColor(1.0f, 1.0f, 1.0f, 0.045f);
		}
		else if (bLit)
		{
			Fill = Alpha(Accent, 0.07f);
			Outline = Alpha(Accent, 0.55f);
		}

		PaintPanel(OutDrawElements, LayerId, AllottedGeometry,
			FVector2f::ZeroVector, Size, Fill, Outline, OutlineWidth);

		// 选中角标：右上角一道粗斜线，视觉上就是个切角标记
		if (bSelected && bEnabled)
		{
			constexpr float Corner = 20.0f;
			TArray<FVector2f> Mark;
			Mark.Emplace(Size.X - Corner, 0.0f);
			Mark.Emplace(Size.X, Corner);

			// 反向再描一遍，让粗线两端不越过卡片边界
			Stroke(OutDrawElements, LayerId + 1, AllottedGeometry, Mark,
				Alpha(Accent, 0.28f), 12.0f);
			Stroke(OutDrawElements, LayerId + 1, AllottedGeometry, Mark, Accent, 5.0f);
		}

		// 置灰时压一层暗罩，视觉上明确「不可选」而不是「没选中」
		if (!bEnabled)
		{
			FillRect(OutDrawElements, LayerId + 1, AllottedGeometry,
				FVector2f::ZeroVector, Size, FLinearColor(0.0f, 0.0f, 0.0f, 0.28f));
		}
	}

	return SButton::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle, bParentEnabled);
}

// ==================================================================== SPanelButton

void SPanelButton::Construct(const FArguments& InArgs)
{
	SelectedAttr = InArgs._Selected;
	Padding = InArgs._Padding;
	Radius = InArgs._Radius;

	MakeTransparent(TransparentStyle);

	SButton::Construct(SButton::FArguments()
		.ButtonStyle(&TransparentStyle)
		.ContentPadding(Padding)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.OnClicked(MenuAudio::WrapClick(InArgs._OnClicked))
		[
			InArgs._Content.Widget
		]);
}

int32 SPanelButton::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());

	if (Size.X > 1.0f && Size.Y > 1.0f)
	{
		const bool bSelected = SelectedAttr.Get(false);
		const bool bEnabled = IsEnabled();
		const bool bLit = bEnabled && (IsHovered() || HasAnyUserFocus());

		FLinearColor Fill = FLinearColor(1.0f, 1.0f, 1.0f, 0.018f);
		FLinearColor Outline = FLinearColor(1.0f, 1.0f, 1.0f, 0.07f);

		if (bSelected && bEnabled)
		{
			Fill = Alpha(Accent, 0.10f);
			Outline = Accent;
		}
		else if (!bEnabled)
		{
			Fill = FLinearColor(1.0f, 1.0f, 1.0f, 0.008f);
			Outline = FLinearColor(1.0f, 1.0f, 1.0f, 0.04f);
		}
		else if (bLit)
		{
			Fill = Alpha(Accent, 0.055f);
			Outline = Alpha(Accent, 0.42f);
		}

		PaintPanel(OutDrawElements, LayerId, AllottedGeometry,
			FVector2f::ZeroVector, Size, Fill, Outline, 1.0f);

		// 选中时左侧一条 2px 金条，与主菜单 SMenuItem 的选中语言一致
		if (bSelected && bEnabled)
		{
			FillRect(OutDrawElements, LayerId + 1, AllottedGeometry,
				FVector2f::ZeroVector, FVector2f(2.0f, Size.Y), Accent);
		}
	}

	return SButton::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle, bParentEnabled);
}

// ==================================================================== SMenuSlider

void SMenuSlider::Construct(const FArguments& InArgs)
{
	MinValue = InArgs._MinValue;
	MaxValue = FMath::Max(InArgs._MaxValue, MinValue + 0.0001f);
	ValueAttr = InArgs._Value;
	OnValueChanged = InArgs._OnValueChanged;
}

FVector2D SMenuSlider::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(220.0f, 18.0f);
}

int32 SMenuSlider::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());

	if (Size.X <= 4.0f || Size.Y <= 2.0f)
	{
		return LayerId;
	}

	const float CenterY = Size.Y * 0.5f;
	const float Ratio = FMath::Clamp(
		(ValueAttr.Get(MinValue) - MinValue) / (MaxValue - MinValue), 0.0f, 1.0f);

	// 轨道：留出左右各 7px 给手柄，手柄圆心才不会被裁掉
	const float TrackLeft = 7.0f;
	const float TrackRight = Size.X - 7.0f;
	const float TrackWidth = FMath::Max(TrackRight - TrackLeft, 1.0f);
	const float HandleX = TrackLeft + TrackWidth * Ratio;

	const bool bLit = HasAnyUserFocus() || IsHovered();

	FillRect(OutDrawElements, LayerId, AllottedGeometry,
		FVector2f(TrackLeft, CenterY - 1.0f), FVector2f(TrackWidth, 2.0f),
		FLinearColor(1.0f, 1.0f, 1.0f, 0.10f));

	// 已填充段用金色，宽度为 0 时 FillRect 会自行跳过
	FillRect(OutDrawElements, LayerId + 1, AllottedGeometry,
		FVector2f(TrackLeft, CenterY - 1.0f), FVector2f(FMath::Max(HandleX - TrackLeft, 0.0f), 2.0f),
		Accent);

	// 手柄：外圈光晕 + 实心圆
	Stroke(OutDrawElements, LayerId + 1, AllottedGeometry,
		CirclePoints(FVector2f(HandleX, CenterY), bLit ? 7.0f : 6.0f, 20),
		Alpha(Accent, bLit ? 0.28f : 0.16f), 5.0f);
	Stroke(OutDrawElements, LayerId + 2, AllottedGeometry,
		CirclePoints(FVector2f(HandleX, CenterY), 4.5f, 18), Accent, 9.0f);

	return LayerId + 2;
}

void SMenuSlider::CommitFromLocalX(const FGeometry& Geometry, float LocalX) const
{
	const FVector2f Size = UE::Slate::CastToVector2f(Geometry.GetLocalSize());
	const float TrackLeft = 7.0f;
	const float TrackWidth = FMath::Max(Size.X - 14.0f, 1.0f);

	const float Ratio = FMath::Clamp((LocalX - TrackLeft) / TrackWidth, 0.0f, 1.0f);
	const float NewValue = MinValue + (MaxValue - MinValue) * Ratio;

	// 量化到 1 单位，避免拖动时出现 73.2841 这种脏值
	const float Rounded = FMath::RoundToFloat(NewValue);
	OnValueChanged.ExecuteIfBound(Rounded);
}

void SMenuSlider::StepBy(float Delta) const
{
	const float Current = ValueAttr.Get(MinValue);
	const float Next = FMath::Clamp(FMath::RoundToFloat(Current) + Delta, MinValue, MaxValue);
	OnValueChanged.ExecuteIfBound(Next);
}

FReply SMenuSlider::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || !IsEnabled())
	{
		return FReply::Unhandled();
	}

	bDragging = true;

	// 点哪跳哪，然后捕获鼠标，拖动到控件外也能继续改
	CommitFromLocalX(MyGeometry, UE::Slate::CastToVector2f(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())).X);

	return FReply::Handled()
		.CaptureMouse(SharedThis(this))
		.SetUserFocus(SharedThis(this), EFocusCause::Mouse);
}

FReply SMenuSlider::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || !bDragging)
	{
		return FReply::Unhandled();
	}

	bDragging = false;
	CommitFromLocalX(MyGeometry, UE::Slate::CastToVector2f(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())).X);

	return FReply::Handled().ReleaseMouseCapture();
}

FReply SMenuSlider::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!bDragging)
	{
		return FReply::Unhandled();
	}

	CommitFromLocalX(MyGeometry, UE::Slate::CastToVector2f(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())).X);

	return FReply::Handled();
}

FReply SMenuSlider::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	// 只有自己持有焦点时才吃掉左右键，否则交给页面做焦点移动
	if (!HasAnyUserFocus())
	{
		return FReply::Unhandled();
	}

	if (Key == EKeys::Left)
	{
		StepBy(-1.0f);
		return FReply::Handled();
	}

	if (Key == EKeys::Right)
	{
		StepBy(1.0f);
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

// ==================================================================== MenuUI

namespace MenuUI
{
	TSharedRef<SWidget> MakeKbd(const FString& Key)
	{
		using namespace MenuStyle;

		return SNew(SBorder)
			.BorderImage(&GKbdBrushWidgets)
			.Padding(FMargin(6.0f, 2.0f, 6.0f, 2.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Key))
				.Font(Font(9, 60))
				.ColorAndOpacity(FSlateColor(Text))
			];
	}

	TSharedRef<SWidget> MakeDivider()
	{
		using namespace MenuStyle;

		return SNew(SBox)
			.HeightOverride(1.0f)
			[
				SNew(SImage)
				.Image(WhiteBrush())
				.ColorAndOpacity(FSlateColor(Line))
			];
	}

	TSharedRef<SWidget> MakeSectionHeader(const FString& Zh, const FString& En)
	{
		using namespace MenuStyle;

		return SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)

				// 中文组名
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Zh))
					.Font(Font(15, 140))
					.ColorAndOpacity(FSlateColor(TextBright))
				]

				// 英文组名
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(10.0f, 0.0f, 0.0f, 1.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(En))
					.Font(Font(9, 300))
					.ColorAndOpacity(FSlateColor(Alpha(Accent, 0.62f)))
				]

				// 向右渐隐的金色延伸线
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				.Padding(FMargin(16.0f, 0.0f, 0.0f, 0.0f))
				[
					SNew(SBox)
					.HeightOverride(1.0f)
					[
						SNew(SImage)
						.Image(WhiteBrush())
						.ColorAndOpacity(FSlateColor(Alpha(Accent, 0.22f)))
					]
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 9.0f, 0.0f, 0.0f))
			[
				MakeDivider()
			];
	}

	TSharedRef<SWidget> MakePageTitle(const FString& Zh, const FString& En)
	{
		using namespace MenuStyle;

		return SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Left)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Zh))
				.Font(Font(40, 90))
				.ColorAndOpacity(FSlateColor(TitleTop))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Left)
			.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(En))
					.Font(Font(10, 420))
					.ColorAndOpacity(FSlateColor(TitleBottom))
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(12.0f, 0.0f, 0.0f, 0.0f))
				[
					SNew(SBox)
					.WidthOverride(46.0f)
					.HeightOverride(1.0f)
					[
						SNew(SImage)
						.Image(WhiteBrush())
						.ColorAndOpacity(FSlateColor(Alpha(Accent, 0.5f)))
					]
				]
			];
	}

	TSharedRef<SWidget> MakeHintBar(const TArray<FKeyHint>& Hints, TAttribute<FText> RightText)
	{
		using namespace MenuStyle;

		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);

		for (int32 Index = 0; Index < Hints.Num(); ++Index)
		{
			const FKeyHint& Hint = Hints[Index];

			Row->AddSlot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(Index == 0 ? 0.0f : 14.0f, 0.0f, 0.0f, 0.0f))
				[
					SNew(SHorizontalBox)

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						MakeKbd(Hint.Key)
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(6.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(Hint.Label))
						.Font(Font(10, 120))
						.ColorAndOpacity(FSlateColor(TextDim))
					]
				];
		}

		Row->AddSlot()
			.FillWidth(1.0f)
			[
				SNullWidget::NullWidget
			];

		Row->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(RightText)
				.Font(Font(10, 120))
				.ColorAndOpacity(FSlateColor(Alpha(Accent, 0.72f)))
			];

		return Row;
	}

	TSharedRef<SWidget> MakeStepButton(const FString& Glyph, FOnClicked OnClicked)
	{
		return SNew(SFlatButton)
			.Label(FText::FromString(Glyph))
			.Variant(EFlatButtonVariant::Ghost)
			.MinWidth(34.0f)
			.MinHeight(30.0f)
			.OnClicked(OnClicked);
	}

	TSharedRef<SWidget> MakeStat(const FString& Label, const FString& Value,
		const FLinearColor& ValueColor)
	{
		using namespace MenuStyle;

		return SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(Font(10, 100))
				.ColorAndOpacity(FSlateColor(TextDim))
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Value))
				.Font(Font(11, 60))
				.ColorAndOpacity(FSlateColor(ValueColor))
			];
	}

	FString FormatMoney(int32 Amount)
	{
		const bool bNegative = Amount < 0;
		FString Digits = FString::FromInt(bNegative ? -Amount : Amount);

		// 从右往左每三位插一个逗号
		for (int32 Index = Digits.Len() - 3; Index > 0; Index -= 3)
		{
			Digits.InsertAt(Index, TEXT(','));
		}

		return bNegative ? TEXT("-") + Digits : Digits;
	}
}
