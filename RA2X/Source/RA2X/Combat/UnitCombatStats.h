#pragma once

#include "CoreMinimal.h"
#include "UnitCombatStats.generated.h"

/**
 * 一个战斗单位的数值。
 *
 * 原型阶段只验证「单一伤害值」是否好玩，所以除了伤害之外全是占位值：
 * HP / 射程 / 射击间隔 / 移动速度都按「类别」给一档，不按单个资产微调。
 * 伤害与建筑的 HP 仍然从 MenuData 取，避免两处数字打架。
 */
USTRUCT()
struct FUnitCombatStats
{
	GENERATED_BODY()

	/** 对应 MenuData 的 Code，如 CN_VEH_001 */
	UPROPERTY()
	FString AssetCode;

	/** 最大生命值（原型占位值） */
	UPROPERTY()
	int32 MaxHp = 100;

	/** 单次伤害，取自 MenuData 的 dmg */
	UPROPERTY()
	int32 Damage = 0;

	/** 攻击射程，世界单位（cm） */
	UPROPERTY()
	float AttackRange = 0.0f;

	/** 射击间隔，秒 */
	UPROPERTY()
	float FireInterval = 1.0f;

	/** 移动速度，cm/s */
	UPROPERTY()
	float MoveSpeed = 400.0f;

	/** 能不能攻击（工程师、建筑不能） */
	UPROPERTY()
	bool bCanAttack = false;

	/** 是否可攻击空中目标 */
	UPROPERTY()
	bool bCanTargetAir = true;

	/** 是否可攻击地面目标 */
	UPROPERTY()
	bool bCanTargetGround = true;

	/** 单位体型缩放，用来把同一个 Cube 捏成坦克 / 步兵 / 建筑 */
	UPROPERTY()
	FVector BodyScale = FVector(1.0f, 1.0f, 1.0f);

	/** 体型在胶囊体里的 Z 偏移，让扁宽的坦克贴地而不是悬空 */
	UPROPERTY()
	float BodyZOffset = 0.0f;

	/** 分类标记：玩法逻辑只读这些布尔值，不依赖 UI 层的枚举类型 */
	UPROPERTY()
	bool bIsInfantry = false;
	UPROPERTY()
	bool bIsVehicle = false;
	UPROPERTY()
	bool bIsAir = false;
	UPROPERTY()
	bool bIsBuilding = false;
	UPROPERTY()
	bool bIsDefense = false;
	UPROPERTY()
	bool bIsHarvester = false;
	UPROPERTY()
	bool bIsEngineer = false;
};

/**
 * 数值表查询。
 *
 * 数据硬编码在 .cpp 里（与 MenuData 同样的理由：Content 下的非 uasset 文件打包后读不到）。
 * 表按「类别 + 定位」生成，不逐条硬写 63 行，避免抄错也便于以后统一调手感。
 */
namespace UnitCombatStats
{
	/**
	 * 按资产 Code 查数值。
	 * Code 不存在时返回 nullptr，调用方需要自己兜底。
	 */
	const FUnitCombatStats* Find(const FString& AssetCode);

	/** 该资产能不能当战斗单位用（特效类没有战斗数值） */
	bool IsCombatAsset(const FString& AssetCode);
}
