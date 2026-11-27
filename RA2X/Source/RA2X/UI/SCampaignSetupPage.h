#pragma once

#include "CoreMinimal.h"
#include "SMenuPageBase.h"

/**
 * 页面 1：自定义战役配置。
 *
 * 三块内容自上而下：选己方阵营 → 初始化金额 → 选对战 AI 阵营，
 * 底部是「开始战役」主按钮与「阵营资产一览」次按钮。
 *
 * AI 阵营允许「随机」，且与己方同阵营的卡片会被置灰，防止 CN vs CN。
 * 所有选中态都用 TAttribute 绑定到 PlayerController 上的配置，改配置即改界面。
 */
class SCampaignSetupPage : public SMenuPageBase
{
public:
	SLATE_BEGIN_ARGS(SCampaignSetupPage)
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
	/** 己方阵营卡片行 */
	TSharedRef<SWidget> BuildPlayerFactionRow();

	/** AI 阵营卡片行，多一个「随机」 */
	TSharedRef<SWidget> BuildEnemyFactionRow();

	/** 初始化金额行 */
	TSharedRef<SWidget> BuildMoneyRow();

	/** 地图选择行；地图数据从 CombatMapData 追加 */
	TSharedRef<SWidget> BuildMapRow();

	/** 选己方阵营 */
	void SetPlayerFaction(const FString& FactionId);

	/** 选对战 AI 阵营 */
	void SetEnemyFaction(const FString& FactionId);

	/** 改开局资金 */
	void SetStartMoney(int32 Amount);

	/** 选地图 */
	void SetMapId(const FString& InMapId);

	/** 资金档位递进 */
	void StepMoney(int32 Direction);

	/** 摘要文本，如「中国 vs 俄罗斯 · 开局 10,000」 */
	FString BuildSummary() const;

	/** 己方阵营名 */
	FString PlayerFactionName() const;

	/** AI 阵营名（随机时展开成实际阵营） */
	FString EnemyFactionName() const;

	/** 把 RANDOM 解析成具体阵营，摘要展示与开局共用同一个结果 */
	FString ResolveEnemyFaction() const;

	/** 当前开局资金 */
	int32 CurrentMoney() const;
};
