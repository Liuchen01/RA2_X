#include "ResourceNode.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* CubeMeshPath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* BasicMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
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
	SetActorLocation(InLocation);
	ApplyVisual();
}

FString AResourceNode::GetDisplayName() const
{
	switch (Kind)
	{
	case EResourceKind::GemOre: return TEXT("宝石矿");
	case EResourceKind::OilField: return TEXT("油田");
	default: return TEXT("黄金矿");
	}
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

void AResourceNode::SetOwnerFaction(const FString& InFaction)
{
	OwnerFaction = InFaction;
	ApplyVisual();
}

bool AResourceNode::IsOwnedBy(const FString& FactionId) const
{
	return !FactionId.IsEmpty() && OwnerFaction == FactionId;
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
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubeMeshPath))
		{
			Mesh->SetStaticMesh(Cube);
		}
	}

	if (!Material)
	{
		if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, BasicMaterialPath))
		{
			Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Mesh->SetMaterial(0, Material);
		}
	}

	if (Material)
	{
		FLinearColor Color = GetTypeColor();
		if (OwnerFaction == TEXT("CN"))
		{
			Color = FLinearColor(0.92f, 0.63f, 0.20f);
		}
		else if (OwnerFaction == TEXT("US"))
		{
			Color = FLinearColor(0.25f, 0.50f, 0.85f);
		}
		else if (OwnerFaction == TEXT("RU"))
		{
			Color = FLinearColor(0.85f, 0.22f, 0.20f);
		}

		TArray<FMaterialParameterInfo> VectorParams;
		TArray<FGuid> VectorIds;
		Material->GetAllVectorParameterInfo(VectorParams, VectorIds);
		for (const FMaterialParameterInfo& Info : VectorParams)
		{
			Material->SetVectorParameterValue(Info.Name, Color);
		}
	}

	Mesh->SetRelativeScale3D(FVector(1.35f, 1.35f, 0.65f));
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 32.5f));
}