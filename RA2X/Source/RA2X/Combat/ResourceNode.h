#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ResourceNode.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/** P1 最小经济资源类型 */
UENUM(BlueprintType)
enum class EResourceKind : uint8
{
	GoldOre,
	GemOre,
	OilField
};

/**
 * 地图上的矿产资源点：黄金矿脉 / 宝石矿脉 / 油田。
 * 不再提供占领后的被动收入；采矿车靠近后按秒开采，采空后消失。
 */
UCLASS()
class AResourceNode : public AActor
{
	GENERATED_BODY()

public:
	AResourceNode();

	virtual void BeginPlay() override;

	/** 生成后初始化类型与位置 */
	void InitNode(EResourceKind InKind, const FVector& InLocation);

	EResourceKind GetKind() const { return Kind; }
	FString GetDisplayName() const;

	/** 每台采矿车每秒能从这个矿点采出的资源量 */
	int32 GetIncomePerSecond() const;

	/** 采出指定数量，返回实际采到的数量；采空后返回 0 */
	int32 Harvest(int32 RequestedAmount);

	int32 GetRemainingAmount() const { return RemainingAmount; }
	int32 GetMaxAmount() const { return MaxAmount; }
	float GetRemainingFraction() const;
	bool IsDepleted() const { return RemainingAmount <= 0; }

	FLinearColor GetTypeColor() const;

protected:
	void ApplyVisual();

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	EResourceKind Kind = EResourceKind::GoldOre;

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	int32 MaxAmount = 0;

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	int32 RemainingAmount = 0;
};