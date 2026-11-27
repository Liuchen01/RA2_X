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
 * 可占领资源点：黄金矿 / 宝石矿 / 油田。
 * 工程师靠近后占领，归属方每秒获得对应收入。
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
	int32 GetIncomePerSecond() const;
	const FString& GetOwnerFaction() const { return OwnerFaction; }
	void SetOwnerFaction(const FString& InFaction);
	bool IsOwnedBy(const FString& FactionId) const;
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
	FString OwnerFaction;
};