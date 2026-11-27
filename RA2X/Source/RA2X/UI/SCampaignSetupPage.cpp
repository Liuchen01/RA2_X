#include "SCampaignSetupPage.h"

#include "CombatMapData.h"
#include "MainMenuPlayerController.h"
#include "MenuData.h"
#include "MenuStyle.h"
#include "SMenuWidgets.h"

#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** 资金预设档位 */
	const int32 GMoneyPresets[] = { 5000, 10000, 20000, 50000 };
	constexpr int32 NumMoneyPresets = UE_ARRAY_COUNT(GMoneyPresets);
}

void SCampaignSetupPage::Construct(const FArguments& InArgs)
{
	SMenuPageBase::Construct(SMenuPageBase::FArguments()
		.OwnerController(InArgs._OwnerController)
		.TitleZh(TEXT("自定义战役"))
		.TitleEn(TEXT("CUSTOM CAMPAIGN"))
		.Toast(InArgs._Toast));
}

TSharedRef<SWidget> SCampaignSetupPage::BuildBody()
{
	using namespace MenuStyle;

	return SNew(SVerticalBox)

		// ---------------------------------------------------------- 选择阵营
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MenuUI::MakeSectionHeader(TEXT("选择阵营"), TEXT("YOUR FACTION"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
		[
			BuildPlayerFactionRow()
		]

		// ---------------------------------------------------------- 选择地图
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 24.0f, 0.0f, 0.0f))
		[
			MenuUI::MakeSectionHeader(TEXT("选择地图"), TEXT("BATTLEFIELD"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
		[
			BuildMapRow()
		]

		// ---------------------------------------------------------- 初始化金额
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 24.0f, 0.0f, 0.0f))
		[
			MenuUI::MakeSectionHeader(TEXT("初始化金额"), TEXT("STARTING FUNDS"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
		[
			BuildMoneyRow()
		]

		// ---------------------------------------------------------- 对战 AI
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 26.0f, 0.0f, 0.0f))
		[
			MenuUI::MakeSectionHeader(TEXT("对战 AI 阵营"), TEXT("OPPONENT"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
		[
			BuildEnemyFactionRow()
		]

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNullWidget::NullWidget
		];
}

TSharedRef<SWidget> SCampaignSetupPage::BuildPlayerFactionRow()
{
	using namespace MenuStyle;

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);

	const TArray<FFactionInfo>& Factions = MenuData::GetFactions();

	for (int32 Index = 0; Index < Factions.Num(); ++Index)
	{
		const FFactionInfo Faction = Factions[Index];

		TSharedRef<SFactionCard> Card = SNew(SFactionCard)
			.Name(FText::FromString(Faction.Name))
			.En(FText::FromString(Faction.En))
			.AssetCount(Faction.AssetCount)
			.CardColor(Faction.Color)
			.Selected_Lambda([this, Id = Faction.Id]()
			{
				const AMainMenuPlayerController* PC = GetOwner();
				return PC != nullptr && PC->GetCampaignConfig().PlayerFaction == Id;
			})
			.OnClicked_Lambda([this, Id = Faction.Id]()
			{
				SetPlayerFaction(Id);
				return FReply::Handled();
			});

		TrackFocusable(Card);

		Row->AddSlot()
			.AutoWidth()
			.Padding(FMargin(Index == 0 ? 0.0f : 12.0f, 0.0f, 0.0f, 0.0f))
			[
				Card
			];
	}

	Row->AddSlot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		];

	return Row;
}

TSharedRef<SWidget> SCampaignSetupPage::BuildEnemyFactionRow()
{
	using namespace MenuStyle;

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);

	// 「随机」排在最前面，是此时最省心的默认项
	{
		TSharedRef<SFactionCard> RandomCard = SNew(SFactionCard)
			.Name(FText::FromString(TEXT("随机")))
			.En(FText::FromString(TEXT("RANDOM")))
			.AssetCount(0)
			.CountLabel(FText::FromString(TEXT("从其余两家中随机抽取")))
			.CardColor(Accent)
			.Selected_Lambda([this]()
			{
				const AMainMenuPlayerController* PC = GetOwner();
				return PC != nullptr && PC->GetCampaignConfig().EnemyFaction == TEXT("RANDOM");
			})
			.OnClicked_Lambda([this]()
			{
				SetEnemyFaction(TEXT("RANDOM"));
				return FReply::Handled();
			});

		TrackFocusable(RandomCard);

		Row->AddSlot()
			.AutoWidth()
			[
				RandomCard
			];
	}

	const TArray<FFactionInfo>& Factions = MenuData::GetFactions();

	for (const FFactionInfo& Faction : Factions)
	{
		TSharedRef<SFactionCard> Card = SNew(SFactionCard)
			.Name(FText::FromString(Faction.Name))
			.En(FText::FromString(Faction.En))
			.AssetCount(Faction.AssetCount)
			.CardColor(Faction.Color)
			.Selected_Lambda([this, Id = Faction.Id]()
			{
				const AMainMenuPlayerController* PC = GetOwner();
				return PC != nullptr && PC->GetCampaignConfig().EnemyFaction == Id;
			})
			.IsEnabled_Lambda([this, Id = Faction.Id]()
			{
				// 不能跟自己打
				const AMainMenuPlayerController* PC = GetOwner();
				return PC == nullptr || PC->GetCampaignConfig().PlayerFaction != Id;
			})
			.OnClicked_Lambda([this, Id = Faction.Id]()
			{
				SetEnemyFaction(Id);
				return FReply::Handled();
			});

		TrackFocusable(Card);

		Row->AddSlot()
			.AutoWidth()
			.Padding(FMargin(12.0f, 0.0f, 0.0f, 0.0f))
			[
				Card
			];
	}

	Row->AddSlot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		];

	return Row;
}

TSharedRef<SWidget> SCampaignSetupPage::BuildMoneyRow()
{
	using namespace MenuStyle;

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);

	// 左步进
	{
		TSharedRef<SWidget> Step = MenuUI::MakeStepButton(TEXT("−"), FOnClicked::CreateLambda([this]()
		{
			StepMoney(-1);
			return FReply::Handled();
		}));

		TrackFocusable(Step);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))[Step];
	}

	// 预设档位
	for (int32 Index = 0; Index < NumMoneyPresets; ++Index)
	{
		const int32 Amount = GMoneyPresets[Index];

		TSharedRef<SChoiceChip> Chip = SNew(SChoiceChip)
			.Label(FText::FromString(MenuUI::FormatMoney(Amount)))
			.MinWidth(88.0f)
			.Selected_Lambda([this, Amount]()
			{
				return CurrentMoney() == Amount;
			})
			.OnClicked_Lambda([this, Amount]()
			{
				SetStartMoney(Amount);
				return FReply::Handled();
			});

		TrackFocusable(Chip);

		Row->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(Index == 0 ? 0.0f : 8.0f, 0.0f, 0.0f, 0.0f))
			[
				Chip
			];
	}

	// 右步进
	{
		TSharedRef<SWidget> Step = MenuUI::MakeStepButton(TEXT("+"), FOnClicked::CreateLambda([this]()
		{
			StepMoney(1);
			return FReply::Handled();
		}));

		TrackFocusable(Step);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10.0f, 0.0f, 0.0f, 0.0f))[Step];
	}

	// 当前值
	Row->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(18.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(STextBlock)
			.Text_Lambda([this]()
			{
				return FText::FromString(MenuUI::FormatMoney(CurrentMoney()));
			})
			.Font(Font(20, 60))
			.ColorAndOpacity(FSlateColor(Accent))
		];

	Row->AddSlot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		];

	return Row;
}

TSharedRef<SWidget> SCampaignSetupPage::BuildMapRow()
{
	using namespace MenuStyle;

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	const TArray<FCombatMapInfo>& Maps = CombatMapData::GetMaps();

	for (int32 Index = 0; Index < Maps.Num(); ++Index)
	{
		const FCombatMapInfo Map = Maps[Index];
		TSharedRef<SChoiceChip> Chip = SNew(SChoiceChip)
			.Label(FText::FromString(Map.Name))
			.MinWidth(132.0f)
			.Selected_Lambda([this, Id = Map.Id]()
			{
				const AMainMenuPlayerController* PC = GetOwner();
				return PC != nullptr && PC->GetCampaignConfig().MapId == Id;
			})
			.OnClicked_Lambda([this, Id = Map.Id]()
			{
				SetMapId(Id);
				return FReply::Handled();
			});

		TrackFocusable(Chip);
		Row->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(Index == 0 ? 0.0f : 8.0f, 0.0f, 0.0f, 0.0f))
			[
				Chip
			];
	}

	Row->AddSlot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		.Padding(FMargin(16.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(STextBlock)
			.Text_Lambda([this]()
			{
				const AMainMenuPlayerController* PC = GetOwner();
				return FText::FromString(CombatMapData::GetMap(
					PC ? PC->GetCampaignConfig().MapId : FString()).Description);
			})
			.Font(Font(9, 80))
			.ColorAndOpacity(FSlateColor(TextDim))
		];

	return Row;
}

TSharedRef<SWidget> SCampaignSetupPage::BuildBottomBar()
{
	using namespace MenuStyle;

	// 摘要：配置一变就变
	TSharedRef<SWidget> Summary = SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("当前配置")))
			.Font(Font(9, 260))
			.ColorAndOpacity(FSlateColor(TextDim))
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(12.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(STextBlock)
			.Text_Lambda([this]()
			{
				return FText::FromString(BuildSummary());
			})
			.Font(Font(13, 80))
			.ColorAndOpacity(FSlateColor(TextBright))
		];

	TSharedRef<SWidget> StartButton = SNew(SFlatButton)
		.Label(FText::FromString(TEXT("开始战役")))
		.Variant(EFlatButtonVariant::Primary)
		.MinWidth(140.0f)
		.OnClicked_Lambda([this]()
		{
			if (AMainMenuPlayerController* PC = GetOwner())
			{
				PC->StartCampaignWithConfig();
			}
			return FReply::Handled();
		});

	TSharedRef<SWidget> CodexButton = SNew(SFlatButton)
		.Label(FText::FromString(TEXT("阵营资产一览")))
		.Variant(EFlatButtonVariant::Secondary)
		.MinWidth(140.0f)
		.OnClicked_Lambda([this]()
		{
			if (AMainMenuPlayerController* PC = GetOwner())
			{
				PC->NavigateTo(EMenuPage::Codex);
			}
			return FReply::Handled();
		});

	TrackFocusable(StartButton);
	TrackFocusable(CodexButton);

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
		[
			Summary
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 16.0f, 0.0f, 0.0f))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				StartButton
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(12.0f, 0.0f, 0.0f, 0.0f))
			[
				CodexButton
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				SNullWidget::NullWidget
			]
		];
}

TArray<FKeyHint> SCampaignSetupPage::GetHints() const
{
	TArray<FKeyHint> Hints;
	Hints.Add({ TEXT("←"), TEXT("→") });
	Hints.Add({ TEXT("Enter"), TEXT("确认") });
	Hints.Add({ TEXT("Esc"), TEXT("返回主菜单") });
	return Hints;
}

FString SCampaignSetupPage::GetStatusText() const
{
	// 左下角已经有完整的「己方 vs 对手 · 开局」摘要，这里只放一句不重复的引导
	return TEXT("↑↓←→ 调整配置");
}

void SCampaignSetupPage::SetPlayerFaction(const FString& FactionId)
{
	AMainMenuPlayerController* PC = GetOwner();
	if (!PC)
	{
		return;
	}

	FMenuCampaignConfig& Config = PC->GetCampaignConfig();
	Config.PlayerFaction = FactionId;

	// 己方换成 AI 当前指定的阵营时，AI 落回「随机」，避免出现 CN vs CN
	if (Config.EnemyFaction == FactionId)
	{
		Config.EnemyFaction = TEXT("RANDOM");
	}
}

void SCampaignSetupPage::SetEnemyFaction(const FString& FactionId)
{
	AMainMenuPlayerController* PC = GetOwner();
	if (!PC)
	{
		return;
	}

	FMenuCampaignConfig& Config = PC->GetCampaignConfig();

	// 置灰的卡片点不动，这里再兜一层
	if (FactionId != TEXT("RANDOM") && FactionId == Config.PlayerFaction)
	{
		ShowToast(TEXT("对战阵营不能与己方相同"));
		return;
	}

	Config.EnemyFaction = FactionId;
}

int32 SCampaignSetupPage::CurrentMoney() const
{
	const AMainMenuPlayerController* PC = GetOwner();
	return PC ? PC->GetCampaignConfig().StartMoney : 10000;
}

void SCampaignSetupPage::SetMapId(const FString& InMapId)
{
	if (AMainMenuPlayerController* PC = GetOwner())
	{
		PC->GetCampaignConfig().MapId = CombatMapData::GetMap(InMapId).Id;
	}
}

void SCampaignSetupPage::SetStartMoney(int32 Amount)
{
	AMainMenuPlayerController* PC = GetOwner();
	if (!PC)
	{
		return;
	}

	PC->GetCampaignConfig().StartMoney = FMath::Clamp(Amount, 1000, 100000);
}

void SCampaignSetupPage::StepMoney(int32 Direction)
{
	const int32 Current = CurrentMoney();

	// 先找相邻的预设档位，跨一档；已经越界时按 1000 步进
	int32 Next = Current + Direction * 1000;

	if (Direction > 0)
	{
		for (int32 Index = 0; Index < NumMoneyPresets; ++Index)
		{
			if (GMoneyPresets[Index] > Current)
			{
				Next = GMoneyPresets[Index];
				break;
			}
		}
	}
	else
	{
		for (int32 Index = NumMoneyPresets - 1; Index >= 0; --Index)
		{
			if (GMoneyPresets[Index] < Current)
			{
				Next = GMoneyPresets[Index];
				break;
			}
		}
	}

	SetStartMoney(Next);
}

FString SCampaignSetupPage::PlayerFactionName() const
{
	const AMainMenuPlayerController* PC = GetOwner();
	const FString Id = PC ? PC->GetCampaignConfig().PlayerFaction : TEXT("CN");
	return MenuData::GetFactionInfo(Id).Name;
}

FString SCampaignSetupPage::ResolveEnemyFaction() const
{
	const AMainMenuPlayerController* PC = GetOwner();
	if (!PC)
	{
		return TEXT("RU");
	}

	const FMenuCampaignConfig& Config = PC->GetCampaignConfig();

	if (Config.EnemyFaction != TEXT("RANDOM") && MenuData::IsRealFaction(Config.EnemyFaction))
	{
		return Config.EnemyFaction;
	}

	// 「随机」按当前时间戳挑一个不等于己方的阵营。
	// 摘要与开局用同一套推导，所以玩家在摘要里看到的就是实际对手。
	const TArray<FFactionInfo>& Factions = MenuData::GetFactions();

	TArray<FString> Candidates;
	for (const FFactionInfo& Faction : Factions)
	{
		if (Faction.Id != Config.PlayerFaction)
		{
			Candidates.Add(Faction.Id);
		}
	}

	if (Candidates.Num() == 0)
	{
		return Config.PlayerFaction;
	}

	const int64 Ticks = FDateTime::Now().GetTicks();
	const int32 Pick = static_cast<int32>(Ticks % static_cast<int64>(Candidates.Num()));
	return Candidates[Pick];
}

FString SCampaignSetupPage::EnemyFactionName() const
{
	const AMainMenuPlayerController* PC = GetOwner();
	if (!PC)
	{
		return TEXT("俄罗斯");
	}

	if (PC->GetCampaignConfig().EnemyFaction == TEXT("RANDOM"))
	{
		return FString::Printf(TEXT("随机 (%s)"), *MenuData::GetFactionInfo(ResolveEnemyFaction()).Name);
	}

	return MenuData::GetFactionInfo(PC->GetCampaignConfig().EnemyFaction).Name;
}

FString SCampaignSetupPage::BuildSummary() const
{
	const AMainMenuPlayerController* PC = GetOwner();
	const FString MapId = PC ? PC->GetCampaignConfig().MapId : FString();
	return FString::Printf(TEXT("%s  vs  %s   ·   %s   ·   开局 %s"),
		*PlayerFactionName(), *EnemyFactionName(), *CombatMapData::GetMap(MapId).Name,
		*MenuUI::FormatMoney(CurrentMoney()));
}
