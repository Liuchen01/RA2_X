#include "UnitCombatStats.h"

#include "UI/MenuData.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	/**
	 * 一个「类别档位」的模板。
	 * 同一档位的所有单位共用 HP / 射程 / 间隔 / 速度，只有伤害按资产各自取。
	 */
	struct FCategoryPreset
	{
		int32 MaxHp = 100;
		float AttackRange = 0.0f;
		float FireInterval = 1.0f;
		float MoveSpeed = 400.0f;
		bool bCanAttack = false;
		bool bCanTargetAir = true;
		bool bCanTargetGround = true;
		FVector BodyScale = FVector(1.0f, 1.0f, 1.0f);
		float BodyZOffset = 0.0f;
	};

	/**
	 * 按 manifest 里的 role 字段决定档位。
	 * role 是中文的定位文案（"主战坦克"、"基础步兵"…），比 Cat 更细，
	 * 用它才能把「主战坦克」和「步战车」分开。
	 */
	FCategoryPreset PresetFromRole(const FString& Role, EAssetCat Cat)
	{
		FCategoryPreset Preset;

		// ---------------------------------------------------------------- 步兵
		// 体型按「50×50×100cm 的细高方块」给，比坦克小一圈，俯视下能一眼区分兵种
		if (Cat == EAssetCat::Infantry)
		{
			Preset.BodyScale = FVector(0.50f, 0.50f, 1.00f);
			Preset.BodyZOffset = 0.0f;
			Preset.MoveSpeed = 400.0f;
			Preset.bCanTargetAir = false;

			if (Role.Contains(TEXT("基础步兵")))
			{
				Preset.MaxHp = 100;
				Preset.AttackRange = 600.0f;
				Preset.FireInterval = 0.8f;
				Preset.bCanAttack = true;
			}
			else if (Role.Contains(TEXT("支援")))
			{
				// 工程师不参战：能走不能打
				Preset.MaxHp = 100;
				Preset.AttackRange = 0.0f;
				Preset.FireInterval = 0.0f;
				Preset.bCanAttack = false;
			}
			else if (Role.Contains(TEXT("特种兵")))
			{
				Preset.MaxHp = 250;
				Preset.AttackRange = 700.0f;
				Preset.FireInterval = 0.7f;
				Preset.MoveSpeed = 420.0f;
				Preset.BodyScale = FVector(0.55f, 0.55f, 1.05f);
				Preset.bCanAttack = true;
			}

			return Preset;
		}

		// ---------------------------------------------------------------- 载具
		// 载具体型按真实量级给：主战坦克 220×140×80cm。
		// 立方体原始边长 100cm，所以 BodyScale 就是「尺寸 / 100」。
		if (Cat == EAssetCat::Vehicle)
		{
			Preset.BodyScale = FVector(1.90f, 1.20f, 0.70f);	// 轻型坦克的兜底
			Preset.BodyZOffset = 0.0f;
			Preset.MoveSpeed = 350.0f;
			Preset.bCanTargetAir = false;

			if (Role.Contains(TEXT("主战坦克")))
			{
				Preset.MaxHp = 600;
				Preset.AttackRange = 900.0f;
				Preset.FireInterval = 1.0f;
				Preset.MoveSpeed = 350.0f;
				Preset.BodyScale = FVector(2.20f, 1.40f, 0.80f);	// 220×140×80
				Preset.bCanAttack = true;
			}
			else if (Role.Contains(TEXT("轻型坦克")))
			{
				Preset.MaxHp = 450;
				Preset.AttackRange = 850.0f;
				Preset.FireInterval = 0.9f;
				Preset.MoveSpeed = 420.0f;
				Preset.BodyScale = FVector(1.90f, 1.20f, 0.70f);	// 190×120×70
				Preset.bCanAttack = true;
			}
			else if (Role.Contains(TEXT("步战车")))
			{
				Preset.MaxHp = 400;
				Preset.AttackRange = 800.0f;
				Preset.FireInterval = 0.7f;
				Preset.MoveSpeed = 450.0f;
				Preset.BodyScale = FVector(1.80f, 1.10f, 0.75f);	// 180×110×75
				Preset.bCanAttack = true;
			}
			else if (Role.Contains(TEXT("防空")))
			{
				Preset.MaxHp = 380;
				Preset.AttackRange = 1200.0f;
				Preset.FireInterval = 0.5f;
				Preset.MoveSpeed = 430.0f;
				Preset.BodyScale = FVector(1.70f, 1.10f, 0.90f);	// 170×110×90，雷达天线更高
				Preset.bCanAttack = true;
				Preset.bCanTargetAir = true;
				Preset.bCanTargetGround = false;
			}
			else
			{
				// 采矿车之类：能跑不能打
				Preset.MaxHp = 300;
				Preset.AttackRange = 0.0f;
				Preset.FireInterval = 0.0f;
				Preset.BodyScale = FVector(1.60f, 1.10f, 0.65f);
				Preset.bCanAttack = false;
			}

			return Preset;
		}

		// ---------------------------------------------------------------- 空军
		if (Cat == EAssetCat::Air)
		{
			// 空军：原型不做飞行逻辑，但方块要看起来像「在天上」
			Preset.BodyScale = FVector(1.5f, 2.4f, 0.4f);
			Preset.BodyZOffset = 120.0f;
			Preset.MoveSpeed = 900.0f;

			if (Role.Contains(TEXT("制空")) || Role.Contains(TEXT("多用途")))
			{
				Preset.MaxHp = 500;
				Preset.AttackRange = 1000.0f;
				Preset.FireInterval = 1.0f;
				Preset.bCanAttack = true;
			}
			else if (Role.Contains(TEXT("无人机")) || Role.Contains(TEXT("侦察")))
			{
				Preset.MaxHp = 200;
				Preset.AttackRange = 1100.0f;
				Preset.FireInterval = 1.2f;
				Preset.MoveSpeed = 700.0f;
				Preset.bCanAttack = true;
			}
			else if (Role.Contains(TEXT("直升机")))
			{
				Preset.MaxHp = 400;
				Preset.AttackRange = 900.0f;
				Preset.FireInterval = 0.9f;
				Preset.MoveSpeed = 600.0f;
				Preset.bCanAttack = true;
			}
			else if (Role.Contains(TEXT("轰炸")))
			{
				Preset.MaxHp = 700;
				Preset.AttackRange = 800.0f;
				Preset.FireInterval = 2.0f;
				Preset.MoveSpeed = 800.0f;
				Preset.bCanAttack = true;
			}

			return Preset;
		}

		// ---------------------------------------------------------------- 建筑
		if (Cat == EAssetCat::Building)
		{
			Preset.bCanTargetAir = false;
			Preset.BodyScale = FVector(2.4f, 2.4f, 1.6f);
			Preset.BodyZOffset = 0.0f;
			Preset.MaxHp = 800;			// 下面会被 MenuData 的 Hp 覆盖
			Preset.AttackRange = 0.0f;
			Preset.FireInterval = 0.0f;
			Preset.MoveSpeed = 0.0f;
			Preset.bCanAttack = false;
			return Preset;
		}

		// ---------------------------------------------------------------- 防御
		if (Cat == EAssetCat::Defense)
		{
			Preset.BodyScale = FVector(1.2f, 1.2f, 1.2f);
			Preset.BodyZOffset = 0.0f;
			Preset.MaxHp = 600;			// 下面会被 MenuData 的 Hp 覆盖
			Preset.AttackRange = 900.0f;
			Preset.FireInterval = 1.2f;
			Preset.MoveSpeed = 0.0f;
			Preset.bCanAttack = true;

			if (Role.Contains(TEXT("对空")))
			{
				Preset.bCanTargetGround = false;
				Preset.AttackRange = 1200.0f;
				Preset.FireInterval = 0.8f;
			}
			else if (Role.Contains(TEXT("对地")))
			{
				Preset.bCanTargetAir = false;
			}
			return Preset;
		}

		// 特效等：不可战斗
		return Preset;
	}

	/**
	 * -mirrortest 开关：把 99 式的伤害临时提到和 T-90 一样（75）。
	 *
	 * 用途是验证「镜像对局的胜负确实只由伤害差决定」：
	 * 如果同伤害下变成平局，说明 75 vs 70 的差距就是唯一变量；
	 * 如果同伤害下仍有一方稳赢，说明代码里有先手 / Tick 顺序偏差，那是真 bug。
	 *
	 * 做成命令行开关而不是改源码，是为了可复现、不会忘记改回来。
	 */
	void ApplyDamageOverrides(TMap<FString, FUnitCombatStats>& Table)
	{
		if (!FParse::Param(FCommandLine::Get(), TEXT("mirrortest")))
		{
			return;
		}

		// 取 T-90 的伤害作为基准，让 99 式对齐
		const FUnitCombatStats* Reference = Table.Find(TEXT("RU_VEH_001"));
		if (!Reference)
		{
			return;
		}

		if (FUnitCombatStats* CnTank = Table.Find(TEXT("CN_VEH_001")))
		{
			UE_LOG(LogTemp, Log, TEXT("[镜像测试] CN_VEH_001 伤害 %d → %d（对齐 RU_VEH_001）"),
				CnTank->Damage, Reference->Damage);

			CnTank->Damage = Reference->Damage;
		}
	}

	/** 整表构建：只收录有战斗意义的条目（排除特效） */
	TMap<FString, FUnitCombatStats> BuildTable()	{
		TMap<FString, FUnitCombatStats> Table;

		for (const FAssetEntry& Entry : MenuData::GetAssets())
		{
			// 特效包不是单位，跳过
			if (Entry.Cat == EAssetCat::Effect)
			{
				continue;
			}

			const FCategoryPreset Preset = PresetFromRole(Entry.Role, Entry.Cat);

			FUnitCombatStats Stats;
			Stats.AssetCode = Entry.Code;
			Stats.MaxHp = Preset.MaxHp;
			Stats.Damage = (Entry.Dmg == INDEX_NONE) ? 0 : Entry.Dmg;
			Stats.AttackRange = Preset.AttackRange;
			Stats.FireInterval = Preset.FireInterval;
			Stats.MoveSpeed = Preset.MoveSpeed;
			Stats.bCanAttack = Preset.bCanAttack;
			Stats.bCanTargetAir = Preset.bCanTargetAir;
			Stats.bCanTargetGround = Preset.bCanTargetGround;
			Stats.BodyScale = Preset.BodyScale;
			Stats.BodyZOffset = Preset.BodyZOffset;

			Stats.bIsInfantry = Entry.Cat == EAssetCat::Infantry;
			Stats.bIsVehicle = Entry.Cat == EAssetCat::Vehicle;
			Stats.bIsAir = Entry.Cat == EAssetCat::Air;
			Stats.bIsBuilding = Entry.Cat == EAssetCat::Building;
			Stats.bIsDefense = Entry.Cat == EAssetCat::Defense;
			Stats.bIsHarvester = Entry.Code == TEXT("GEN_VEH_001");
			Stats.bIsEngineer = Entry.Role.Contains(TEXT("支援")) || Entry.Name.Contains(TEXT("工程师"));

			// 建筑与防御的 HP 用资产表里的真实值，别用占位值
			if (Entry.Hp != INDEX_NONE)
			{
				Stats.MaxHp = Entry.Hp;
			}

			// 制空机只打空军，轰炸机只打地面；其余空军可对空对地。
			if (Entry.Cat == EAssetCat::Air && Entry.Role.Contains(TEXT("制空")))
			{
				Stats.bCanTargetGround = false;
			}
			if (Entry.Cat == EAssetCat::Air && Entry.Role.Contains(TEXT("轰炸")))
			{
				Stats.bCanTargetAir = false;
			}

			// 有射程但没伤害的（城墙）算不能攻击
			if (Stats.Damage <= 0)
			{
				Stats.bCanAttack = false;
				Stats.AttackRange = 0.0f;
			}

			Table.Add(Entry.Code, Stats);
		}

		ApplyDamageOverrides(Table);

		return Table;
	}
}

const FUnitCombatStats* UnitCombatStats::Find(const FString& AssetCode)
{
	static const TMap<FString, FUnitCombatStats> Table = BuildTable();
	return Table.Find(AssetCode);
}

bool UnitCombatStats::IsCombatAsset(const FString& AssetCode)
{
	return Find(AssetCode) != nullptr;
}
