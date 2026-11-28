#include "SSavesPage.h"

#include "MainMenuPlayerController.h"
#include "MenuStyle.h"
#include "SMenuWidgets.h"
#include "Combat/PrototypeGameMode.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Kismet/GameplayStatics.h"

#include "Widgets/Layout/SBox.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** 槽位缩略图占位尺寸 */
	constexpr float GThumbWidth = 76.0f;
	constexpr float GThumbHeight = 46.0f;

	/**
	 * 缩略图底板。
	 * 用纯色画刷而不是 FSlateRoundedBoxBrush：后者带圆角时在本引擎版本上会整块
	 * 渲染成不透明白色。
	 */
	const FSlateColorBrush GThumbBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.035f));
}

void SSavesPage::Construct(const FArguments& InArgs)
{
	SMenuPageBase::Construct(SMenuPageBase::FArguments()
		.OwnerController(InArgs._OwnerController)
		.TitleZh(TEXT("存档"))
		.TitleEn(TEXT("SAVE / LOAD"))
		.Toast(InArgs._Toast));

	// 进页先读盘，保证看到的是文件里的真实状态
	ReloadSlots();
}

TSharedRef<SWidget> SSavesPage::BuildBody()
{
	using namespace MenuStyle;

	return SNew(SVerticalBox)

		// ---------------------------------------------------------- 模式 tab
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildModeTabs()
		]

		// ---------------------------------------------------------- 槽位列表
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
		[
			SAssignNew(SlotListBox, SVerticalBox)
		];
}

TSharedRef<SWidget> SSavesPage::BuildModeTabs()
{
	using namespace MenuStyle;

	TSharedRef<SChoiceChip> LoadChip = SNew(SChoiceChip)
		.Label(FText::FromString(TEXT("读取存档")))
		.MinWidth(120.0f)
		.Selected_Lambda([this]()
		{
			return !bSaveMode;
		})
		.OnClicked_Lambda([this]()
		{
			SetSaveMode(false);
			return FReply::Handled();
		});

	TSharedRef<SChoiceChip> SaveChip = SNew(SChoiceChip)
		.Label(FText::FromString(TEXT("保存进度")))
		.MinWidth(120.0f)
		.Selected_Lambda([this]()
		{
			return bSaveMode;
		})
		.OnClicked_Lambda([this]()
		{
			SetSaveMode(true);
			return FReply::Handled();
		});

	TrackFocusable(LoadChip);
	TrackFocusable(SaveChip);

	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			LoadChip
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
		[
			SaveChip
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(18.0f, 0.0f, 0.0f, 0.0f))
		[
			SAssignNew(StatusText, STextBlock)
			.Text(FText::GetEmpty())
			.Font(Font(10, 120))
			.ColorAndOpacity(FSlateColor(TextDim))
		]

		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		];
}

TSharedRef<SWidget> SSavesPage::BuildSlotRow(const FSaveSlotData& Slot)
{
	using namespace MenuStyle;

	const int32 SlotIndex = Slot.SlotIndex;
	const bool bOccupied = Slot.bOccupied;

	// 缩略图占位：有存档时显示金色边框的空底 + 编号，无存档时更暗
	TSharedRef<SWidget> Thumbnail =
		SNew(SBox)
		.WidthOverride(GThumbWidth)
		.HeightOverride(GThumbHeight)
		[
			SNew(SBorder)
			.BorderImage(&GThumbBrush)
			.Padding(FMargin(0.0f))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("%02d"), SlotIndex + 1)))
				.Font(Font(16, 60))
				.ColorAndOpacity(FSlateColor(bOccupied
					? Alpha(Accent, 0.85f)
					: Alpha(TextDim, 0.35f)))
			]
		];

	// 右侧信息：有存档显示战役名/阵营/时长/日期，空槽位显示占位文案
	TSharedRef<SWidget> Info = SNullWidget::NullWidget;

	if (bOccupied)
	{
		Info =
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Slot.CampaignName))
				.Font(Font(15, 100))
				.ColorAndOpacity(FSlateColor(TextBright))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot().AutoWidth()[ MenuUI::MakeStat(TEXT("阵营"), Slot.FactionLabel, Text) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(20.0f, 0.0f, 0.0f, 0.0f))[ MenuUI::MakeStat(TEXT("时长"), Slot.Duration, Text) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(20.0f, 0.0f, 0.0f, 0.0f))[ MenuUI::MakeStat(TEXT("日期"), Slot.Date, TextDim) ]
			];
	}
	else
	{
		const FString Hint = bSaveMode
			? TEXT("在此槽位写入新进度")
			: TEXT("切到「保存进度」可写入");

		Info =
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("空槽位 — 无存档数据")))
				.Font(Font(13, 100))
				.ColorAndOpacity(FSlateColor(Alpha(TextDim, 0.75f)))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Hint))
				.Font(Font(9, 120))
				.ColorAndOpacity(FSlateColor(Alpha(TextDim, 0.5f)))
			];
	}

	TSharedRef<SPanelButton> Row = SNew(SPanelButton)
		.Padding(FMargin(14.0f, 10.0f))
		.Selected_Lambda([this, SlotIndex]()
		{
			return SelectedSlot == SlotIndex;
		})
		.OnClicked_Lambda([this, SlotIndex]()
		{
			SetSelectedSlot(SlotIndex);
			return FReply::Handled();
		})
		[
			SNew(SHorizontalBox)

			// 左：槽位号 + 缩略图
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				Thumbnail
			]

			// 中：战役信息
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			.Padding(FMargin(16.0f, 0.0f, 0.0f, 0.0f))
			[
				Info
			]

			// 右：槽位号小字
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("SLOT %02d"), SlotIndex + 1)))
				.Font(Font(8, 200))
				.ColorAndOpacity(FSlateColor(Alpha(TextDim, bOccupied ? 0.75f : 0.4f)))
			]
		];

	TrackFocusable(Row);

	return Row;
}

TSharedRef<SWidget> SSavesPage::BuildBottomBar()
{
	using namespace MenuStyle;

	// 没选槽位时整块折叠，避免底部空一块
	ActionBar = SNew(SHorizontalBox).Visibility_Lambda([this]()
	{
		return SelectedSlot == INDEX_NONE ? EVisibility::Collapsed : EVisibility::Visible;
	});

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
		[
			ActionBar.ToSharedRef()
		];
}

void SSavesPage::SetSaveMode(bool bInSaveMode)
{
	bSaveMode = bInSaveMode;
	ReloadSlots();
}

void SSavesPage::SetSelectedSlot(int32 SlotIndex)
{
	SelectedSlot = SlotIndex;

	// 列表重建以刷新选中描边
	ReloadSlots();
}

void SSavesPage::ReloadSlots()
{
	Slots = MenuStore::LoadSaves();

	if (SlotListBox.IsValid())
	{
		SlotListBox->ClearChildren();

		for (const FSaveSlotData& Slot : Slots)
		{
			SlotListBox->AddSlot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
				[
					BuildSlotRow(Slot)
				];
		}
	}

	RefreshActionBar();
}

void SSavesPage::RefreshActionBar()
{
	using namespace MenuStyle;

	if (!ActionBar.IsValid())
	{
		return;
	}

	ActionBar->ClearChildren();

	if (SelectedSlot == INDEX_NONE)
	{
		return;
	}

	const FSaveSlotData* Slot = Slots.FindByPredicate([this](const FSaveSlotData& Item)
	{
		return Item.SlotIndex == SelectedSlot;
	});

	const bool bOccupied = Slot != nullptr && Slot->bOccupied;

	// 读取模式：读取（主）+ 删除（危险）
	// 保存模式：写入（主）+ 删除（危险，仅已有存档时）
	TSharedRef<SWidget> Primary = SNew(SFlatButton)
		.Label(FText::FromString(bSaveMode ? TEXT("写入此槽位") : TEXT("读取")))
		.Variant(EFlatButtonVariant::Primary)
		.MinWidth(120.0f)
		.OnClicked_Lambda([this]()
		{
			if (bSaveMode)
			{
				ExecuteSave();
			}
			else
			{
				ExecuteLoad();
			}
			return FReply::Handled();
		});

	TSharedRef<SWidget> DeleteButton = SNew(SFlatButton)
		.Label(FText::FromString(TEXT("删除")))
		.Variant(EFlatButtonVariant::Danger)
		.MinWidth(100.0f)
		.IsEnabled(bOccupied)
		.OnClicked_Lambda([this]()
		{
			ExecuteDelete();
			return FReply::Handled();
		});

	ActionBar->AddSlot()
		.AutoWidth()
		[
			Primary
		];

	ActionBar->AddSlot()
		.AutoWidth()
		.Padding(FMargin(10.0f, 0.0f, 0.0f, 0.0f))
		[
			DeleteButton
		];

	ActionBar->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(18.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("已选槽位 %02d"), SelectedSlot + 1)))
			.Font(Font(10, 120))
			.ColorAndOpacity(FSlateColor(TextDim))
		];

	ActionBar->AddSlot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		];
}

void SSavesPage::ExecuteLoad()
{
	const FSaveSlotData* Slot = Slots.FindByPredicate([this](const FSaveSlotData& Item)
	{
		return Item.SlotIndex == SelectedSlot;
	});

	if (!Slot || !Slot->bOccupied)
	{
		ShowToast(TEXT("空槽位 · 无存档数据"));
		return;
	}

	const FString StatePath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Saves"),
		FString::Printf(TEXT("match_%02d.json"), SelectedSlot + 1));
	// 只校验快照存在；JSON 本身由战斗关卡读取并解析，避免 URL 传大段文本。
	if (!FPaths::FileExists(StatePath))
	{
		ShowToast(FString::Printf(TEXT("读取「%s」· 该槽位没有战场快照"), *Slot->CampaignName));
		return;
	}

	const FString Options = FString::Printf(TEXT("?game=PrototypeCombat?LoadSlot=%d"), SelectedSlot);
	if (const AMainMenuPlayerController* PC = GetOwner())
	{
		UGameplayStatics::OpenLevel(PC, FName(TEXT("/Game/Maps/LVL_CombatPrototype")), true, Options);
	}
}

void SSavesPage::ExecuteSave()
{
	if (SelectedSlot == INDEX_NONE)
	{
		return;
	}

	// 用当前战役配置造一条存档，让「保存」写出真实数据
	FString FactionLabel = TEXT("中国");
	FString CampaignName = TEXT("自定义战役");

	if (const AMainMenuPlayerController* PC = GetOwner())
	{
		const FMenuCampaignConfig& Config = PC->GetCampaignConfig();
		FactionLabel = MenuData::GetFactionInfo(Config.PlayerFaction).Name;
		CampaignName = FString::Printf(TEXT("%s 战役"), *FactionLabel);
	}

	// 菜单内保存元数据；战斗内保存由 HUD 的“存档”按钮写入完整局面。
	if (MenuStore::WriteSaveSlot(SelectedSlot, CampaignName, FactionLabel, TEXT("00:00:00")))
	{
		ShowToast(FString::Printf(TEXT("已写入槽位 %02d"), SelectedSlot + 1));
	}
	else
	{
		ShowToast(TEXT("写入失败 · 检查 Saved 目录权限"));
	}

	ReloadSlots();
}

void SSavesPage::ExecuteDelete()
{
	if (SelectedSlot == INDEX_NONE)
	{
		return;
	}

	if (MenuStore::DeleteSaveSlot(SelectedSlot))
	{
		ShowToast(FString::Printf(TEXT("已删除槽位 %02d"), SelectedSlot + 1));
	}
	else
	{
		ShowToast(TEXT("删除失败"));
	}

	ReloadSlots();
}

bool SSavesPage::CanLoadSelected() const
{
	const FSaveSlotData* Slot = Slots.FindByPredicate([this](const FSaveSlotData& Item)
	{
		return Item.SlotIndex == SelectedSlot;
	});

	return Slot != nullptr && Slot->bOccupied;
}

bool SSavesPage::CanDeleteSelected() const
{
	return CanLoadSelected();
}

TArray<FKeyHint> SSavesPage::GetHints() const
{
	TArray<FKeyHint> Hints;
	Hints.Add({ TEXT("↑"), TEXT("↓") });
	Hints.Add({ TEXT("Enter"), TEXT("选择") });
	Hints.Add({ TEXT("Esc"), TEXT("返回") });
	return Hints;
}

FString SSavesPage::GetStatusText() const
{
	int32 Occupied = 0;
	for (const FSaveSlotData& Slot : Slots)
	{
		if (Slot.bOccupied)
		{
			++Occupied;
		}
	}

	return FString::Printf(TEXT("%s模式 · %d / %d 槽位已用"),
		bSaveMode ? TEXT("保存") : TEXT("读取"), Occupied, MenuStore::NumSaveSlots);
}
