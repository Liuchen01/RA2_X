#pragma once

#include "CoreMinimal.h"
#include "StrategyUnit.h"
#include "UnitCombatStats.h"
#include "CombatUnit.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * 可战斗单位。
 *
 * 继承 AStrategyUnit（那个类是 abstract，这里不加 abstract 就能直接 SpawnActor）。
 * 复用它的移动 / 选中 / 交互能力，只补上 HP、攻击目标、开火计时和死亡。
 *
 * 视觉上只有一个 Cube 网格，按 Stats.BodyScale 捏成坦克 / 步兵 / 建筑，
 * 材质用动态实例按阵营染色 —— 目的是「一眼分清敌我」，不做美术。
 */
UCLASS()
class ACombatUnit : public AStrategyUnit
{
	GENERATED_BODY()

public:
	ACombatUnit();

	/**
	 * 按资产 Code 初始化：查数值表、填阵营、设体型与颜色。
	 * 返回是否初始化成功（Code 查不到表时为 false）。
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool InitFromAsset(const FString& InAssetCode, const FString& InFactionId);

	/** 当前生命值 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetCurrentHp() const { return CurrentHp; }

	/** 最大生命值 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetMaxHp() const { return Stats.MaxHp; }

	/** 血量比例 0..1 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetHealthFraction() const;

	/** 阵营 ID：CN / US / RU */
	UFUNCTION(BlueprintPure, Category = "Combat")
	const FString& GetFactionId() const { return FactionId; }

	/** 资产 Code，如 CN_VEH_001 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	const FString& GetAssetCode() const { return AssetCode; }

	/** 是否敌对。任一为空视为非敌对，避免空指针 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsEnemyOf(const ACombatUnit* Other) const;

	/** 能否攻击（工程师 / 建筑 / 城墙为 false） */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool CanAttack() const { return Stats.bCanAttack; }

	/** 攻击射程（cm）。不可攻击时为 0 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetCombatRange() const { return Stats.AttackRange; }

	/** 是否可攻击指定目标（空中 / 地面过滤） */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool CanAttackTarget(const ACombatUnit* Target) const;

	/** 设置攻击目标，会顺手停下当前移动 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetAttackTarget(ACombatUnit* Target);

	/** 清空攻击目标 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ClearAttackTarget();

	/** 当前目标是否有效且仍在射程内 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	ACombatUnit* GetAttackTarget() const { return AttackTarget.Get(); }

	/** 是否已死亡（正在被销毁） */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const { return bDead; }

	/** 玩法分类 */
	bool IsInfantry() const { return Stats.bIsInfantry; }
	bool IsVehicle() const { return Stats.bIsVehicle; }
	bool IsAir() const { return Stats.bIsAir; }
	bool IsBuilding() const { return Stats.bIsBuilding; }
	bool IsDefense() const { return Stats.bIsDefense; }
	bool IsWall() const { return Stats.bIsDefense && !Stats.bCanAttack && Stats.Damage <= 0; }
	bool IsHarvester() const { return Stats.bIsHarvester; }
	bool IsEngineer() const { return Stats.bIsEngineer; }
	bool CanMove() const { return Stats.MoveSpeed > 0.0f; }

	/** 建筑/防御的自动索敌开关 */
	void SetAutoAttackEnabled(bool bEnabled) { bAutoAttackEnabled = bEnabled; }

	/** 维修建筑：恢复 HP，返回实际恢复量 */
	int32 Repair(int32 Amount);

	/** 存档恢复：直接设置当前 HP */
	void SetCurrentHp(int32 InHp);

	/** 直接设置归属阵营（存档恢复 / 中立设施接管用） */
	void SetFactionId(const FString& InFactionId);

	/** 覆盖：扣血、死亡 */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

	/**
	 * 覆盖：不用 AI 寻路，改成直接朝目标点走。
	 * 原型关卡是 BeginPlay 里程序化搭的，没有烘焙好的 NavMesh，
	 * AStrategyUnit 默认的 AIController::MoveTo 会全部失败（单位一步不动）。
	 */
	virtual bool MoveToLocation(const FVector& Location, float AcceptanceRadius) override;

	/** 覆盖：直接停掉速度，不依赖寻路组件 */
	virtual void StopMoving() override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	/** 按阵营给 Mesh 上色 */
	void ApplyFactionColor();

	/** 按 Stats.BodyScale 捏体型 */
	void ApplyBodyShape();

	/** 死亡：先缩到 0 再销毁，给一点可感知的消失过程 */
	void Die();

	/** 攻击表现：从自身到目标画一条线 */
	void DrawAttackTrace(const FVector& TargetLocation) const;

	/** 身体网格 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** 动态材质实例，用于染色 */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;

	/**
	 * 数值。
	 * 不加 UPROPERTY：FUnitCombatStats 没有 BlueprintType，暴露给蓝图会被 UHT 拒绝；
	 * 原型里也不需要从蓝图改数值，纯 C++ 成员足够。
	 */
	FUnitCombatStats Stats;

	/** 当前 HP */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 CurrentHp = 0;

	/** 资产 Code */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	FString AssetCode;

	/** 阵营 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	FString FactionId;

	/** 攻击目标，弱引用避免拖住已销毁的目标 */
	TWeakObjectPtr<ACombatUnit> AttackTarget;

	/** 开火冷却剩余秒数 */
	float FireCooldown = 0.0f;

	/** 直接移动的目标点 */
	FVector MoveGoal = FVector::ZeroVector;

	/** 直接移动的到达判定半径 */
	float MoveAcceptanceRadius = 50.0f;

	/** 是否正在执行直接移动 */
	bool bDirectMoving = false;

	/** 死亡标记，防止一帧内重复触发 Die() */
	bool bDead = false;

	/** 死亡动画已播放的时间 */
	float DeathElapsed = 0.0f;

	/** 死亡收缩时长 */
	static constexpr float DeathDuration = 0.35f;

	/** 防御塔/建筑自动索敌 */
	bool bAutoAttackEnabled = true;

	/** 自动索敌间隔 */
	float AutoAcquireCooldown = 0.0f;

	/** 在射程内寻找最近敌人 */
	ACombatUnit* FindNearestEnemy(float MaxRange) const;
};
