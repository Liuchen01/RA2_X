#pragma once

#include "CoreMinimal.h"
#include "MenuStore.h"
#include "SMenuPageBase.h"

class STextBlock;

/**
 * 页面 4：设置（OPTIONS）。
 *
 * 四组：画面 / 音频 / 游戏 / 语言。
 * 所有改动先落在内存里的 Pending 副本，点「应用」才写盘并生效；
 * 点「恢复默认」把 Pending 重置成默认值（仍需应用才写盘）。
 */
class SOptionsPage : public SMenuPageBase
{
public:
	SLATE_BEGIN_ARGS(SOptionsPage)
		: _OwnerController()
		, _Toast()
	{
	}
		SLATE_ARGUMENT(TWeakObjectPtr<AMainMenuPlayerController>, OwnerController)
		SLATE_ARGUMENT(TSharedPtr<SMenuToast>, Toast)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

protected:
	virtual TSharedRef<SWidget> BuildBody() override;
	virtual TSharedRef<SWidget> BuildBottomBar() override;
	virtual TArray<FKeyHint> GetHints() const override;
	virtual FString GetStatusText() const override;

private:
	/** 一整组设置块 */
	TSharedRef<SWidget> BuildGraphicsGroup();
	TSharedRef<SWidget> BuildAudioGroup();
	TSharedRef<SWidget> BuildGameplayGroup();
	TSharedRef<SWidget> BuildLanguageGroup();

	/** 一行设置：左侧标签 + 右侧控件 */
	TSharedRef<SWidget> MakeRow(const FString& Label, const TSharedRef<SWidget>& Control);

	/** 分段按钮（用于分辨率 / 画质 / 语言） */
	TSharedRef<SWidget> MakeSegment(const TArray<FString>& Options, TFunction<int32()> Getter,
		TFunction<void(int32)> Setter, float MinWidth = 96.0f);

	/** 带数值的滑块行 */
	TSharedRef<SWidget> MakeSliderRow(const FString& Label, TFunction<float()> Getter,
		TFunction<void(float)> Setter, float Min, float Max, TFunction<FString()> Formatter);

	/** 开关行 */
	TSharedRef<SWidget> MakeToggleRow(const FString& Label, TFunction<bool()> Getter,
		TFunction<void(bool)> Setter);

	/** 应用：写盘 + 生效 */
	void ApplyPending();

	/** 恢复默认：只改内存，不写盘 */
	void ResetDefaults();

	/** 有没有未应用的改动 */
	bool IsDirty() const;

	/** 刷新「有未应用的改动」提示 */
	void RefreshDirtyState();

	/** 内存里的待应用设置 */
	FMenuSettings Pending;

	/** 上次应用/读盘的设置，用来判断是否有未保存改动 */
	FMenuSettings Baseline;

	/** 右上角状态文本 */
	TSharedPtr<STextBlock> DirtyText;
};
