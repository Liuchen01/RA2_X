#pragma once

#include "CoreMinimal.h"

/**
 * 资产图鉴的数据模型。
 *
 * 数据源是 Content/Assets/Portraits/manifest.json，但打包后 Content 里的 json 不可读，
 * 所以这里把 63 条记录硬编码进来（Content/Assets/Portraits/README 里说明两者必须同步）。
 * 改资产只改 MenuData.cpp 的 BuildAssets()，页面代码不用动。
 */

/** 资产分类，与 manifest.json 的 cat 字段一一对应 */
enum class EAssetCat : uint8
{
	Infantry,	// INF
	Vehicle,	// VEH
	Air,		// AIR
	Building,	// BLD
	Defense,	// DEF
	Effect,		// FX
	Unknown
};

/** 一条资产记录。数值型字段用 INDEX_NONE 表示“该资产没有这个属性” */
struct FAssetEntry
{
	FString Code;
	FString Name;
	FString Role;
	FString File;

	EAssetCat Cat = EAssetCat::Unknown;

	/** CN / US / RU / GEN */
	FString FactionId;

	int32 Cost = INDEX_NONE;
	int32 Dmg = INDEX_NONE;
	int32 Hp = INDEX_NONE;
};

/** 阵营元信息。Color 是该阵营在界面上的代表色 */
struct FFactionInfo
{
	FString Id;
	FString Name;
	FString En;
	FString Motto;
	FLinearColor Color = FLinearColor::White;

	/** 该阵营的资产数量，构建时按实际条目统计 */
	int32 AssetCount = 0;
};

/** 自定义战役的当前配置，跨页面共享，存在 PlayerController 上 */
struct FMenuCampaignConfig
{
	/** 玩家阵营：CN / US / RU */
	FString PlayerFaction = TEXT("CN");

	/** AI 阵营：CN / US / RU / RANDOM */
	FString EnemyFaction = TEXT("RANDOM");

	/** 开局资金 */
	int32 StartMoney = 10000;

	/** 地图 ID；对应 CombatMapData::GetMaps()，无效值回退到第一张 */
	FString MapId = TEXT("Crossroads");
};

namespace MenuData
{
	/** 全部 63 条资产，顺序与 manifest.json 完全一致 */
	const TArray<FAssetEntry>& GetAssets();

	/** 三个可选阵营（中国 / 美国 / 俄罗斯） */
	const TArray<FFactionInfo>& GetFactions();

	/** 通用阵营（中立建筑 / 特效） */
	const FFactionInfo& GetGenericFaction();

	/** 按阵营 ID 取资产，Id 不合法时返回空数组 */
	TArray<FAssetEntry> GetAssetsOf(const FString& FactionId);

	/** 按阵营 ID 取阵营信息，GEN 走通用阵营 */
	const FFactionInfo& GetFactionInfo(const FString& FactionId);

	/** Id 是否是真实可选阵营（不含 GEN / RANDOM） */
	bool IsRealFaction(const FString& FactionId);

	/** 中文分类名：步兵 / 载具 / 空军 / 建筑 / 防御 / 特效 */
	const TCHAR* CatNameZh(EAssetCat Cat);

	/** 三字母缩写：INF / VEH / AIR / BLD / DEF / FX */
	const TCHAR* CatCode(EAssetCat Cat);

	/** 数值展示：INDEX_NONE → “—” */
	FString FormatValue(int32 Value);

	/** 造价总和，忽略 INDEX_NONE */
	int32 SumCost(const TArray<FAssetEntry>& Entries);
}
