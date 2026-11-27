#include "MenuData.h"

namespace
{
	/** 造一条有造价和伤害的战斗单位 */
	FAssetEntry MakeCombat(const TCHAR* Code, const TCHAR* Name, const TCHAR* Role,
		int32 Cost, int32 Dmg, EAssetCat Cat, const TCHAR* FactionId)
	{
		FAssetEntry Entry;
		Entry.Code = Code;
		Entry.Name = Name;
		Entry.Role = Role;
		Entry.Cost = Cost;
		Entry.Dmg = Dmg;
		Entry.Cat = Cat;
		Entry.FactionId = FactionId;
		Entry.File = FString(Code) + TEXT(".png");
		return Entry;
	}

	/** 造一条建筑：造价 + 血量，无伤害 */
	FAssetEntry MakeBuilding(const TCHAR* Code, const TCHAR* Name, const TCHAR* Role,
		int32 Cost, int32 Hp, EAssetCat Cat, const TCHAR* FactionId)
	{
		FAssetEntry Entry = MakeCombat(Code, Name, Role, Cost, INDEX_NONE, Cat, FactionId);
		Entry.Hp = Hp;
		return Entry;
	}

	/** 造一条防御建筑：造价 + 血量 + 伤害 */
	FAssetEntry MakeDefense(const TCHAR* Code, const TCHAR* Name, const TCHAR* Role,
		int32 Cost, int32 Hp, int32 Dmg, EAssetCat Cat, const TCHAR* FactionId)
	{
		FAssetEntry Entry = MakeBuilding(Code, Name, Role, Cost, Hp, Cat, FactionId);
		Entry.Dmg = Dmg;
		return Entry;
	}

	/** 造一条通用资产：manifest 里没有造价 */
	FAssetEntry MakeGeneric(const TCHAR* Code, const TCHAR* Name, const TCHAR* Role,
		EAssetCat Cat, const TCHAR* FactionId = TEXT("GEN"))
	{
		FAssetEntry Entry;
		Entry.Code = Code;
		Entry.Name = Name;
		Entry.Role = Role;
		Entry.Cat = Cat;
		Entry.FactionId = FactionId;
		Entry.File = FString(Code) + TEXT(".png");
		return Entry;
	}

	EAssetCat ParseCat(const TCHAR* Cat)
	{
		const FString Value(Cat);

		if (Value == TEXT("INF"))
		{
			return EAssetCat::Infantry;
		}
		if (Value == TEXT("VEH"))
		{
			return EAssetCat::Vehicle;
		}
		if (Value == TEXT("AIR"))
		{
			return EAssetCat::Air;
		}
		if (Value == TEXT("BLD"))
		{
			return EAssetCat::Building;
		}
		if (Value == TEXT("DEF"))
		{
			return EAssetCat::Defense;
		}
		if (Value == TEXT("FX"))
		{
			return EAssetCat::Effect;
		}

		return EAssetCat::Unknown;
	}

	/** 一次把三家阵营的 54 条资产写进来 */
	void AddFactionAssets(TArray<FAssetEntry>& Out, const TCHAR* FactionId)
	{
		const bool bCN = FString(FactionId) == TEXT("CN");
		const bool bUS = FString(FactionId) == TEXT("US");

		// ---------------------------------------------------------------- 步兵
		if (bCN)
		{
			Out.Add(MakeCombat(TEXT("CN_INF_001"), TEXT("解放军"), TEXT("基础步兵"), 100, 12, EAssetCat::Infantry, FactionId));
			Out.Add(MakeCombat(TEXT("CN_INF_002"), TEXT("工程师"), TEXT("支援"), 400, 0, EAssetCat::Infantry, FactionId));
			Out.Add(MakeCombat(TEXT("CN_INF_003"), TEXT("南国利剑"), TEXT("特种兵"), 1200, 55, EAssetCat::Infantry, FactionId));
		}
		else if (bUS)
		{
			Out.Add(MakeCombat(TEXT("US_INF_001"), TEXT("美国大兵"), TEXT("基础步兵"), 200, 15, EAssetCat::Infantry, FactionId));
			Out.Add(MakeCombat(TEXT("US_INF_002"), TEXT("工程师"), TEXT("支援"), 500, 0, EAssetCat::Infantry, FactionId));
			Out.Add(MakeCombat(TEXT("US_INF_003"), TEXT("海豹"), TEXT("特种兵"), 1000, 45, EAssetCat::Infantry, FactionId));
		}
		else
		{
			Out.Add(MakeCombat(TEXT("RU_INF_001"), TEXT("俄罗斯战士"), TEXT("基础步兵"), 100, 13, EAssetCat::Infantry, FactionId));
			Out.Add(MakeCombat(TEXT("RU_INF_002"), TEXT("工程师"), TEXT("支援"), 500, 0, EAssetCat::Infantry, FactionId));
			Out.Add(MakeCombat(TEXT("RU_INF_003"), TEXT("格鲁乌"), TEXT("特种兵"), 1100, 50, EAssetCat::Infantry, FactionId));
		}

		// ---------------------------------------------------------------- 载具
		if (bCN)
		{
			Out.Add(MakeCombat(TEXT("CN_VEH_001"), TEXT("99 式主战坦克"), TEXT("主战坦克"), 900, 70, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("CN_VEH_002"), TEXT("96 式轻型坦克"), TEXT("轻型坦克"), 700, 55, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("CN_VEH_003"), TEXT("ZBD-04 步战车"), TEXT("步战车"), 800, 45, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("CN_VEH_004"), TEXT("95 式自行高炮"), TEXT("特色防空车"), 800, 40, EAssetCat::Vehicle, FactionId));
		}
		else if (bUS)
		{
			Out.Add(MakeCombat(TEXT("US_VEH_001"), TEXT("M1A2 艾布拉姆斯"), TEXT("主战坦克"), 1000, 80, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("US_VEH_002"), TEXT("M10 布克"), TEXT("轻型坦克"), 750, 58, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("US_VEH_003"), TEXT("布雷德利"), TEXT("步战车"), 800, 45, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("US_VEH_004"), TEXT("LAV-AD 防空车"), TEXT("特色防空车"), 900, 42, EAssetCat::Vehicle, FactionId));
		}
		else
		{
			Out.Add(MakeCombat(TEXT("RU_VEH_001"), TEXT("T-90 主战坦克"), TEXT("主战坦克"), 950, 75, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("RU_VEH_002"), TEXT("T-72B3"), TEXT("轻型坦克"), 720, 56, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("RU_VEH_003"), TEXT("BMPT 终结者"), TEXT("步战车"), 1100, 55, EAssetCat::Vehicle, FactionId));
			Out.Add(MakeCombat(TEXT("RU_VEH_004"), TEXT("通古斯卡"), TEXT("特色防空车"), 900, 45, EAssetCat::Vehicle, FactionId));
		}

		// ---------------------------------------------------------------- 空军
		if (bCN)
		{
			Out.Add(MakeCombat(TEXT("CN_AIR_001"), TEXT("歼-20"), TEXT("制空战机"), 1400, 68, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("CN_AIR_002"), TEXT("翼龙无人机"), TEXT("侦察/打击"), 800, 35, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("CN_AIR_003"), TEXT("直-10"), TEXT("武装直升机"), 1100, 50, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("CN_AIR_004"), TEXT("轰-6"), TEXT("战略轰炸"), 2000, 100, EAssetCat::Air, FactionId));
		}
		else if (bUS)
		{
			Out.Add(MakeCombat(TEXT("US_AIR_001"), TEXT("F-22"), TEXT("制空战机"), 1400, 70, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("US_AIR_002"), TEXT("捕食者无人机"), TEXT("侦察/打击"), 900, 38, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("US_AIR_003"), TEXT("阿帕奇"), TEXT("武装直升机"), 1200, 52, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("US_AIR_004"), TEXT("B-2 幽灵"), TEXT("战略轰炸"), 2400, 110, EAssetCat::Air, FactionId));
		}
		else
		{
			Out.Add(MakeCombat(TEXT("RU_AIR_001"), TEXT("苏-57"), TEXT("多用途战机"), 1300, 65, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("RU_AIR_002"), TEXT("米-28 浩劫"), TEXT("武装直升机"), 1100, 55, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("RU_AIR_003"), TEXT("海雕无人机"), TEXT("侦察"), 700, 20, EAssetCat::Air, FactionId));
			Out.Add(MakeCombat(TEXT("RU_AIR_004"), TEXT("图-160"), TEXT("战略轰炸"), 2600, 120, EAssetCat::Air, FactionId));
		}

		// ---------------------------------------------------------------- 建筑
		if (bCN)
		{
			Out.Add(MakeBuilding(TEXT("CN_BLD_001"), TEXT("兵营"), TEXT("训练步兵"), 500, 800, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("CN_BLD_002"), TEXT("战车工厂"), TEXT("生产载具"), 2000, 1000, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("CN_BLD_003"), TEXT("机场"), TEXT("生产/停放空军"), 1500, 900, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("CN_BLD_004"), TEXT("预警雷达"), TEXT("开地图"), 1000, 800, EAssetCat::Building, FactionId));
		}
		else if (bUS)
		{
			Out.Add(MakeBuilding(TEXT("US_BLD_001"), TEXT("兵营"), TEXT("训练步兵"), 500, 800, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("US_BLD_002"), TEXT("战车工厂"), TEXT("生产载具"), 2000, 1000, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("US_BLD_003"), TEXT("空军基地"), TEXT("生产/停放空军"), 1800, 900, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("US_BLD_004"), TEXT("卫星地面站"), TEXT("开地图"), 1200, 800, EAssetCat::Building, FactionId));
		}
		else
		{
			Out.Add(MakeBuilding(TEXT("RU_BLD_001"), TEXT("兵营"), TEXT("训练步兵"), 500, 800, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("RU_BLD_002"), TEXT("战车工厂"), TEXT("生产载具"), 2000, 1100, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("RU_BLD_003"), TEXT("前线机场"), TEXT("生产/停放空军"), 1600, 950, EAssetCat::Building, FactionId));
			Out.Add(MakeBuilding(TEXT("RU_BLD_004"), TEXT("远程警戒雷达"), TEXT("开地图"), 1000, 800, EAssetCat::Building, FactionId));
		}

		// ---------------------------------------------------------------- 防御
		if (bCN)
		{
			Out.Add(MakeDefense(TEXT("CN_DEF_001"), TEXT("机枪堡"), TEXT("对地防御"), 400, 600, 20, EAssetCat::Defense, FactionId));
			Out.Add(MakeDefense(TEXT("CN_DEF_002"), TEXT("防空导弹阵地"), TEXT("对空防御"), 800, 600, 45, EAssetCat::Defense, FactionId));
			Out.Add(MakeDefense(TEXT("CN_DEF_003"), TEXT("城墙"), TEXT("阻挡"), 200, 500, 0, EAssetCat::Defense, FactionId));
		}
		else if (bUS)
		{
			Out.Add(MakeDefense(TEXT("US_DEF_001"), TEXT("机枪堡"), TEXT("对地防御"), 400, 550, 20, EAssetCat::Defense, FactionId));
			Out.Add(MakeDefense(TEXT("US_DEF_002"), TEXT("防空导弹阵地"), TEXT("对空防御"), 900, 600, 48, EAssetCat::Defense, FactionId));
			Out.Add(MakeDefense(TEXT("US_DEF_003"), TEXT("城墙"), TEXT("阻挡"), 200, 500, 0, EAssetCat::Defense, FactionId));
		}
		else
		{
			Out.Add(MakeDefense(TEXT("RU_DEF_001"), TEXT("机枪堡"), TEXT("对地防御"), 450, 650, 22, EAssetCat::Defense, FactionId));
			Out.Add(MakeDefense(TEXT("RU_DEF_002"), TEXT("防空导弹阵地"), TEXT("对空防御"), 1000, 650, 50, EAssetCat::Defense, FactionId));
			Out.Add(MakeDefense(TEXT("RU_DEF_003"), TEXT("城墙"), TEXT("阻挡"), 200, 550, 0, EAssetCat::Defense, FactionId));
		}
	}

	/** 通用 9 条：中立建筑、矿车、特效包，manifest 里没有造价数值 */
	void AddGenericAssets(TArray<FAssetEntry>& Out)
	{
		Out.Add(MakeGeneric(TEXT("GEN_BLD_001"), TEXT("建造中心"), TEXT("基地核心，可打包移动"), EAssetCat::Building));
		Out.Add(MakeGeneric(TEXT("GEN_BLD_002"), TEXT("矿石精炼厂"), TEXT("矿车卸货点"), EAssetCat::Building));
		Out.Add(MakeGeneric(TEXT("GEN_VEH_001"), TEXT("采矿车"), TEXT("通用经济单位"), EAssetCat::Vehicle));
		Out.Add(MakeGeneric(TEXT("GEN_BLD_005"), TEXT("火力发电厂"), TEXT("基础供电设施"), EAssetCat::Building));
		Out.Add(MakeGeneric(TEXT("GEN_BLD_006"), TEXT("核能发电厂"), TEXT("高级供电设施"), EAssetCat::Building));
		Out.Add(MakeGeneric(TEXT("GEN_BLD_004"), TEXT("桥梁控制站"), TEXT("可炸毁/修复的地图机制"), EAssetCat::Building));
		Out.Add(MakeGeneric(TEXT("GEN_NEU_001"), TEXT("民用建筑群"), TEXT("可驻守、可摧毁"), EAssetCat::Building));
		Out.Add(MakeGeneric(TEXT("GEN_NEU_002"), TEXT("油井"), TEXT("中立资源点"), EAssetCat::Building));
		Out.Add(MakeGeneric(TEXT("GEN_FX_001"), TEXT("通用爆炸特效包"), TEXT("3 档规模特效"), EAssetCat::Effect));
	}

	TArray<FAssetEntry> BuildAssets()
	{
		TArray<FAssetEntry> Result;
		Result.Reserve(63);

		AddFactionAssets(Result, TEXT("CN"));
		AddFactionAssets(Result, TEXT("US"));
		AddFactionAssets(Result, TEXT("RU"));
		AddGenericAssets(Result);

		return Result;
	}

	TArray<FFactionInfo> BuildFactions()
	{
		TArray<FFactionInfo> Result;
		Result.Reserve(3);

		FFactionInfo CN;
		CN.Id = TEXT("CN");
		CN.Name = TEXT("中国");
		CN.En = TEXT("CHINA");
		CN.Motto = TEXT("联合作战网络");
		CN.Color = FLinearColor(0.7843f, 0.2235f, 0.1686f, 1.0f);	// #C8392B
		Result.Add(CN);

		FFactionInfo US;
		US.Id = TEXT("US");
		US.Name = TEXT("美国");
		US.En = TEXT("USA");
		US.Motto = TEXT("战场数据链");
		US.Color = FLinearColor(0.2353f, 0.4353f, 0.7059f, 1.0f);	// #3C6FB4
		Result.Add(US);

		FFactionInfo RU;
		RU.Id = TEXT("RU");
		RU.Name = TEXT("俄罗斯");
		RU.En = TEXT("RUSSIA");
		RU.Motto = TEXT("超压火力");
		RU.Color = FLinearColor(0.5451f, 0.3529f, 0.6431f, 1.0f);	// #8B5AA4
		Result.Add(RU);

		// 资产数按实际条目统计，避免手写数字与清单不一致
		const TArray<FAssetEntry>& All = MenuData::GetAssets();
		for (FFactionInfo& Faction : Result)
		{
			int32 Count = 0;
			for (const FAssetEntry& Entry : All)
			{
				if (Entry.FactionId == Faction.Id)
				{
					++Count;
				}
			}
			Faction.AssetCount = Count;
		}

		return Result;
	}

	int32 CountOfFaction(const TCHAR* FactionId)
	{
		int32 Count = 0;
		for (const FAssetEntry& Entry : MenuData::GetAssets())
		{
			if (Entry.FactionId == FactionId)
			{
				++Count;
			}
		}
		return Count;
	}
}

const TArray<FAssetEntry>& MenuData::GetAssets()
{
	static const TArray<FAssetEntry> Assets = BuildAssets();
	return Assets;
}

const TArray<FFactionInfo>& MenuData::GetFactions()
{
	static const TArray<FFactionInfo> Factions = BuildFactions();
	return Factions;
}

const FFactionInfo& MenuData::GetGenericFaction()
{
	static const FFactionInfo Generic = []
	{
		FFactionInfo Info;
		Info.Id = TEXT("GEN");
		Info.Name = TEXT("通用");
		Info.En = TEXT("GENERIC");
		Info.Motto = TEXT("基地与中立设施");
		Info.Color = FLinearColor(0.5882f, 0.5647f, 0.5098f, 1.0f);	// #96918A
		Info.AssetCount = CountOfFaction(TEXT("GEN"));
		return Info;
	}();

	return Generic;
}

TArray<FAssetEntry> MenuData::GetAssetsOf(const FString& FactionId)
{
	TArray<FAssetEntry> Result;

	for (const FAssetEntry& Entry : GetAssets())
	{
		if (Entry.FactionId == FactionId)
		{
			Result.Add(Entry);
		}
	}

	return Result;
}

const FFactionInfo& MenuData::GetFactionInfo(const FString& FactionId)
{
	if (FactionId == TEXT("GEN"))
	{
		return GetGenericFaction();
	}

	for (const FFactionInfo& Faction : GetFactions())
	{
		if (Faction.Id == FactionId)
		{
			return Faction;
		}
	}

	// 找不到时退回第一个阵营，保证引用永远有效
	return GetFactions()[0];
}

bool MenuData::IsRealFaction(const FString& FactionId)
{
	return FactionId == TEXT("CN") || FactionId == TEXT("US") || FactionId == TEXT("RU");
}

const TCHAR* MenuData::CatNameZh(EAssetCat Cat)
{
	switch (Cat)
	{
	case EAssetCat::Infantry:	return TEXT("步兵");
	case EAssetCat::Vehicle:	return TEXT("载具");
	case EAssetCat::Air:		return TEXT("空军");
	case EAssetCat::Building:	return TEXT("建筑");
	case EAssetCat::Defense:	return TEXT("防御");
	case EAssetCat::Effect:		return TEXT("特效");
	default:					return TEXT("其他");
	}
}

const TCHAR* MenuData::CatCode(EAssetCat Cat)
{
	switch (Cat)
	{
	case EAssetCat::Infantry:	return TEXT("INF");
	case EAssetCat::Vehicle:	return TEXT("VEH");
	case EAssetCat::Air:		return TEXT("AIR");
	case EAssetCat::Building:	return TEXT("BLD");
	case EAssetCat::Defense:	return TEXT("DEF");
	case EAssetCat::Effect:		return TEXT("FX");
	default:					return TEXT("---");
	}
}

FString MenuData::FormatValue(int32 Value)
{
	return Value == INDEX_NONE ? FString(TEXT("—")) : FString::FromInt(Value);
}

int32 MenuData::SumCost(const TArray<FAssetEntry>& Entries)
{
	int32 Total = 0;

	for (const FAssetEntry& Entry : Entries)
	{
		if (Entry.Cost != INDEX_NONE)
		{
			Total += Entry.Cost;
		}
	}

	return Total;
}
