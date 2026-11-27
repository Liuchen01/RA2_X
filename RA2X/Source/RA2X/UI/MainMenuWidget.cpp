#include "MainMenuWidget.h"

#include "MainMenuPlayerController.h"
#include "MenuPage.h"
#include "MenuStyle.h"
#include "SBattleBackground.h"
#include "SMenuItem.h"
#include "SMenuToast.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** 键帽描边画刷：白 3% 填充 + 白 14% 的 1px 描边 */
	const FSlateRoundedBoxBrush GKbdBrush(
		FLinearColor(1.0f, 1.0f, 1.0f, 0.03f), 2.0f,
		FLinearColor(1.0f, 1.0f, 1.0f, 0.14f), 1.0f);

	/** 五角星徽标：外六边形 + 内六边形 + 五角星，全部描边绘制 */
	class SBrandMark : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBrandMark) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) {}

		virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override
		{
			return FVector2D(50.0f, 50.0f);
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
			const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
			int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
		{
			using namespace MenuStyle;

			const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());
			const FVector2f Center(Size.X * 0.5f, Size.Y * 0.5f);
			const float Scale = Size.X / 50.0f;

			auto Hexagon = [&](float Radius, float Alpha01, float Thickness)
			{
				TArray<FVector2f> Points;
				Points.Reserve(7);
				for (int32 Index = 0; Index <= 6; ++Index)
				{
					const float Angle = -HALF_PI + 2.0f * PI * static_cast<float>(Index) / 6.0f;
					Points.Emplace(Center.X + FMath::Cos(Angle) * Radius * Scale,
						Center.Y + FMath::Sin(Angle) * Radius * Scale);
				}
				Stroke(OutDrawElements, LayerId, AllottedGeometry, Points, Alpha(Accent, Alpha01), Thickness * Scale);
			};

			Hexagon(23.5f, 0.85f, 2.6f);
			Hexagon(16.5f, 0.35f, 1.0f);

			// 五角星：外角 13.5、内角 5.5，10 个顶点连成闭合折线
			TArray<FVector2f> Star;
			Star.Reserve(11);
			for (int32 Index = 0; Index <= 10; ++Index)
			{
				const float Radius = (Index % 2 == 0) ? 13.5f : 5.5f;
				const float Angle = -HALF_PI + 2.0f * PI * static_cast<float>(Index) / 10.0f;
				Star.Emplace(Center.X + FMath::Cos(Angle) * Radius * Scale,
					Center.Y + FMath::Sin(Angle) * Radius * Scale);
			}
			Stroke(OutDrawElements, LayerId, AllottedGeometry, Star, Accent, 2.4f * Scale);

			return LayerId;
		}
	};

	/** 呼吸状态灯 */
	class SStatusDot : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SStatusDot) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			SetCanTick(true);
		}

		virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override
		{
			return FVector2D(5.0f, 5.0f);
		}

		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
		{
			Elapsed += InDeltaTime;
			Invalidate(EInvalidateWidgetReason::Paint);
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
			const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
			int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
		{
			using namespace MenuStyle;

			const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());
			const FVector2f Center(Size.X * 0.5f, Size.Y * 0.5f);

			// 2.4s 一个呼吸周期，alpha 在 1.0 与 0.28 之间摆动
			const float Phase = FMath::Sin(Elapsed / 2.4f * 2.0f * PI);
			const float DotAlpha = 0.64f + 0.36f * Phase;

			Stroke(OutDrawElements, LayerId, AllottedGeometry,
				CirclePoints(Center, 4.0f, 24), Alpha(Accent, 0.16f * DotAlpha), 6.0f);
			Stroke(OutDrawElements, LayerId + 1, AllottedGeometry,
				CirclePoints(Center, 2.5f, 20), Alpha(Accent, DotAlpha), 5.0f);

			return LayerId + 1;
		}

	private:
		mutable float Elapsed = 0.0f;
	};
}

void SMainMenuWidget::Construct(const FArguments& InArgs)
{
	using namespace MenuStyle;

	OwnerController = InArgs._OwnerController;

	// 控制器会传进来一个跨页共用的提示条实例；没有就自建，保证单独使用也能弹提示
	Toast = InArgs._Toast.IsValid() ? InArgs._Toast : SNew(SMenuToast);

	const FSlateFontInfo MetaFont = Font(10, 140);
	const FSlateFontInfo KeyFont = Font(9, 60);
	const FSlateFontInfo BrandFont = Font(22, 300);
	const FSlateFontInfo BrandSubFont = Font(10, 420);
	const FSlateFontInfo TitleFont = Font(76, 60);

	auto MakeSig = [&MetaFont](const FString& Str, const FLinearColor& Color)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(Str))
			.Font(MetaFont)
			.ColorAndOpacity(FSlateColor(Color));
	};

	auto MakeKey = [&KeyFont](const FString& Key)
	{
		return SNew(SBorder)
			.BorderImage(&GKbdBrush)
			.Padding(FMargin(6.0f, 2.0f, 6.0f, 2.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Key))
				.Font(KeyFont)
				.ColorAndOpacity(FSlateColor(Text))
			];
	};

	// ---------------------------------------------------------------- 顶栏
	TSharedRef<SWidget> TopBar =
		SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(50.0f)
			.HeightOverride(50.0f)
			[
				SNew(SBrandMark)
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(16.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("中华崛起")))
				.Font(BrandFont)
				.ColorAndOpacity(FSlateColor(TextBright))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 9.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("CHINA RISING")))
				.Font(BrandSubFont)
				.ColorAndOpacity(FSlateColor(Alpha(Accent, 0.72f)))
			]
		]

		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Top)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSig(TEXT("版本 "), TextDim) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSig(TEXT("v0.11"), Accent) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSig(TEXT("   ·   构建 "), TextDim) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSig(TEXT("2026.11.25"), Accent) ]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Right)
			.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSig(TEXT("资产 "), TextDim) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSig(TEXT("63"), Accent) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSig(TEXT(" 项"), TextDim) ]
			]
		];

	// ---------------------------------------------------------------- 标题
	TSharedRef<SWidget> Hero =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Left)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("红警")))
			.Font(TitleFont)
			.ColorAndOpacity(FSlateColor(TitleTop))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Left)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("中华崛起")))
			.Font(TitleFont)
			.ColorAndOpacity(FSlateColor(TitleBottom))
		];

	// ---------------------------------------------------------------- 菜单
	// 五项：自定义战役 / 存档 / 设置 / 资产图鉴 / 退出
	const TCHAR* Labels[] = { TEXT("自定义战役"), TEXT("存档"), TEXT("设置"), TEXT("资产图鉴"), TEXT("退出") };
	const TCHAR* Subs[] = { TEXT("CUSTOM CAMPAIGN"), TEXT("SAVE / LOAD"), TEXT("OPTIONS"), TEXT("ASSET CODEX"), TEXT("EXIT") };
	constexpr int32 NumItems = UE_ARRAY_COUNT(Labels);

	TSharedRef<SVerticalBox> MenuBox = SNew(SVerticalBox);
	for (int32 Index = 0; Index < NumItems; ++Index)
	{
		MenuBox->AddSlot()
			.AutoHeight()
			.HAlign(HAlign_Left)
			.Padding(FMargin(0.0f, 0.0f, 0.0f, 3.0f))
			[
				SNew(SBox)
				.WidthOverride(430.0f)
				[
					BuildMenuItem(Index, FText::FromString(Labels[Index]), FText::FromString(Subs[Index]))
				]
			];
	}

	TSharedRef<SWidget> MainArea =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Left)
		[
			Hero
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Left)
		.Padding(FMargin(0.0f, 47.0f, 0.0f, 0.0f))
		[
			MenuBox
		];

	// ---------------------------------------------------------------- 底栏
	TSharedRef<SWidget> Footer =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBox)
			.HeightOverride(1.0f)
			[
				SNew(SImage)
				.Image(WhiteBrush())
				.ColorAndOpacity(FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.045f)))
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeKey(TEXT("↑")) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(3.0f, 0.0f))[ MakeKey(TEXT("↓")) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ MakeSig(TEXT("  选择   ·   "), TextDim) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeKey(TEXT("Enter")) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ MakeSig(TEXT("  确认   ·   "), TextDim) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeKey(TEXT("Esc")) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ MakeSig(TEXT("  返回"), TextDim) ]
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				SNullWidget::NullWidget
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
					[
						SNew(SBox).WidthOverride(5.0f).HeightOverride(5.0f)
						[
							SNew(SStatusDot)
						]
					]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						MakeSig(TEXT("系统就绪 · 等待指挥官"), TextDim)
					]
			]
		];

	// ---------------------------------------------------------------- 组装
	ChildSlot
	[
		SNew(SOverlay)

		// 程序化绘制的不透明背景
		+ SOverlay::Slot()
		[
			SNew(SBattleBackground)
		]

		// 内容层
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
			.Padding(FMargin(60.0f, 26.0f, 60.0f, 26.0f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					TopBar
				]

				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				.VAlign(VAlign_Center)
				.HAlign(HAlign_Left)
				.Padding(FMargin(23.0f, 0.0f, 0.0f, 0.0f))
				[
					MainArea
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					Footer
				]
			]
		]

		// 底部提示条，浮在最上层
		+ SOverlay::Slot()
		[
			Toast.ToSharedRef()
		]
	];
}

TSharedRef<SWidget> SMainMenuWidget::BuildMenuItem(int32 Index, const FText& Label, const FText& SubLabel)
{
	TSharedRef<SMenuItem> Item = SNew(SMenuItem)
		.Label(Label)
		.SubLabel(SubLabel)
		.OnClicked_Lambda([this, Index]()
		{
			HandleMenuClicked(Index);
			return FReply::Handled();
		});

	MenuButtons.Add(Item);

	return Item;
}

void SMainMenuWidget::ShowToast(const FString& Message)
{
	if (Toast.IsValid())
	{
		Toast->Show(Message);
	}
}

void SMainMenuWidget::HandleMenuClicked(int32 Index)
{
	AMainMenuPlayerController* PC = OwnerController.Get();
	if (!PC)
	{
		return;
	}

	switch (Index)
	{
	case 0:
		// 自定义战役：进配置页
		PC->NavigateTo(EMenuPage::Campaign);
		break;

	case 1:
		PC->NavigateTo(EMenuPage::Saves);
		break;

	case 2:
		PC->NavigateTo(EMenuPage::Options);
		break;

	case 3:
		PC->NavigateTo(EMenuPage::Codex);
		break;

	case 4:
		PC->QuitToDesktop();
		break;

	default:
		break;
	}
}

void SMainMenuWidget::FocusFirstItem()
{
	if (MenuButtons.Num() > 0 && MenuButtons[0].IsValid())
	{
		FSlateApplication::Get().SetUserFocus(0, MenuButtons[0], EFocusCause::SetDirectly);
	}
}
