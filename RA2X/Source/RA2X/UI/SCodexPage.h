#pragma once

#include "CoreMinimal.h"
#include "MenuData.h"
#include "SMenuPageBase.h"

class STextBlock;
class SScrollBox;
class SWrapBox;

/**
 * 页面 2：阵营资产一览（ASSET CODEX）。
 *
 * 四家阵营 tab（中 / 美 / 俄 / 通用）× 分类筛选，下面是可滚动的卡片网格。
 * 卡片立绘由 SPortraitPanel 负责：有 PNG 就显示 PNG，没有就画分类剪影。
 * 底部合计随筛选实时变化。
 */
class SCodexPage : public SMenuPageBase
{
public:
	SLATE_BEGIN_ARGS(SCodexPage)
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
	virtual TArray<FKeyHint> GetHints() const override;
	virtual FString GetStatusText() const override;

private:
	/** 阵营 tab 行 */
	TSharedRef<SWidget> BuildFactionTabs();

	/** 单张资产卡片 */
	TSharedRef<SWidget> BuildAssetCard(const FAssetEntry& Entry);

	/** 当前阵营下可选的分类（不含「全部」） */
	TArray<EAssetCat> GetCategoriesForCurrentFaction() const;

	/** 当前筛选出的资产 */
	TArray<FAssetEntry> GetFilteredAssets() const;

	/** 重建分类 tab 与卡片网格：切阵营 / 切分类 / 首次挂载时调用 */
	void RebuildGrid();

	/** 切阵营：同时重置为「全部」分类 */
	void SetFaction(const FString& FactionId);

	/** 切分类 */
	void SetCategory(EAssetCat Cat);

	/** 卡片网格 */
	TSharedPtr<SWrapBox> GridBox;

	/** 滚动容器，切筛选后滚回顶部 */
	TSharedPtr<SScrollBox> GridScroll;

	/** 分类 tab 容器，切阵营时重建内容 */
	TSharedPtr<SHorizontalBox> CategoryTabBox;

	/** 合计文本 */
	TSharedPtr<STextBlock> TotalText;

	/** 当前阵营 */
	FString ActiveFaction = TEXT("CN");

	/** 当前分类，Unknown 表示「全部」 */
	EAssetCat ActiveCat = EAssetCat::Unknown;
};
