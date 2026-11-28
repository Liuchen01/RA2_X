#include "ResourceNode.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* ResourceCubeMeshPath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* ResourceBasicMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
}

AResourceNode::AResourceNode()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ResourceMesh"));
	SetRootComponent(Mesh);

	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionObjectType(ECC_WorldDynamic);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Mesh->SetCastShadow(true);
}

void AResourceNode::BeginPlay()
{
	Super::BeginPlay();
	ApplyVisual();
}

void AResourceNode::InitNode(EResourceKind InKind, const FVector& InLocation)
{
	Kind = InKind;
	MaxAmount = Kind == EResourceKind::GemOre ? 5000 : (Kind == EResourceKind::OilField ? 3500 : 6500);
	RemainingAmount = MaxAmount;
	SetActorLocation(InLocation);
	ApplyVisual();
}

FString AResourceNode::GetDisplayName() const
{
	switch (Kind)
	{
	case EResourceKind::GemOre: return TEXT("宝石矿脉");
	case EResourceKind::OilField: return TEXT("油田");
	default: return TEXT("黄金矿脉");
	}
}

int32 AResourceNode::Harvest(int32 RequestedAmount)
{
	if (RequestedAmount <= 0 || RemainingAmount <= 0)
	{
		return 0;
	}

	const int32 Harvested = FMath::Min(RequestedAmount, RemainingAmount);
	RemainingAmount -= Harvested;
	ApplyVisual();
	return Harvested;
}

float AResourceNode::GetRemainingFraction() const
{
	return MaxAmount > 0 ? FMath::Clamp(static_cast<float>(RemainingAmount) / MaxAmount, 0.0f, 1.0f) : 0.0f;
}

int32 AResourceNode::GetIncomePerSecond() const
{
	switch (Kind)
	{
	case EResourceKind::GemOre: return 25;
	case EResourceKind::OilField: return 10;
	default: return 15;
	}
}

FLinearColor AResourceNode::GetTypeColor() const
{
	switch (Kind)
	{
	case EResourceKind::GemOre:
		return FLinearColor(0.25f, 0.82f, 0.92f);
	case EResourceKind::OilField:
		return FLinearColor(0.22f, 0.38f, 0.28f);
	default:
		return FLinearColor(0.96f, 0.70f, 0.18f);
	}
}

void AResourceNode::ApplyVisual()
{
	if (!Mesh)
	{
		return;
	}

	if (!Mesh->GetStaticMesh())
	{
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, ResourceCubeMeshPath))
		{
			Mesh->SetStaticMesh(Cube);
		}
	}

	if (!Material)
	{
		if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, ResourceBasicMaterialPath))
		{
			Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Mesh->SetMaterial(0, Material);
		}
	}

	if (Material)
	{
		FLinearColor Color = GetTypeColor();
		if (RemainingAmount <= 0)
		{
			Color = FLinearColor(0.16f, 0.16f, 0.16f);
		}
		else
		{
			Color *= FMath::Lerp(0.55f, 1.0f, GetRemainingFraction());
		}

		TArray<FMaterialParameterInfo> VectorParams;
		TArray<FGuid> VectorIds;
		Material->GetAllVectorParameterInfo(VectorParams, VectorIds);
		for (const FMaterialParameterInfo& Info : VectorParams)
		{
			Material->SetVectorParameterValue(Info.Name, Color);
		}
	}

	const float Scale = RemainingAmount > 0 ? FMath::Lerp(0.75f, 1.35f, GetRemainingFraction()) : 0.45f;
	Mesh->SetRelativeScale3D(FVector(Scale, Scale, Scale * 0.48f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f * Scale * 0.48f));
}
