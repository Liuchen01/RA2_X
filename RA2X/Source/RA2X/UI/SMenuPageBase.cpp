#include "SMenuPageBase.h"

#include "MainMenuPlayerController.h"
#include "MenuAudio.h"
#include "MenuStyle.h"
#include "SBattleBackground.h"
#include "SMenuToast.h"

#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SMenuPageBase::Construct(const FArguments& InArgs)
{
	using namespace MenuStyle;

	OwnerController = InArgs._OwnerController;
	Toast = InArgs._Toast;
	TitleZh = InArgs._TitleZh;
	TitleEn = InArgs._TitleEn;

	// ---------------------------------------------------------------- 左上返回
	TSharedRef<SWidget> BackButton =
		SNew(SFlatButton)
		.Label(FText::FromString(TEXT("← 返回")))
		.Variant(EFlatButtonVariant::Ghost)
		.Sound(EMenuUiSound::Back)
		.OnClicked_Lambda([this]()
		{
			NavigateBack();
			return FReply::Handled();
		});

	TrackFocusable(BackButton);

	// ---------------------------------------------------------------- 头部
	TSharedRef<SWidget> Header =
		SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Top)
		[
			BackButton
		]

		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Top)
		.HAlign(HAlign_Right)
		.Padding(FMargin(24.0f, 6.0f, 0.0f, 0.0f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("RA2X  ·  菜单系统")))
			.Font(Font(9, 260))
			.ColorAndOpacity(FSlateColor(Alpha(TextDim, 0.85f)))
		];

	// 标题放在返回按钮下方，和主菜单的大标题气质一致
	TSharedRef<SWidget> Title =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Left)
		.Padding(FMargin(0.0f, 22.0f, 0.0f, 0.0f))
		[
			MenuUI::MakePageTitle(TitleZh, TitleEn)
		];

	// ---------------------------------------------------------------- 组装
	ChildSlot
	[
		SNew(SOverlay)

		// 与主菜单同一层程序化背景，保证跨页视觉连续
		+ SOverlay::Slot()
		[
			SNew(SBattleBackground)
		]

		// 内容层
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
			.Padding(FMargin(60.0f, 26.0f, 60.0f, 20.0f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					Header
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					Title
				]

				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				.Padding(FMargin(0.0f, 20.0f, 0.0f, 0.0f))
				[
					BuildBody()
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					BuildBottomBar()
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
				[
					MenuUI::MakeHintBar(GetHints(), GetStatusAttribute())
				]
			]
		]

		// 提示条浮在最上，跨页共用同一个实例
		+ SOverlay::Slot()
		[
			Toast.IsValid() ? Toast.ToSharedRef() : StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
		]
	];
}

TSharedRef<SWidget> SMenuPageBase::BuildBottomBar()
{
	return SNullWidget::NullWidget;
}

TArray<FKeyHint> SMenuPageBase::GetHints() const
{
	TArray<FKeyHint> Hints;
	Hints.Add({ TEXT("↑"), TEXT("↓") });
	Hints.Add({ TEXT("Enter"), TEXT("确认") });
	Hints.Add({ TEXT("Esc"), TEXT("返回") });
	return Hints;
}

FString SMenuPageBase::GetStatusText() const
{
	return FString();
}

TAttribute<FText> SMenuPageBase::GetStatusAttribute() const
{
	// 默认每帧重新求值，子类覆写 GetStatusText 即可自动获得动态状态栏
	return TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateLambda([this]()
	{
		return FText::FromString(GetStatusText());
	}));
}

void SMenuPageBase::NavigateBack()
{
	if (AMainMenuPlayerController* PC = GetOwner())
	{
		PC->NavigateBack();
	}
}

void SMenuPageBase::TrackFocusable(const TSharedPtr<SWidget>& Widget)
{
	if (Widget.IsValid())
	{
		Focusables.Add(Widget);
	}
}

void SMenuPageBase::FocusInitial()
{
	if (!FSlateApplication::IsInitialized())
	{
		return;
	}

	// 优先给第一个子控件（返回按钮之后的实际操作项由子类决定顺序），
	// 子类没登记任何控件时退回页面自身，保证 Esc 仍能被路由到
	TSharedPtr<SWidget> Target = Focusables.Num() > 0 ? Focusables[0] : SharedThis(this);
	FSlateApplication::Get().SetUserFocus(0, Target, EFocusCause::SetDirectly);
}

void SMenuPageBase::ShowToast(const FString& Message)
{
	if (Toast.IsValid())
	{
		Toast->Show(Message);
	}
}

FReply SMenuPageBase::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	// 子页面里 Esc 一律回上一级；主菜单没有这个页面壳，所以不存在“主菜单误响应”的问题
	if (Key == EKeys::Escape)
	{
		MenuAudio::Play(EMenuUiSound::Back);
		NavigateBack();
		return FReply::Handled();
	}

	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}
