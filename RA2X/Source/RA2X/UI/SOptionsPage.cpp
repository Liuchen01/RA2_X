#include "SOptionsPage.h"

#include "MainMenuPlayerController.h"
#include "MenuStyle.h"
#include "SMenuWidgets.h"

#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

void SOptionsPage::Construct(const FArguments& InArgs)
{
	SMenuPageBase::Construct(SMenuPageBase::FArguments()
		.OwnerController(InArgs._OwnerController)
		.TitleZh(TEXT("设置"))
		.TitleEn(TEXT("OPTIONS"))
		.Toast(InArgs._Toast));

	// 进页读一次盘，Pending 与 Baseline 都从这里起步
	Pending = MenuStore::LoadSettings();
	Baseline = Pending;
}

TSharedRef<SWidget> SOptionsPage::BuildBody()
{
	using namespace MenuStyle;

	// 四组内容较长，整体可滚动，1280×720 下也不会截断
	return SNew(SScrollBox)
		.Orientation(EOrientation::Orient_Vertical)
		.ScrollBarVisibility(EVisibility::Visible)
		.AllowOverscroll(EAllowOverscroll::No)
		.ScrollBarThickness(FVector2D(6.0f, 6.0f))
		.ConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible)

		+ SScrollBox::Slot()
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				BuildGraphicsGroup()
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 22.0f, 0.0f, 0.0f))
			[
				BuildAudioGroup()
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 22.0f, 0.0f, 0.0f))
			[
				BuildGameplayGroup()
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 22.0f, 0.0f, 12.0f))
			[
				BuildLanguageGroup()
			]
		];
}

TSharedRef<SWidget> SOptionsPage::BuildGraphicsGroup()
{
	// 分辨率：4 档
	TSharedRef<SWidget> Resolution = MakeSegment(
		{
			MenuStore::ResolutionLabel(0),
			MenuStore::ResolutionLabel(1),
			MenuStore::ResolutionLabel(2),
			MenuStore::ResolutionLabel(3)
		},
		[this]() { return Pending.ResolutionIndex; },
		[this](int32 Index) { Pending.ResolutionIndex = Index; },
		116.0f);

	// 画质：4 档
	TSharedRef<SWidget> Quality = MakeSegment(
		{
			MenuStore::QualityLabel(0),
			MenuStore::QualityLabel(1),
			MenuStore::QualityLabel(2),
			MenuStore::QualityLabel(3)
		},
		[this]() { return Pending.QualityLevel; },
		[this](int32 Index) { Pending.QualityLevel = Index; },
		64.0f);

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MenuUI::MakeSectionHeader(TEXT("画面"), TEXT("GRAPHICS"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT("分辨率"), Resolution)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT("画质档位"), Quality)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT("全屏"), MakeToggleRow(TEXT(""), 
				[this]() { return Pending.bFullscreen; },
				[this](bool bValue) { Pending.bFullscreen = bValue; }))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT("垂直同步"), MakeToggleRow(TEXT(""),
				[this]() { return Pending.bVSync; },
				[this](bool bValue) { Pending.bVSync = bValue; }))
		];
}

TSharedRef<SWidget> SOptionsPage::BuildAudioGroup()
{
	TSharedRef<SWidget> Master = MakeSliderRow(TEXT("主音量"),
		[this]() { return static_cast<float>(Pending.MasterVolume); },
		[this](float Value) { Pending.MasterVolume = FMath::RoundToInt(Value); },
		0.0f, 100.0f,
		[this]() { return FString::Printf(TEXT("%d"), Pending.MasterVolume); });

	TSharedRef<SWidget> Music = MakeSliderRow(TEXT("音乐"),
		[this]() { return static_cast<float>(Pending.MusicVolume); },
		[this](float Value) { Pending.MusicVolume = FMath::RoundToInt(Value); },
		0.0f, 100.0f,
		[this]() { return FString::Printf(TEXT("%d"), Pending.MusicVolume); });

	TSharedRef<SWidget> Sfx = MakeSliderRow(TEXT("音效"),
		[this]() { return static_cast<float>(Pending.SfxVolume); },
		[this](float Value) { Pending.SfxVolume = FMath::RoundToInt(Value); },
		0.0f, 100.0f,
		[this]() { return FString::Printf(TEXT("%d"), Pending.SfxVolume); });

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MenuUI::MakeSectionHeader(TEXT("音频"), TEXT("AUDIO"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT(""), Master)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT(""), Music)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT(""), Sfx)
		];
}

TSharedRef<SWidget> SOptionsPage::BuildGameplayGroup()
{
	TSharedRef<SWidget> CameraMove = MakeSliderRow(TEXT("镜头移动速度"),
		[this]() { return Pending.CameraMoveSpeed; },
		[this](float Value) { Pending.CameraMoveSpeed = Value; },
		0.5f, 2.0f,
		[this]() { return FString::Printf(TEXT("%.1f×"), Pending.CameraMoveSpeed); });

	TSharedRef<SWidget> CameraZoom = MakeSliderRow(TEXT("镜头缩放速度"),
		[this]() { return Pending.CameraZoomSpeed; },
		[this](float Value) { Pending.CameraZoomSpeed = Value; },
		0.5f, 2.0f,
		[this]() { return FString::Printf(TEXT("%.1f×"), Pending.CameraZoomSpeed); });

	TSharedRef<SWidget> UIScale = MakeSliderRow(TEXT("界面缩放"),
		[this]() { return Pending.UIScale; },
		[this](float Value) { Pending.UIScale = Value; },
		0.8f, 1.4f,
		[this]() { return FString::Printf(TEXT("%.2f"), Pending.UIScale); });

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MenuUI::MakeSectionHeader(TEXT("游戏"), TEXT("GAMEPLAY"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT(""), CameraMove)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT(""), CameraZoom)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT(""), UIScale)
		];
}

TSharedRef<SWidget> SOptionsPage::BuildLanguageGroup()
{
	TSharedRef<SWidget> Language = MakeSegment(
		{ TEXT("简体中文"), TEXT("English") },
		[this]() { return Pending.LanguageIndex; },
		[this](int32 Index) { Pending.LanguageIndex = Index; },
		110.0f);

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MenuUI::MakeSectionHeader(TEXT("语言"), TEXT("LANGUAGE"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
		[
			MakeRow(TEXT("界面语言"), Language)
		];
}

TSharedRef<SWidget> SOptionsPage::MakeRow(const FString& Label, const TSharedRef<SWidget>& Control)
{
	using namespace MenuStyle;

	// 标签为空时不占位，让控件自己靠左（音频/游戏组用满宽滑块）
	if (Label.IsEmpty())
	{
		return Control;
	}

	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(112.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(Font(11, 80))
				.ColorAndOpacity(FSlateColor(Text))
			]
		]

		+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				Control
			];
}

TSharedRef<SWidget> SOptionsPage::MakeSegment(const TArray<FString>& Options,
	TFunction<int32()> Getter, TFunction<void(int32)> Setter, float MinWidth)
{
	using namespace MenuStyle;

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);

	for (int32 Index = 0; Index < Options.Num(); ++Index)
	{
		// 用裸指针捕获 Index，避免整表拷贝；Getter/Setter 由本页持有，生命周期与页面一致
		const int32 CapturedIndex = Index;

		TSharedRef<SChoiceChip> Chip = SNew(SChoiceChip)
			.Label(FText::FromString(Options[Index]))
			.MinWidth(MinWidth)
			.Selected_Lambda([this, Getter, CapturedIndex]()
			{
				return Getter() == CapturedIndex;
			})
			.OnClicked_Lambda([this, Setter, CapturedIndex]()
			{
				Setter(CapturedIndex);
				RefreshDirtyState();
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

TSharedRef<SWidget> SOptionsPage::MakeSliderRow(const FString& Label,
	TFunction<float()> Getter, TFunction<void(float)> Setter,
	float Min, float Max, TFunction<FString()> Formatter)
{
	using namespace MenuStyle;

	TSharedRef<SMenuSlider> Slider = SNew(SMenuSlider)
		.MinValue(Min)
		.MaxValue(Max)
		.Value_Lambda([Getter]()
		{
			return Getter();
		})
		.OnValueChanged(FOnFloatValueChanged::CreateLambda([this, Setter](float Value)
		{
			Setter(Value);
			RefreshDirtyState();
		}));

	TrackFocusable(Slider);

	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(112.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(Font(11, 80))
				.ColorAndOpacity(FSlateColor(Text))
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(260.0f)
			[
				Slider
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(14.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(SBox)
			.WidthOverride(56.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([Formatter]()
				{
					return FText::FromString(Formatter());
				})
				.Font(Font(11, 40))
				.ColorAndOpacity(FSlateColor(Accent))
			]
		];
}

TSharedRef<SWidget> SOptionsPage::MakeToggleRow(const FString& Label,
	TFunction<bool()> Getter, TFunction<void(bool)> Setter)
{
	using namespace MenuStyle;

	// 用两个 chip 表达开/关，比引擎默认 checkbox 更贴整体视觉
	TSharedRef<SChoiceChip> OnChip = SNew(SChoiceChip)
		.Label(FText::FromString(TEXT("开启")))
		.MinWidth(64.0f)
		.Selected_Lambda([Getter]()
		{
			return Getter();
		})
		.OnClicked_Lambda([this, Setter]()
		{
			Setter(true);
			RefreshDirtyState();
			return FReply::Handled();
		});

	TSharedRef<SChoiceChip> OffChip = SNew(SChoiceChip)
		.Label(FText::FromString(TEXT("关闭")))
		.MinWidth(64.0f)
		.Selected_Lambda([Getter]()
		{
			return !Getter();
		})
		.OnClicked_Lambda([this, Setter]()
		{
			Setter(false);
			RefreshDirtyState();
			return FReply::Handled();
		});

	TrackFocusable(OnChip);
	TrackFocusable(OffChip);

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			OnChip
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
		[
			OffChip
		]

		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		];

	return Row;
}

TSharedRef<SWidget> SOptionsPage::BuildBottomBar()
{
	using namespace MenuStyle;

	TSharedRef<SWidget> ResetButton = SNew(SFlatButton)
		.Label(FText::FromString(TEXT("恢复默认")))
		.Variant(EFlatButtonVariant::Secondary)
		.MinWidth(120.0f)
		.OnClicked_Lambda([this]()
		{
			ResetDefaults();
			return FReply::Handled();
		});

	TSharedRef<SWidget> ApplyButton = SNew(SFlatButton)
		.Label(FText::FromString(TEXT("应用")))
		.Variant(EFlatButtonVariant::Primary)
		.MinWidth(120.0f)
		.OnClicked_Lambda([this]()
		{
			ApplyPending();
			return FReply::Handled();
		});

	TrackFocusable(ResetButton);
	TrackFocusable(ApplyButton);

	DirtyText = SNew(STextBlock)
		.Text(FText::GetEmpty())
		.Font(Font(10, 120))
		.ColorAndOpacity(FSlateColor(Accent));

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				ResetButton
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(10.0f, 0.0f, 0.0f, 0.0f))
			[
				ApplyButton
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(18.0f, 0.0f, 0.0f, 0.0f))
			[
				DirtyText.ToSharedRef()
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				SNullWidget::NullWidget
			]
		];
}

void SOptionsPage::ApplyPending()
{
	if (MenuStore::SaveSettings(Pending))
	{
		// 分辨率/全屏/垂直同步/画质/音量/界面缩放一次全部生效
		MenuStore::ApplySettings(Pending, true);

		Baseline = Pending;
		RefreshDirtyState();
		ShowToast(TEXT("设置已应用"));
	}
	else
	{
		ShowToast(TEXT("保存失败 · 检查 Saved/Config 目录"));
	}
}

void SOptionsPage::ResetDefaults()
{
	Pending = FMenuSettings::Defaults();
	RefreshDirtyState();
	ShowToast(TEXT("已恢复默认值 · 点应用生效"));
}

bool SOptionsPage::IsDirty() const
{
	return Pending.ResolutionIndex != Baseline.ResolutionIndex
		|| Pending.bFullscreen != Baseline.bFullscreen
		|| Pending.bVSync != Baseline.bVSync
		|| Pending.QualityLevel != Baseline.QualityLevel
		|| Pending.MasterVolume != Baseline.MasterVolume
		|| Pending.MusicVolume != Baseline.MusicVolume
		|| Pending.SfxVolume != Baseline.SfxVolume
		|| !FMath::IsNearlyEqual(Pending.CameraMoveSpeed, Baseline.CameraMoveSpeed)
		|| !FMath::IsNearlyEqual(Pending.CameraZoomSpeed, Baseline.CameraZoomSpeed)
		|| !FMath::IsNearlyEqual(Pending.UIScale, Baseline.UIScale)
		|| Pending.LanguageIndex != Baseline.LanguageIndex;
}

void SOptionsPage::RefreshDirtyState()
{
	if (DirtyText.IsValid())
	{
		DirtyText->SetText(FText::FromString(IsDirty() ? TEXT("有未应用的改动") : TEXT("")));
	}
}

TArray<FKeyHint> SOptionsPage::GetHints() const
{
	TArray<FKeyHint> Hints;
	Hints.Add({ TEXT("↑"), TEXT("↓") });
	Hints.Add({ TEXT("←"), TEXT("→") });
	Hints.Add({ TEXT("Enter"), TEXT("切换") });
	Hints.Add({ TEXT("Esc"), TEXT("返回") });
	return Hints;
}

FString SOptionsPage::GetStatusText() const
{
	return IsDirty() ? TEXT("有未应用的改动") : TEXT("设置已同步");
}
