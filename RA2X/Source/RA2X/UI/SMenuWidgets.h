#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Framework/SlateDelegates.h"
#include "MenuAudio.h"
#include "MenuData.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

class STextBlock;

/** 按钮视觉变体。二级页面所有按钮都走 SFlatButton，改样式只改这里 */
enum class EFlatButtonVariant : uint8
{
	/** 金色实底，页面里唯一的主操作 */
	Primary,

	/** 描边次按钮 */
	Secondary,

	/** 红色描边，删除/覆盖等破坏性操作 */
	Danger,

	/** 无底无边，只有文字，用于轻量操作 */
	Ghost
};

/**
 * 扁平按钮：自己画底与描边，文字居中。
 * 与 SMenuItem 的区别是它用于页面内的功能按钮，不是菜单行。
 */
class SFlatButton : public SButton
{
public:
	SLATE_BEGIN_ARGS(SFlatButton)
		: _Variant(EFlatButtonVariant::Secondary)
		, _MinWidth(0.0f)
		, _MinHeight(0.0f)
		, _Sound(EMenuUiSound::Click)
	{
	}
		SLATE_ARGUMENT(FText, Label)
		SLATE_ARGUMENT(EFlatButtonVariant, Variant)
		SLATE_ARGUMENT(float, MinWidth)
		SLATE_ARGUMENT(float, MinHeight)
		/** 点击音效类型；返回按钮传 Back，其余默认 Click */
		SLATE_ARGUMENT(EMenuUiSound, Sound)
		SLATE_EVENT(FOnClicked, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	bool IsLit() const;

	EFlatButtonVariant Variant = EFlatButtonVariant::Secondary;
	float MinWidth = 0.0f;
	float MinHeight = 0.0f;

	/** 按钮外观全透明，底与描边由 OnPaint 画 */
	FButtonStyle TransparentStyle;
};

/**
 * 可选中的标签片。用于阵营切换、分类筛选、设置里的分段选项。
 * 三态：未选中 / 选中 / 置灰不可用。
 */
class SChoiceChip : public SButton
{
public:
	SLATE_BEGIN_ARGS(SChoiceChip)
		: _Selected(false)
		, _MinWidth(0.0f)
	{
	}
		SLATE_ARGUMENT(FText, Label)
		SLATE_ATTRIBUTE(bool, Selected)
		SLATE_ARGUMENT(float, MinWidth)
		SLATE_EVENT(FOnClicked, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	TAttribute<bool> SelectedAttr;
	float MinWidth = 0.0f;
	FButtonStyle TransparentStyle;
};

/**
 * 资产立绘面板：优先显示 Content/Assets/Portraits 下的 PNG，
 * 文件缺失或解码失败时退化成按分类区分的几何剪影，绝不留空白方块。
 *
 * 图片画刷在 Construct 里创建并由成员保活（Slate 初始化之后才允许建动态画刷），
 * OnPaint 里只读不建。
 */
class SPortraitPanel : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPortraitPanel)
		: _AssetCat(EAssetCat::Unknown)
		, _AspectRatio(4.0f / 3.0f)
	{
	}
		/** 图片文件名（含扩展名），相对 Content/Assets/Portraits */
		SLATE_ARGUMENT(FString, ImageFile)

		/** 图片缺失时画哪种剪影 */
		SLATE_ARGUMENT(EAssetCat, AssetCat)

		/** 期望宽高比，用于居中裁切 */
		SLATE_ARGUMENT(float, AspectRatio)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** 是否成功加载到了图片 */
	bool HasImage() const { return Brush.IsValid(); }

private:
	/** 画几何剪影：步兵/载具/空军/建筑/防御/特效各一套 */
	void PaintSilhouette(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G,
		const FVector2f& Pos, const FVector2f& Size, const FLinearColor& Color, float Thickness) const;

	TSharedPtr<FSlateDynamicImageBrush> Brush;
	EAssetCat Cat = EAssetCat::Unknown;
	float AspectRatio = 4.0f / 3.0f;
};

/**
 * 阵营卡片：顶部一条代表色，下面是中文名 / 英文名 / 资产数。
 * 选中时金色描边 + 右上角金色角标；置灰时用于「不能与己方相同」的禁用项。
 */
class SFactionCard : public SButton
{
public:
	SLATE_BEGIN_ARGS(SFactionCard)
		: _AssetCount(0)
		, _CountLabel()
		, _CardColor(FLinearColor::White)
		, _Selected(false)
	{
	}
		SLATE_ARGUMENT(FText, Name)
		SLATE_ARGUMENT(FText, En)
		SLATE_ARGUMENT(int32, AssetCount)
		/** 覆盖资产数区域的整段文案；留空则显示「<AssetCount> 项资产」 */
		SLATE_ARGUMENT(FText, CountLabel)
		SLATE_ARGUMENT(FLinearColor, CardColor)
		SLATE_ATTRIBUTE(bool, Selected)
		SLATE_EVENT(FOnClicked, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	TAttribute<bool> SelectedAttr;
	FLinearColor CardColor = FLinearColor::White;
	FButtonStyle TransparentStyle;
};

/**
 * 通用可点击面板：自己画底与描边，内容由调用方塞进默认槽。
 * 用于存档槽位这种「一行一个信息块」的可选中区域。
 */
class SPanelButton : public SButton
{
public:
	SLATE_BEGIN_ARGS(SPanelButton)
		: _Selected(false)
		, _Padding(FMargin(16.0f, 12.0f))
		, _Radius(2.0f)
	{
	}
		SLATE_DEFAULT_SLOT(FArguments, Content)

		SLATE_ATTRIBUTE(bool, Selected)
		SLATE_ARGUMENT(FMargin, Padding)
		SLATE_ARGUMENT(float, Radius)
		SLATE_EVENT(FOnClicked, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	TAttribute<bool> SelectedAttr;
	FMargin Padding = FMargin(16.0f, 12.0f);
	float Radius = 2.0f;
	FButtonStyle TransparentStyle;
};

/**
 * 水平滑块：自绘轨道 + 金色已填充段 + 圆形手柄。
 *
 * 不用 SSlider 是因为它的默认样式是引擎灰白配色，和菜单视觉冲突；
 * 这里顺带把左右键调值的行为也自己拿住，避免与页面的焦点移动抢键。
 */
class SMenuSlider : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuSlider)
		: _MinValue(0.0f)
		, _MaxValue(100.0f)
		, _Value(0.0f)
	{
	}
		SLATE_ARGUMENT(float, MinValue)
		SLATE_ARGUMENT(float, MaxValue)
		SLATE_ATTRIBUTE(float, Value)
		SLATE_EVENT(FOnFloatValueChanged, OnValueChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	/** 由局部坐标反算数值并广播 */
	void CommitFromLocalX(const FGeometry& Geometry, float LocalX) const;
	void StepBy(float Delta) const;

	TAttribute<float> ValueAttr;
	FOnFloatValueChanged OnValueChanged;

	float MinValue = 0.0f;
	float MaxValue = 100.0f;

	/** 拖拽中：鼠标可能移出控件，靠捕获保证持续更新 */
	bool bDragging = false;
};

/** 一条键位提示，如 { "Esc", "返回" } */
struct FKeyHint
{
	FString Key;
	FString Label;
};

/**
 * 二级页面通用拼装工具。
 * 所有页面共用同一套标题/分隔线/键位条，保证视觉统一。
 */
namespace MenuUI
{
	/** 一小块键帽 */
	TSharedRef<SWidget> MakeKbd(const FString& Key);

	/** 1px 分隔线 */
	TSharedRef<SWidget> MakeDivider();

	/** 分组标题：中文 + 英文 + 右侧一条渐隐金线 */
	TSharedRef<SWidget> MakeSectionHeader(const FString& Zh, const FString& En);

	/** 页面大标题：中文大字 + 英文小字 + 一段金色短线 */
	TSharedRef<SWidget> MakePageTitle(const FString& Zh, const FString& En);

	/**
	 * 底部键位提示条。
	 * RightText 用 TAttribute：页面里的统计（已用槽位数、资产数）会随操作变化，
	 * 若在 Construct 里取一次值就会永远停在初始状态。
	 */
	TSharedRef<SWidget> MakeHintBar(const TArray<FKeyHint>& Hints, TAttribute<FText> RightText);

	/** 左右步进按钮（−/+），返回的控件由调用方决定怎么摆 */
	TSharedRef<SWidget> MakeStepButton(const FString& Glyph, FOnClicked OnClicked);

	/** 键值对文本：标签 + 值 */
	TSharedRef<SWidget> MakeStat(const FString& Label, const FString& Value,
		const FLinearColor& ValueColor);

	/** 把 1..N 的数字排成左对齐的等宽对齐文本（用于合计、编号） */
	FString FormatMoney(int32 Amount);
}
