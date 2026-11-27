#include "SCodexPage.h"

#include "MainMenuPlayerController.h"
#include "MenuStyle.h"
#include "SMenuWidgets.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** 卡片尺寸 */
	constexpr float GCardWidth = 208.0f;
	constexpr float GCardPortraitHeight = 134.0f;
	constexpr float GCardSpacing = 12.0f;

	/**
	 * 卡片立绘底板。
	 * 用纯色画刷而不是 FSlateRoundedBoxBrush：后者带圆角时在本引擎版本上会整块
	 * 渲染成不透明白色，把下面的剪影盖掉。
	 */
	const FSlateColorBrush GCardFrame(FLinearColor(1.0f, 1.0f, 1.0f, 0.022f));
}

void SCodexPage::Construct(const FArguments& InArgs)
{
	using namespace MenuStyle;

	SMenuPageBase::Construct(SMenuPageBase::FArguments()
		.OwnerController(InArgs._OwnerController)
		.TitleZh(TEXT("阵营资产一览"))
		.TitleEn(TEXT("ASSET CODEX"))
		.Toast(InArgs._Toast));

	// 从战役配置页进来时默认停在玩家阵营，少一次手动切换
	if (AMainMenuPlayerController* PC = GetOwner())
	{
		const FString PlayerFaction = PC->GetCampaignConfig().PlayerFaction;
		if (MenuData::IsRealFaction(PlayerFaction))
		{
			ActiveFaction = PlayerFaction;
		}
	}
}

TSharedRef<SWidget> SCodexPage::BuildBody()
{
	using namespace MenuStyle;

	// 卡片网格：SScrollBox / SWrapBox 都没有默认内容槽，必须显式 AddSlot
	SAssignNew(GridScroll, SScrollBox)
		.Orientation(EOrientation::Orient_Vertical)
		.ScrollBarVisibility(EVisibility::Visible)
		.AllowOverscroll(EAllowOverscroll::No)
		.ScrollBarThickness(FVector2D(6.0f, 6.0f))
		.ConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);

	SAssignNew(GridBox, SWrapBox)
		.UseAllottedSize(true)
		.InnerSlotPadding(FVector2D(GCardSpacing, GCardSpacing));

	GridScroll->AddSlot()
		[
			GridBox.ToSharedRef()
		];

	TSharedRef<SWidget> Body = SNew(SVerticalBox)

		// ---------------------------------------------------------- 阵营 tab
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildFactionTabs()
		]

		// ---------------------------------------------------------- 分类 tab
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
		[
			SAssignNew(CategoryTabBox, SHorizontalBox)
		]

		// ---------------------------------------------------------- 卡片网格
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
		[
			GridScroll.ToSharedRef()
		]

		// ---------------------------------------------------------- 合计
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("合计")))
				.Font(Font(9, 260))
				.ColorAndOpacity(FSlateColor(TextDim))
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(12.0f, 0.0f, 0.0f, 0.0f))
			[
				SAssignNew(TotalText, STextBlock)
				.Text(FText::GetEmpty())
				.Font(Font(12, 80))
				.ColorAndOpacity(FSlateColor(Accent))
			]
		];

	// 分类 tab 与网格依赖当前阵营，挂载完成后铺一次首屏内容
	RebuildGrid();

	return Body;
}

TSharedRef<SWidget> SCodexPage::BuildFactionTabs()
{
	using namespace MenuStyle;

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);

	// 三个真实阵营 + 通用
	TArray<FFactionInfo> Tabs = MenuData::GetFactions();
	Tabs.Add(MenuData::GetGenericFaction());

	for (int32 Index = 0; Index < Tabs.Num(); ++Index)
	{
		const FFactionInfo Info = Tabs[Index];

		TSharedRef<SChoiceChip> Chip = SNew(SChoiceChip)
			.Label(FText::FromString(FString::Printf(TEXT("%s  %s"), *Info.Name, *Info.En)))
			.MinWidth(150.0f)
			.Selected_Lambda([this, Id = Info.Id]()
			{
				return ActiveFaction == Id;
			})
			.OnClicked_Lambda([this, Id = Info.Id]()
			{
				SetFaction(Id);
				return FReply::Handled();
			});

		TrackFocusable(Chip);

		Row->AddSlot()
			.AutoWidth()
			.Padding(FMargin(Index == 0 ? 0.0f : 8.0f, 0.0f, 0.0f, 0.0f))
			[
				Chip
			];
	}

	Row->AddSlot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		];

	return Row;
}

TSharedRef<SWidget> SCodexPage::BuildAssetCard(const FAssetEntry& Entry)
{
	using namespace MenuStyle;

	// 建筑只显示 HP，其余显示伤害
	const bool bShowHp = (Entry.Cat == EAssetCat::Building);
	const FString StatLabel = bShowHp ? TEXT("HP") : TEXT("伤害");
	const int32 StatValue = bShowHp ? Entry.Hp : Entry.Dmg;

	return SNew(SVerticalBox)

		// 图片区：图片缺失时 SPortraitPanel 自己画剪影，这里不做事先判断
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(&GCardFrame)
			.Padding(FMargin(0.0f))
			[
				SNew(SBox)
				.HeightOverride(GCardPortraitHeight)
				[
					SNew(SPortraitPanel)
					.ImageFile(Entry.File)
					.AssetCat(Entry.Cat)
				]
			]
		]

		// 文字区
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(9.0f, 8.0f, 9.0f, 9.0f))
		[
			SNew(SVerticalBox)

			// 名称
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Entry.Name))
				.Font(Font(13, 80))
				.ColorAndOpacity(FSlateColor(TextBright))
			]

			// 定位
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Entry.Role))
				.Font(Font(9, 80))
				.ColorAndOpacity(FSlateColor(TextDim))
			]

			// 造价 / 伤害
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("造价 ")))
					.Font(Font(9, 60))
					.ColorAndOpacity(FSlateColor(TextDim))
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(MenuData::FormatValue(Entry.Cost)))
					.Font(Font(10, 40))
					.ColorAndOpacity(FSlateColor(Accent))
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(14.0f, 0.0f, 0.0f, 0.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(StatLabel + TEXT(" ")))
					.Font(Font(9, 60))
					.ColorAndOpacity(FSlateColor(TextDim))
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(MenuData::FormatValue(StatValue)))
					.Font(Font(10, 40))
					.ColorAndOpacity(FSlateColor(Text))
				]
			]

			// 编号
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 7.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Entry.Code))
				.Font(Font(8, 100))
				.ColorAndOpacity(FSlateColor(Alpha(TextDim, 0.7f)))
			]
		];
}

TArray<EAssetCat> SCodexPage::GetCategoriesForCurrentFaction() const
{
	// 通用阵营只有建筑 / 载具 / 特效，分类 tab 必须跟着变，
	// 否则会出现一个永远筛不出东西的「步兵」标签
	if (ActiveFaction == TEXT("GEN"))
	{
		return { EAssetCat::Building, EAssetCat::Vehicle, EAssetCat::Effect };
	}

	return { EAssetCat::Infantry, EAssetCat::Vehicle, EAssetCat::Air, EAssetCat::Building, EAssetCat::Defense };
}

TArray<FAssetEntry> SCodexPage::GetFilteredAssets() const
{
	TArray<FAssetEntry> Source = MenuData::GetAssetsOf(ActiveFaction);

	if (ActiveCat == EAssetCat::Unknown)
	{
		return Source;
	}

	TArray<FAssetEntry> Result;
	for (const FAssetEntry& Entry : Source)
	{
		if (Entry.Cat == ActiveCat)
		{
			Result.Add(Entry);
		}
	}

	return Result;
}

void SCodexPage::SetFaction(const FString& FactionId)
{
	// 切阵营时分类回到「全部」：不同阵营的分类集合不一样，保留旧分类会筛空
	ActiveFaction = FactionId;
	ActiveCat = EAssetCat::Unknown;
	RebuildGrid();
}

void SCodexPage::SetCategory(EAssetCat Cat)
{
	ActiveCat = Cat;
	RebuildGrid();
}

void SCodexPage::RebuildGrid()
{
	using namespace MenuStyle;

	if (!GridBox.IsValid() || !CategoryTabBox.IsValid())
	{
		return;
	}

	// ---------------------------------------------------------- 分类 tab
	CategoryTabBox->ClearChildren();

	auto AddCategoryChip = [this](const FString& Label, EAssetCat Cat, int32 Index)
	{
		TSharedRef<SChoiceChip> Chip = SNew(SChoiceChip)
			.Label(FText::FromString(Label))
			.MinWidth(80.0f)
			.Selected_Lambda([this, Cat]()
			{
				return ActiveCat == Cat;
			})
			.OnClicked_Lambda([this, Cat]()
			{
				SetCategory(Cat);
				return FReply::Handled();
			});

		// 分类 chip 也进焦点序列，键盘能一路 Tab 到筛选
		TrackFocusable(Chip);

		CategoryTabBox->AddSlot()
			.AutoWidth()
			.Padding(FMargin(Index == 0 ? 0.0f : 8.0f, 0.0f, 0.0f, 0.0f))
			[
				Chip
			];
	};

	AddCategoryChip(TEXT("全部"), EAssetCat::Unknown, 0);

	const TArray<EAssetCat> Categories = GetCategoriesForCurrentFaction();
	for (int32 Index = 0; Index < Categories.Num(); ++Index)
	{
		AddCategoryChip(MenuData::CatNameZh(Categories[Index]), Categories[Index], Index + 1);
	}

	// ---------------------------------------------------------- 卡片网格
	GridBox->ClearChildren();

	const TArray<FAssetEntry> Filtered = GetFilteredAssets();

	if (Filtered.Num() == 0)
	{
		GridBox->AddSlot()
			[
				SNew(SBox)
				.WidthOverride(GCardWidth * 2.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("该分类下暂无资产")))
					.Font(Font(12, 100))
					.ColorAndOpacity(FSlateColor(TextDim))
				]
			];
	}
	else
	{
		for (const FAssetEntry& Entry : Filtered)
		{
			GridBox->AddSlot()
				[
					SNew(SBox)
					.WidthOverride(GCardWidth)
					[
						BuildAssetCard(Entry)
					]
				];
		}
	}

	// ---------------------------------------------------------- 合计
	if (TotalText.IsValid())
	{
		const int32 TotalCost = MenuData::SumCost(Filtered);
		const FString FactionName = MenuData::GetFactionInfo(ActiveFaction).Name;

		TotalText->SetText(FText::FromString(FString::Printf(
			TEXT("%s · %d 项资产 · 造价合计 %s"),
			*FactionName, Filtered.Num(), *MenuUI::FormatMoney(TotalCost))));
	}

	// 换筛选后内容高度变化，滚回顶部避免停在空白处
	if (GridScroll.IsValid())
	{
		GridScroll->ScrollToStart();
	}
}

TArray<FKeyHint> SCodexPage::GetHints() const
{
	TArray<FKeyHint> Hints;
	Hints.Add({ TEXT("←"), TEXT("→") });
	Hints.Add({ TEXT("Enter"), TEXT("切换") });
	Hints.Add({ TEXT("滚轮"), TEXT("滚动") });
	Hints.Add({ TEXT("Esc"), TEXT("返回") });
	return Hints;
}

FString SCodexPage::GetStatusText() const
{
	const int32 Count = GetFilteredAssets().Num();
	return FString::Printf(TEXT("%s · %d 项"), *MenuData::GetFactionInfo(ActiveFaction).Name, Count);
}
