#include "SMenuItem.h"
#include "MenuAudio.h"

#include "MenuStyle.h"

#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

void SMenuItem::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SButton::OnMouseEnter(MyGeometry, MouseEvent);
	MenuAudio::Play(EMenuUiSound::Hover);
}

void SMenuItem::Construct(const FArguments& InArgs)
{
	using namespace MenuStyle;

	Label = InArgs._Label;
	SubLabel = InArgs._SubLabel;

	const FSlateBrush NoBrush = FSlateColorBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	TransparentStyle.SetNormal(NoBrush);
	TransparentStyle.SetHovered(NoBrush);
	TransparentStyle.SetPressed(NoBrush);
	TransparentStyle.SetDisabled(NoBrush);
	TransparentStyle.SetNormalPadding(FMargin(0.0f));
	TransparentStyle.SetPressedPadding(FMargin(0.0f));

	const FSlateFontInfo ChevronFont = Font(11);
	const FSlateFontInfo LabelFont = Font(22, 180);		// 22px / .18em
	const FSlateFontInfo SubFont = Font(10, 260);		// 9.5px / .26em

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)

		// 箭头
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(22.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("\u25B6")))
				.Font(ChevronFont)
				.ColorAndOpacity_Lambda([this]()
				{
					return FSlateColor(IsHighlighted()
						? MenuStyle::Accent
						: MenuStyle::Alpha(MenuStyle::Accent, 0.26f));
				})
			]
		]

		// 中文标题
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(LabelFont)
			.ColorAndOpacity_Lambda([this]()
			{
				return FSlateColor(IsHighlighted() ? MenuStyle::TextBright : MenuStyle::Text);
			})
		]

		// 顶开间距，把英文副标题推到右端
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		]

		// 英文副标题
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(14.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(STextBlock)
			.Text(SubLabel)
			.Font(SubFont)
			.ColorAndOpacity_Lambda([this]()
			{
				return FSlateColor(IsHighlighted() ? MenuStyle::Accent : MenuStyle::TextDim);
			})
		];

	SButton::Construct(SButton::FArguments()
		.ButtonStyle(&TransparentStyle)
		.ContentPadding(TAttribute<FMargin>::CreateLambda([this]()
		{
			// 悬停时正文整体右移 8px，和网页版的 padding-left 变化对应
			return IsHighlighted() ? FMargin(14.0f, 17.0f, 18.0f, 17.0f) : FMargin(6.0f, 17.0f, 18.0f, 17.0f);
		}))
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Center)
		.OnClicked(MenuAudio::WrapClick(InArgs._OnClicked))
		[
			Row
		]);
}

bool SMenuItem::IsHighlighted() const
{
	return IsHovered() || HasAnyUserFocus();
}

int32 SMenuItem::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());

	if (IsHighlighted() && Size.X > 1.0f)
	{
		// 底纹：左侧金色 13% 渐隐到 74% 处透明
		const float Strength = IsPressed() ? 0.22f : 0.13f;

		TArray<FSlateGradientStop> Stops;
		Stops.Emplace(FVector2f(0.0f, 0.0f), Alpha(Accent, Strength));
		Stops.Emplace(FVector2f(Size.X * 0.74f, 0.0f), Alpha(Accent, 0.0f));
		Stops.Emplace(FVector2f(Size.X, 0.0f), Alpha(Accent, 0.0f));

		FSlateDrawElement::MakeGradient(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(FVector2f::ZeroVector)),
			Stops, EOrientation::Orient_Horizontal, ESlateDrawEffect::None);

		// 左侧竖条
		FillRect(OutDrawElements, LayerId, AllottedGeometry,
			FVector2f(0.0f, 0.0f), FVector2f(2.0f, Size.Y), Accent);
	}

	return SButton::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle, bParentEnabled);
}
