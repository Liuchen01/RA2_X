#include "PrototypeGameMode.h"

#include "CombatHUD.h"
#include "CombatMapData.h"
#include "CombatUnit.h"
#include "ResourceNode.h"
#include "MenuData.h"
#include "StrategyPlayerController.h"
#include "StrategyUnit.h"

#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Components/LightComponent.h"
#include "Components/LocalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "StrategyPawn.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** 蓝图类路径。用 _C 后缀取生成类 */
	const TCHAR* StrategyPawnBP = TEXT("/Game/Variant_Strategy/Blueprints/BP_StrategyPawn.BP_StrategyPawn_C");
	const TCHAR* StrategyPCBP = TEXT("/Game/Variant_Strategy/Blueprints/BP_StrategyPlayerController.BP_StrategyPlayerController_C");

	/** 引擎自带网格 */
	const TCHAR* CubeMeshPath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* BasicMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
}

APrototypeGameMode::APrototypeGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	// 复用模板的相机 Pawn 与控制器（EnhancedInput 的动作资产配在那个蓝图里，
	// 换成 C++ 基类会拿不到输入映射）
	if (UClass* PawnClass = LoadClass<APawn>(nullptr, StrategyPawnBP))
	{
		DefaultPawnClass = PawnClass;
	}

	if (UClass* PCClass = LoadClass<APlayerController>(nullptr, StrategyPCBP))
	{
		PlayerControllerClass = PCClass;
	}

	HUDClass = ACombatHUD::StaticClass();
}

void APrototypeGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (bSceneBuilt)
	{
		return;
	}

	bSceneBuilt = true;

	bCombatTestMode = FParse::Param(FCommandLine::Get(), TEXT("combattest"));
	ParseMatchConfig();
	FactionGold.Add(PlayerFaction, StartMoney);
	FactionGold.Add(EnemyFaction, StartMoney);
	BuildEnvironment();
	SpawnArmies();
	AutoSelectPlayerUnits();

	// -queuetest：无人值守验证三档步兵的排队建造时间。
	if (FParse::Param(FCommandLine::Get(), TEXT("queuetest")))
	{
		TryTrainInfantry(PlayerFaction, 0);
		TryTrainInfantry(PlayerFaction, 1);
		TryTrainInfantry(PlayerFaction, 2);
	}

	// BeginPlay 时 Pawn 还没被 Possess，SetupCamera 必须等一帧；
	// 用 Timer(0) 排到下一帧，比在 BeginPlay 里硬等可靠。
	if (UWorld* World = GetWorld())
	{
		FTimerHandle CameraTimer;
		World->GetTimerManager().SetTimer(CameraTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				SetupCamera();
			}), 0.05f, false);
	}

	ScheduleCombatScreenshot();
}

void APrototypeGameMode::ParseMatchConfig()
{
	PlayerFaction = UGameplayStatics::ParseOption(OptionsString, TEXT("PlayerFaction"));
	EnemyFaction = UGameplayStatics::ParseOption(OptionsString, TEXT("EnemyFaction"));
	MapId = CombatMapData::GetMap(UGameplayStatics::ParseOption(OptionsString, TEXT("MapId"))).Id;

	const FString MoneyText = UGameplayStatics::ParseOption(OptionsString, TEXT("StartMoney"));
	if (!MoneyText.IsEmpty())
	{
		StartMoney = FMath::Clamp(FCString::Atoi(*MoneyText), 1000, 100000);
	}

	if (!MenuData::IsRealFaction(PlayerFaction))
	{
		PlayerFaction = TEXT("CN");
	}

	if (!MenuData::IsRealFaction(EnemyFaction) || EnemyFaction == PlayerFaction)
	{
		EnemyFaction = (PlayerFaction == TEXT("CN")) ? TEXT("US") : TEXT("CN");
	}

	UE_LOG(LogTemp, Log, TEXT("[战斗配置] 玩家=%s 敌方=%s 地图=%s 开局资金=%d"),
		*PlayerFaction, *EnemyFaction, *MapId, StartMoney);
}

FString APrototypeGameMode::GetMapName() const
{
	return CombatMapData::GetMap(MapId).Name;
}

int32 APrototypeGameMode::GetFactionGold(const FString& FactionId) const
{
	const int32* Found = FactionGold.Find(FactionId);
	return Found ? *Found : 0;
}

int32 APrototypeGameMode::GetFactionIncome(const FString& FactionId) const
{
	int32 Income = 0;
	for (const TPair<ACombatUnit*, FHarvesterState>& Pair : HarvesterStates)
	{
		const ACombatUnit* Unit = Pair.Key;
		if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFactionId() != FactionId || !Pair.Value.Target.IsValid())
		{
			continue;
		}
		Income += Pair.Value.Target->GetIncomePerSecond();
	}
	return Income;
}

int32 APrototypeGameMode::GetRemainingResourceNodeCount() const
{
	int32 Count = 0;
	for (const TObjectPtr<AResourceNode>& NodePtr : ResourceNodes)
	{
		if (IsValid(NodePtr.Get()) && !NodePtr->IsDepleted())
		{
			++Count;
		}
	}
	return Count;
}

int32 APrototypeGameMode::GetMiningVehicleCount(const FString& FactionId) const
{
	int32 Count = 0;
	const TArray<TObjectPtr<ACombatUnit>>& Units = FactionId == PlayerFaction ? PlayerUnits : EnemyUnits;
	for (const TObjectPtr<ACombatUnit>& UnitPtr : Units)
	{
		if (IsValid(UnitPtr.Get()) && !UnitPtr->IsDead() && IsMiningVehicle(UnitPtr.Get()))
		{
			++Count;
		}
	}
	return Count;
}

FString APrototypeGameMode::GetBasicInfantryCode(const FString& FactionId)
{
	return GetInfantryCode(FactionId, 0);
}

FString APrototypeGameMode::GetInfantryCode(const FString& FactionId, int32 Tier)
{
	const FString Prefix = FactionId == TEXT("US") ? TEXT("US") : (FactionId == TEXT("RU") ? TEXT("RU") : TEXT("CN"));
	return FString::Printf(TEXT("%s_INF_%03d"), *Prefix, FMath::Clamp(Tier, 0, 2) + 1);
}

int32 APrototypeGameMode::GetInfantryCost(const FString& FactionId, int32 Tier) const
{
	const FString Code = GetInfantryCode(FactionId, Tier);
	for (const FAssetEntry& Entry : MenuData::GetAssets())
	{
		if (Entry.Code == Code)
		{
			return Entry.Cost;
		}
	}
	return 0;
}


int32 APrototypeGameMode::GetAssetCost(const FString& AssetCode)
{
	for (const FAssetEntry& Entry : MenuData::GetAssets())
	{
		if (Entry.Code == AssetCode)
		{
			return Entry.Cost == INDEX_NONE ? 0 : Entry.Cost;
		}
	}
	return 0;
}

int32 APrototypeGameMode::GetAssetHp(const FString& AssetCode)
{
	for (const FAssetEntry& Entry : MenuData::GetAssets())
	{
		if (Entry.Code == AssetCode)
		{
			return Entry.Hp == INDEX_NONE ? 0 : Entry.Hp;
		}
	}
	return 0;
}

FString APrototypeGameMode::GetAssetName(const FString& AssetCode)
{
	for (const FAssetEntry& Entry : MenuData::GetAssets())
	{
		if (Entry.Code == AssetCode)
		{
			return Entry.Name;
		}
	}
	return AssetCode;
}

FString APrototypeGameMode::GetAssetRole(const FString& AssetCode)
{
	for (const FAssetEntry& Entry : MenuData::GetAssets())
	{
		if (Entry.Code == AssetCode)
		{
			return Entry.Role;
		}
	}
	return FString();
}

FString APrototypeGameMode::GetRequiredBuildingFor(const FString& AssetCode)
{
	if (AssetCode.EndsWith(TEXT("_INF_001")) || AssetCode.EndsWith(TEXT("_INF_002"))
		|| AssetCode.EndsWith(TEXT("_INF_003")))
	{
		return TEXT("_BLD_001");
	}
	if (AssetCode.EndsWith(TEXT("_VEH_001")) || AssetCode.EndsWith(TEXT("_VEH_002"))
		|| AssetCode.EndsWith(TEXT("_VEH_003")) || AssetCode.EndsWith(TEXT("_VEH_004")))
	{
		return TEXT("_BLD_002");
	}
	if (AssetCode.EndsWith(TEXT("_AIR_001")) || AssetCode.EndsWith(TEXT("_AIR_002"))
		|| AssetCode.EndsWith(TEXT("_AIR_003")) || AssetCode.EndsWith(TEXT("_AIR_004")))
	{
		return TEXT("_BLD_003");
	}
	if (AssetCode == TEXT("GEN_VEH_001"))
	{
		return TEXT("GEN_BLD_002");
	}
	return FString();
}

int32 APrototypeGameMode::GetBuildingPowerOutput(const FString& AssetCode)
{
	if (AssetCode == TEXT("GEN_BLD_005")) return 100;
	if (AssetCode == TEXT("GEN_BLD_006")) return 300;
	if (AssetCode == TEXT("GEN_BLD_001")) return 50;
	return 0;
}

int32 APrototypeGameMode::GetBuildingPowerUse(const FString& AssetCode)
{
	if (AssetCode.EndsWith(TEXT("_BLD_001"))) return 20;
	if (AssetCode.EndsWith(TEXT("_BLD_002"))) return 50;
	if (AssetCode.EndsWith(TEXT("_BLD_003"))) return 40;
	if (AssetCode.EndsWith(TEXT("_BLD_004"))) return 30;
	if (AssetCode == TEXT("GEN_BLD_002")) return 30;
	if (AssetCode.EndsWith(TEXT("_DEF_002"))) return 25;
	return 0;
}

int32 APrototypeGameMode::GetUnitPopulation(const FString& AssetCode)
{
	if (AssetCode.EndsWith(TEXT("_INF_001")) || AssetCode.EndsWith(TEXT("_INF_002"))) return 1;
	if (AssetCode.EndsWith(TEXT("_INF_003"))) return 2;
	if (AssetCode.EndsWith(TEXT("_VEH_001")) || AssetCode.EndsWith(TEXT("_VEH_002"))
		|| AssetCode.EndsWith(TEXT("_VEH_003")) || AssetCode.EndsWith(TEXT("_VEH_004"))) return 3;
	if (AssetCode.EndsWith(TEXT("_AIR_001")) || AssetCode.EndsWith(TEXT("_AIR_002"))
		|| AssetCode.EndsWith(TEXT("_AIR_003")) || AssetCode.EndsWith(TEXT("_AIR_004"))) return 4;
	if (AssetCode == TEXT("GEN_VEH_001")) return 2;
	return 0;
}

float APrototypeGameMode::GetInfantryTrainDuration(int32 Tier)
{
	static const float Durations[] = { 1.0f, 2.0f, 5.0f };
	return Durations[FMath::Clamp(Tier, 0, 2)];
}

bool APrototypeGameMode::TryTrainInfantry(const FString& FactionId, int32 Tier)
{
	const int32 Cost = GetInfantryCost(FactionId, Tier);
	int32* Gold = FactionGold.Find(FactionId);
	if (!Gold || Cost <= 0 || *Gold < Cost)
	{
		return false;
	}

	TArray<FQueuedInfantryProduction>& Queue = ProductionQueues.FindOrAdd(FactionId);
	const TArray<TObjectPtr<ACombatUnit>>& Units = (FactionId == PlayerFaction) ? PlayerUnits : EnemyUnits;
	if (Units.Num() + Queue.Num() >= 12)
	{
		return false;
	}

	*Gold -= Cost;

	FQueuedInfantryProduction Task;
	Task.Tier = FMath::Clamp(Tier, 0, 2);
	Task.TotalSeconds = GetInfantryTrainDuration(Tier);
	Task.RemainingSeconds = Task.TotalSeconds;
	Queue.Add(Task);

	UE_LOG(LogTemp, Log, TEXT("[经济] %s 入队 %s，%.1fs，花费 %d，余额 %d，队列 %d"),
		*FactionId, *GetInfantryCode(FactionId, Tier), Task.TotalSeconds, Cost, *Gold, Queue.Num());
	return true;
}

int32 APrototypeGameMode::GetFactionQueueCount(const FString& FactionId) const
{
	const TArray<FQueuedInfantryProduction>* Queue = ProductionQueues.Find(FactionId);
	return Queue ? Queue->Num() : 0;
}

float APrototypeGameMode::GetFactionQueueRemaining(const FString& FactionId) const
{
	const TArray<FQueuedInfantryProduction>* Queue = ProductionQueues.Find(FactionId);
	return (Queue && Queue->Num() > 0) ? (*Queue)[0].RemainingSeconds : 0.0f;
}

int32 APrototypeGameMode::GetFactionQueueTier(const FString& FactionId) const
{
	const TArray<FQueuedInfantryProduction>* Queue = ProductionQueues.Find(FactionId);
	return (Queue && Queue->Num() > 0) ? (*Queue)[0].Tier : INDEX_NONE;
}

void APrototypeGameMode::TryTrainPlayerInfantry(int32 Tier)
{
	if (bMatchOver || (GetWorld() && GetWorld()->IsPaused()))
	{
		return;
	}

	const int32 Cost = GetInfantryCost(PlayerFaction, Tier);
	const int32 Gold = GetFactionGold(PlayerFaction);
	bLastPlayerTrainSucceeded = false;

	if (PlayerUnits.Num() + GetFactionQueueCount(PlayerFaction) >= 12)
	{
		LastPlayerTrainMessage = TEXT("人口/队列已满（12）");
		return;
	}

	if (Gold < Cost)
	{
		LastPlayerTrainMessage = FString::Printf(TEXT("黄金不足：需要 %d"), Cost);
		return;
	}

	bLastPlayerTrainSucceeded = TryTrainInfantry(PlayerFaction, Tier);
	LastPlayerTrainMessage = bLastPlayerTrainSucceeded
		? FString::Printf(TEXT("入队 %s · %.1fs · -%d"),
			*GetInfantryCode(PlayerFaction, Tier), GetInfantryTrainDuration(Tier), Cost)
		: TEXT("训练失败");
}

void APrototypeGameMode::RebuildBuildOptions()
{
	PlayerBuildOptions.Reset();
	PlayerBuildingOptions.Reset();

	const TArray<FAssetEntry>& Assets = MenuData::GetAssets();
	for (const FAssetEntry& Entry : Assets)
	{
		const bool bFactionAsset = Entry.FactionId == PlayerFaction;
		const bool bGenericVehicle = Entry.Code == TEXT("GEN_VEH_001");
		if (!bFactionAsset && !bGenericVehicle)
		{
			continue;
		}

		const FString Required = GetRequiredBuildingFor(Entry.Code);
		if (!Required.IsEmpty() && !HasCompletedBuilding(PlayerFaction, Required)
			&& !HasBuildingRole(PlayerFaction, Required))
		{
			continue;
		}

		FBuildOption Option;
		Option.AssetCode = Entry.Code;
		Option.Name = Entry.Name;
		Option.Cost = Entry.Cost == INDEX_NONE ? 0 : Entry.Cost;
		Option.RequiredBuilding = Required;

		if (Entry.Cat == EAssetCat::Infantry)
		{
			Option.BuildSeconds = 1.0f + (Entry.Code.EndsWith(TEXT("_003")) ? 4.0f : (Entry.Code.EndsWith(TEXT("_002")) ? 1.0f : 0.0f));
			PlayerBuildOptions.Add(Option);
		}
		else if (Entry.Cat == EAssetCat::Vehicle || Entry.Cat == EAssetCat::Air)
		{
			Option.BuildSeconds = Entry.Cat == EAssetCat::Air ? 8.0f : 4.0f;
			PlayerBuildOptions.Add(Option);
		}
		else if (Entry.Cat == EAssetCat::Building || Entry.Cat == EAssetCat::Defense)
		{
			Option.BuildSeconds = Entry.Cat == EAssetCat::Defense ? 5.0f : 7.0f;
			PlayerBuildingOptions.Add(Option);
		}
	}
}

bool APrototypeGameMode::HasCompletedBuilding(const FString& FactionId, const FString& AssetCode) const
{
	if (AssetCode.IsEmpty())
	{
		return true;
	}

	const bool bRoleQuery = AssetCode.StartsWith(TEXT("_"));
	for (const FBuildingRecord& Record : Buildings)
	{
		const ACombatUnit* Building = Record.Actor.Get();
		if (!Record.bComplete || !IsValid(Building) || Building->IsDead() || Building->GetFactionId() != FactionId)
		{
			continue;
		}
		if (bRoleQuery ? Record.AssetCode.EndsWith(AssetCode) : Record.AssetCode == AssetCode)
		{
			return true;
		}
	}
	return false;
}

bool APrototypeGameMode::HasBuildingRole(const FString& FactionId, const FString& RoleKeyword) const
{
	for (const FBuildingRecord& Record : Buildings)
	{
		const ACombatUnit* Building = Record.Actor.Get();
		if (Record.bComplete && IsValid(Building) && !Building->IsDead()
			&& Building->GetFactionId() == FactionId
			&& (Record.AssetCode == RoleKeyword || Record.AssetCode.EndsWith(RoleKeyword)))
		{
			return true;
		}
	}
	return false;
}

int32 APrototypeGameMode::GetPlayerPowerCapacity() const
{
	int32 Capacity = 0;
	for (const FBuildingRecord& Record : Buildings)
	{
		const ACombatUnit* Building = Record.Actor.Get();
		if (Record.bComplete && IsValid(Building) && !Building->IsDead()
			&& Building->GetFactionId() == PlayerFaction)
		{
			Capacity += GetBuildingPowerOutput(Record.AssetCode);
		}
	}
	return Capacity;
}

int32 APrototypeGameMode::GetPlayerPower() const
{
	int32 Used = 0;
	for (const FBuildingRecord& Record : Buildings)
	{
		const ACombatUnit* Building = Record.Actor.Get();
		if (Record.bComplete && IsValid(Building) && !Building->IsDead()
			&& Building->GetFactionId() == PlayerFaction)
		{
			Used += GetBuildingPowerUse(Record.AssetCode);
		}
	}
	return FMath::Max(0, GetPlayerPowerCapacity() - Used);
}

int32 APrototypeGameMode::GetPlayerPopulationCap() const
{
	return 100;
}

int32 APrototypeGameMode::GetPlayerPopulation() const
{
	int32 Pop = 0;
	for (const TObjectPtr<ACombatUnit>& UnitPtr : PlayerUnits)
	{
		const ACombatUnit* Unit = UnitPtr.Get();
		if (IsValid(Unit) && !Unit->IsDead())
		{
			Pop += GetUnitPopulation(Unit->GetAssetCode());
		}
	}
	return Pop;
}

bool APrototypeGameMode::TryTrainUnit(const FString& FactionId, const FString& AssetCode)
{
	const FUnitCombatStats* Stats = UnitCombatStats::Find(AssetCode);
	if (!Stats || Stats->bIsBuilding || Stats->bIsDefense)
	{
		return false;
	}

	const int32 Cost = GetAssetCost(AssetCode);
	int32* Gold = FactionGold.Find(FactionId);
	if (!Gold || Cost <= 0 || *Gold < Cost)
	{
		return false;
	}

	const FString Required = GetRequiredBuildingFor(AssetCode);
	if (!Required.IsEmpty() && !HasCompletedBuilding(FactionId, Required)
		&& !HasBuildingRole(FactionId, Required))
	{
		return false;
	}

	TArray<FQueuedProduction>& Queue = GenericQueues.FindOrAdd(FactionId);
	if (Queue.Num() >= 8)
	{
		return false;
	}

	if (GetUnitPopulation(AssetCode) > 0)
	{
		const int32 Cap = GetPlayerPopulationCap();
		int32 Current = 0;
		const TArray<TObjectPtr<ACombatUnit>>& Units = FactionId == PlayerFaction ? PlayerUnits : EnemyUnits;
		for (const TObjectPtr<ACombatUnit>& UnitPtr : Units)
		{
			if (IsValid(UnitPtr.Get()) && !UnitPtr->IsDead())
			{
				Current += GetUnitPopulation(UnitPtr->GetAssetCode());
			}
		}
		for (const FQueuedProduction& Q : Queue)
		{
			Current += GetUnitPopulation(Q.AssetCode);
		}
		if (Current + GetUnitPopulation(AssetCode) > Cap)
		{
			return false;
		}
	}

	*Gold -= Cost;

	FQueuedProduction Task;
	Task.AssetCode = AssetCode;
	Task.TotalSeconds = Stats->bIsAir ? 8.0f : (Stats->bIsVehicle ? 4.0f : 2.0f);
	Task.RemainingSeconds = Task.TotalSeconds;
	Queue.Add(Task);

	UE_LOG(LogTemp, Log, TEXT("[生产] %s 入队 %s，%.1fs，花费 %d，余额 %d"),
		*FactionId, *AssetCode, Task.TotalSeconds, Cost, *Gold);
	return true;
}

bool APrototypeGameMode::TryBuildPlayerAsset(const FString& AssetCode)
{
	const FAssetEntry* Found = MenuData::GetAssets().FindByPredicate([&AssetCode](const FAssetEntry& E)
	{
		return E.Code == AssetCode;
	});
	if (!Found)
	{
		LastPlayerTrainMessage = TEXT("未知资产");
		return false;
	}

	const int32 Cost = Found->Cost == INDEX_NONE ? 0 : Found->Cost;
	if (GetFactionGold(PlayerFaction) < Cost)
	{
		LastPlayerTrainMessage = FString::Printf(TEXT("资金不足：需要 %d"), Cost);
		return false;
	}

	const bool bBuilding = Found->Cat == EAssetCat::Building || Found->Cat == EAssetCat::Defense;
	if (bBuilding)
	{
		PendingBuildingCode = AssetCode;
		LastPlayerTrainMessage = FString::Printf(TEXT("选择位置放置 %s"), *Found->Name);
		return true;
	}

	const bool bOk = TryTrainUnit(PlayerFaction, AssetCode);
	LastPlayerTrainMessage = bOk
		? FString::Printf(TEXT("入队 %s · -%d"), *Found->Name, Cost)
		: TEXT("生产失败：建筑未解锁 / 队列已满");
	bLastPlayerTrainSucceeded = bOk;
	return bOk;
}

bool APrototypeGameMode::TryPlacePendingBuilding(const FVector& Location)
{
	if (PendingBuildingCode.IsEmpty())
	{
		return false;
	}

	const FAssetEntry* Found = MenuData::GetAssets().FindByPredicate([this](const FAssetEntry& E)
	{
		return E.Code == PendingBuildingCode;
	});
	if (!Found)
	{
		PendingBuildingCode.Reset();
		return false;
	}

	const int32 Cost = Found->Cost == INDEX_NONE ? 0 : Found->Cost;
	if (GetFactionGold(PlayerFaction) < Cost)
	{
		LastPlayerTrainMessage = TEXT("资金不足，取消放置");
		PendingBuildingCode.Reset();
		return false;
	}

	const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);
	const float DistToBase = FVector::Dist2D(Location, Map.PlayerBase);
	if (DistToBase > 1600.0f)
	{
		LastPlayerTrainMessage = TEXT("必须建在基地附近");
		return true;
	}

	const float Grid = 220.0f;
	const FVector SnapLocation(
		FMath::RoundToFloat(Location.X / Grid) * Grid,
		FMath::RoundToFloat(Location.Y / Grid) * Grid,
		0.0f);

	ACombatUnit* Building = SpawnUnit(PendingBuildingCode, PlayerFaction, SnapLocation, FRotator::ZeroRotator);
	if (!Building)
	{
		return true;
	}

	FactionGold.FindOrAdd(PlayerFaction) -= Cost;
	FBuildingRecord Record;
	Record.Actor = Building;
	Record.AssetCode = PendingBuildingCode;
	Record.bComplete = false;
	Buildings.Add(Record);
	PlayerUnits.Add(Building);

	LastPlayerTrainMessage = FString::Printf(TEXT("建造中：%s · -%d"), *Found->Name, Cost);
	bLastPlayerTrainSucceeded = true;
	PendingBuildingCode.Reset();
	RebuildBuildOptions();
	return true;
}

void APrototypeGameMode::CancelBuildingPlacement()
{
	PendingBuildingCode.Reset();
}

void APrototypeGameMode::UpdateBuildings(float DeltaSeconds)
{
	for (FBuildingRecord& Record : Buildings)
	{
		ACombatUnit* Building = Record.Actor.Get();
		if (!Record.bComplete && IsValid(Building) && !Building->IsDead())
		{
			Record.bComplete = true;
			Building->SetAutoAttackEnabled(true);
			UE_LOG(LogTemp, Log, TEXT("[建造] %s 完成"), *Record.AssetCode);
			RebuildBuildOptions();
		}
	}

	// 工程师维修：靠近受损建筑时每秒恢复 40 HP。
	for (const TObjectPtr<ACombatUnit>& UnitPtr : PlayerUnits)
	{
		ACombatUnit* Engineer = UnitPtr.Get();
		if (!IsValid(Engineer) || Engineer->IsDead() || !Engineer->IsEngineer())
		{
			continue;
		}
		for (FBuildingRecord& Record : Buildings)
		{
			ACombatUnit* Building = Record.Actor.Get();
			if (!IsValid(Building) || Building->IsDead() || Building->GetFactionId() != PlayerFaction)
			{
				continue;
			}
			if (FVector::Dist2D(Engineer->GetActorLocation(), Building->GetActorLocation()) < 260.0f)
			{
				Building->Repair(FMath::CeilToInt(40.0f * DeltaSeconds));
			}
		}
	}
}

void APrototypeGameMode::UpdateProduction(float DeltaSeconds)
{
	// 通用队列：步兵 / 载具 / 空军 / 矿车
	for (TPair<FString, TArray<FQueuedProduction>>& Pair : GenericQueues)
	{
		TArray<FQueuedProduction>& Queue = Pair.Value;
		if (Queue.Num() == 0)
		{
			continue;
		}

		FQueuedProduction& Head = Queue[0];
		Head.RemainingSeconds -= DeltaSeconds;
		if (Head.RemainingSeconds > 0.0f)
		{
			continue;
		}

		const FString AssetCode = Head.AssetCode;
		Queue.RemoveAt(0);

		const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);
		const bool bPlayer = Pair.Key == PlayerFaction;
		const FVector Base = bPlayer ? Map.PlayerSpawnCenter : Map.EnemySpawnCenter;
		const FRotator Facing(0.0f, bPlayer ? 90.0f : -90.0f, 0.0f);

		if (ACombatUnit* Unit = SpawnUnit(AssetCode, Pair.Key,
			Base + FVector(FMath::FRandRange(-180.0f, 180.0f), FMath::FRandRange(-180.0f, 180.0f), 0.0f), Facing))
		{
			(bPlayer ? PlayerUnits : EnemyUnits).Add(Unit);
			if (Unit->IsHarvester())
			{
				HarvesterStates.Add(Unit, FHarvesterState());
			}
		}

		UE_LOG(LogTemp, Log, TEXT("[生产] %s 完成 %s，剩余队列 %d"), *Pair.Key, *AssetCode, Queue.Num());
	}

	for (TPair<FString, TArray<FQueuedInfantryProduction>>& Pair : ProductionQueues)
	{
		TArray<FQueuedInfantryProduction>& Queue = Pair.Value;
		if (Queue.Num() == 0)
		{
			continue;
		}

		FQueuedInfantryProduction& Head = Queue[0];
		Head.RemainingSeconds -= DeltaSeconds;
		if (Head.RemainingSeconds > 0.0f)
		{
			continue;
		}

		const int32 Tier = Head.Tier;
		Queue.RemoveAt(0);
		SpawnTrainedUnit(Pair.Key, Tier);
		UE_LOG(LogTemp, Log, TEXT("[经济] %s 完成 %s，剩余队列 %d"),
			*Pair.Key, *GetInfantryCode(Pair.Key, Tier), Queue.Num());
	}
}

ACombatUnit* APrototypeGameMode::SpawnTrainedUnit(const FString& FactionId, int32 Tier)
{
	const bool bPlayer = FactionId == PlayerFaction;
	const int32 Count = bPlayer ? PlayerUnits.Num() : EnemyUnits.Num();
	const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);
	const FVector SpawnCenter = bPlayer ? Map.PlayerSpawnCenter : Map.EnemySpawnCenter;
	const float X = ((Count % 5) - 2) * 130.0f;
	const float Y = ((Count / 5) * 130.0f) * (bPlayer ? -1.0f : 1.0f);
	const FRotator Facing(0.0f, bPlayer ? 90.0f : -90.0f, 0.0f);

	ACombatUnit* Unit = SpawnUnit(GetInfantryCode(FactionId, Tier), FactionId,
		SpawnCenter + FVector(X, Y, 0.0f), Facing);

	if (Unit)
	{
		(bPlayer ? PlayerUnits : EnemyUnits).Add(Unit);
	}
	return Unit;
}

int32 APrototypeGameMode::GetAliveCount(const FString& FactionId) const
{
	const TArray<TObjectPtr<ACombatUnit>>& Units = (FactionId == PlayerFaction) ? PlayerUnits : EnemyUnits;
	int32 Count = 0;
	for (const TObjectPtr<ACombatUnit>& UnitPtr : Units)
	{
		const ACombatUnit* Unit = UnitPtr.Get();
		if (IsValid(Unit) && !Unit->IsDead())
		{
			++Count;
		}
	}
	return Count;
}

void APrototypeGameMode::AutoSelectPlayerUnits()
{
	AStrategyPlayerController* PC = Cast<AStrategyPlayerController>(GetWorld()->GetFirstPlayerController());
	if (!PC)
	{
		return;
	}

	PC->SetPlayerFaction(PlayerFaction);

	// 红警式开局不替玩家预选部队：玩家自己左键拖框选兵。
	PC->DragSelectUnits(TArray<AStrategyUnit*>());
}

void APrototypeGameMode::UpdateHarvesting(float DeltaSeconds)
{
	// 每台矿车独立循环：去矿脉 → 装矿 → 回己方基地卸货 → 再去矿脉。
	for (const TObjectPtr<ACombatUnit>& UnitPtr : PlayerUnits)
	{
		ACombatUnit* Unit = UnitPtr.Get();
		if (!IsValid(Unit) || Unit->IsDead() || !IsMiningVehicle(Unit))
		{
			continue;
		}

		FHarvesterState& State = HarvesterStates.FindOrAdd(Unit);
		if (!State.bAutoHarvest)
		{
			continue;
		}
		AResourceNode* Target = State.Target.Get();
		if (!IsValid(Target) || Target->IsDepleted())
		{
			Target = FindNearestResourceNode(Unit->GetActorLocation());
			State.Target = Target;
		}

		const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);
		const FVector BaseLocation = Map.PlayerBase;
		const float CargoFull = 600.0f;
		const bool bNearBase = FVector::Dist2D(Unit->GetActorLocation(), BaseLocation) < 320.0f;

		if (State.Cargo >= CargoFull && bNearBase)
		{
			FactionGold.FindOrAdd(PlayerFaction) += State.Cargo;
			UE_LOG(LogTemp, Log, TEXT("[采矿] %s 卸货 %d，余额 %d"),
				*PlayerFaction, State.Cargo, GetFactionGold(PlayerFaction));
			State.Cargo = 0;
			State.ExtractionAccumulator = 0.0f;
			State.Target = FindNearestResourceNode(BaseLocation);
			continue;
		}

		if (State.Cargo >= CargoFull)
		{
			if (FVector::Dist2D(Unit->GetActorLocation(), BaseLocation) > 120.0f)
			{
				Unit->MoveToLocation(BaseLocation, 100.0f);
			}
			continue;
		}

		if (!Target)
		{
			continue;
		}

		if (FVector::Dist2D(Unit->GetActorLocation(), Target->GetActorLocation()) > 220.0f)
		{
			Unit->MoveToLocation(Target->GetActorLocation(), 100.0f);
			continue;
		}

		Unit->StopMoving();
		State.ExtractionAccumulator += DeltaSeconds * Target->GetIncomePerSecond();
		const int32 Amount = FMath::FloorToInt(State.ExtractionAccumulator);
		if (Amount > 0)
		{
			State.ExtractionAccumulator -= Amount;
			State.Cargo += Target->Harvest(Amount);
		}
	}

	// 敌方矿车走同一套规则，但卸到敌方基地。
	for (const TObjectPtr<ACombatUnit>& UnitPtr : EnemyUnits)
	{
		ACombatUnit* Unit = UnitPtr.Get();
		if (!IsValid(Unit) || Unit->IsDead() || !IsMiningVehicle(Unit))
		{
			continue;
		}

		FHarvesterState& State = HarvesterStates.FindOrAdd(Unit);
		if (!State.bAutoHarvest)
		{
			continue;
		}
		AResourceNode* Target = State.Target.Get();
		if (!IsValid(Target) || Target->IsDepleted())
		{
			Target = FindNearestResourceNode(Unit->GetActorLocation());
			State.Target = Target;
		}

		const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);
		const FVector BaseLocation = Map.EnemyBase;
		const float CargoFull = 600.0f;
		const bool bNearBase = FVector::Dist2D(Unit->GetActorLocation(), BaseLocation) < 320.0f;

		if (State.Cargo >= CargoFull && bNearBase)
		{
			FactionGold.FindOrAdd(EnemyFaction) += State.Cargo;
			State.Cargo = 0;
			State.ExtractionAccumulator = 0.0f;
			State.Target = FindNearestResourceNode(BaseLocation);
			continue;
		}

		if (State.Cargo >= CargoFull)
		{
			if (FVector::Dist2D(Unit->GetActorLocation(), BaseLocation) > 120.0f)
			{
				Unit->MoveToLocation(BaseLocation, 100.0f);
			}
			continue;
		}

		if (!Target)
		{
			continue;
		}

		if (FVector::Dist2D(Unit->GetActorLocation(), Target->GetActorLocation()) > 220.0f)
		{
			Unit->MoveToLocation(Target->GetActorLocation(), 100.0f);
			continue;
		}

		Unit->StopMoving();
		State.ExtractionAccumulator += DeltaSeconds * Target->GetIncomePerSecond();
		const int32 Amount = FMath::FloorToInt(State.ExtractionAccumulator);
		if (Amount > 0)
		{
			State.ExtractionAccumulator -= Amount;
			State.Cargo += Target->Harvest(Amount);
		}
	}
}

AResourceNode* APrototypeGameMode::FindNearestResourceNode(const FVector& Location) const
{
	AResourceNode* BestNode = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (const TObjectPtr<AResourceNode>& NodePtr : ResourceNodes)
	{
		AResourceNode* Node = NodePtr.Get();
		if (!IsValid(Node) || Node->IsDepleted())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(Location, Node->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestNode = Node;
		}
	}
	return BestNode;
}

void APrototypeGameMode::CommandHarvest(ACombatUnit* Unit, AResourceNode* Node)
{
	if (!IsValid(Unit) || !IsValid(Node) || Node->IsDepleted() || !IsMiningVehicle(Unit))
	{
		return;
	}

	FHarvesterState& State = HarvesterStates.FindOrAdd(Unit);
	State.Target = Node;
	State.bAutoHarvest = true;
	State.ExtractionAccumulator = 0.0f;
	Unit->MoveToLocation(Node->GetActorLocation(), 100.0f);
}

void APrototypeGameMode::ClearHarvestOrder(ACombatUnit* Unit)
{
	if (FHarvesterState* State = HarvesterStates.Find(Unit))
	{
		State->bAutoHarvest = false;
		State->Target.Reset();
	}
}

bool APrototypeGameMode::IsMiningVehicle(const ACombatUnit* Unit)
{
	return IsValid(Unit) && Unit->GetAssetCode() == TEXT("GEN_VEH_001");
}

void APrototypeGameMode::UpdateEnemyEconomy()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextEnemyProductionTime)
	{
		return;
	}
	NextEnemyProductionTime = Now + 1.0;

	if (GetMiningVehicleCount(EnemyFaction) == 0)
	{
		TryTrainUnit(EnemyFaction, TEXT("GEN_VEH_001"));
		return;
	}

	const FString Prefix = EnemyFaction == TEXT("US") ? TEXT("US") : (EnemyFaction == TEXT("RU") ? TEXT("RU") : TEXT("CN"));
	if (HasCompletedBuilding(EnemyFaction, FString::Printf(TEXT("%s_BLD_002"), *Prefix))
		&& GetFactionGold(EnemyFaction) >= GetAssetCost(FString::Printf(TEXT("%s_VEH_001"), *Prefix)))
	{
		TryTrainUnit(EnemyFaction, FString::Printf(TEXT("%s_VEH_001"), *Prefix));
		return;
	}
	if (HasCompletedBuilding(EnemyFaction, FString::Printf(TEXT("%s_BLD_001"), *Prefix))
		&& GetFactionGold(EnemyFaction) >= GetAssetCost(FString::Printf(TEXT("%s_INF_001"), *Prefix)))
	{
		TryTrainUnit(EnemyFaction, FString::Printf(TEXT("%s_INF_001"), *Prefix));
	}
}

FLinearColor APrototypeGameMode::FactionColor(const FString& FactionId)
{
	if (FactionId == TEXT("US")) return FLinearColor(0.25f, 0.50f, 0.85f);
	if (FactionId == TEXT("RU")) return FLinearColor(0.85f, 0.22f, 0.20f);
	return FLinearColor(0.92f, 0.63f, 0.20f);
}

bool APrototypeGameMode::ShouldEnemyAttack() const
{
	if (!GetWorld())
	{
		return false;
	}

	if (GetWorld()->GetTimeSeconds() >= EnemyAttackTime)
	{
		return true;
	}

	// 玩家主动压到中线附近时，AI 不等倒计时，提前接战。
	const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);
	const float MidY = (Map.PlayerSpawnCenter.Y + Map.EnemySpawnCenter.Y) * 0.5f;
	for (const TObjectPtr<ACombatUnit>& UnitPtr : PlayerUnits)
	{
		const ACombatUnit* Unit = UnitPtr.Get();
		if (IsValid(Unit) && !Unit->IsDead() && FMath::Abs(Unit->GetActorLocation().Y - MidY) < 260.0f)
		{
			return true;
		}
	}

	return false;
}

bool APrototypeGameMode::IsEnemyAttacking() const
{
	return ShouldEnemyAttack();
}

void APrototypeGameMode::RallyEnemyUnits()
{
	if (!GetWorld() || GetWorld()->GetTimeSeconds() < NextEnemyRallyTime)
	{
		return;
	}

	NextEnemyRallyTime = GetWorld()->GetTimeSeconds() + 1.0;
	const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);

	int32 Slot = 0;
	for (const TObjectPtr<ACombatUnit>& UnitPtr : EnemyUnits)
	{
		ACombatUnit* Unit = UnitPtr.Get();
		if (!IsValid(Unit) || Unit->IsDead() || !Unit->CanAttack())
		{
			continue;
		}

		const float Offset = (Slot++ - 2) * 110.0f;
		const FVector Goal = Map.EnemyRally + FVector(Offset, 0.0f, 0.0f);
		if (FVector::Dist2D(Unit->GetActorLocation(), Goal) > 90.0f)
		{
			Unit->MoveToLocation(Goal, 80.0f);
		}
	}
}

void APrototypeGameMode::AssignEnemyTargets()
{
	if (!ShouldEnemyAttack())
	{
		RallyEnemyUnits();
		return;
	}

	for (ACombatUnit* Enemy : EnemyUnits)
	{
		if (!IsValid(Enemy) || Enemy->IsDead() || !Enemy->CanAttack())
		{
			continue;
		}

		ACombatUnit* Nearest = nullptr;
		float NearestDistSq = TNumericLimits<float>::Max();

		for (ACombatUnit* Player : PlayerUnits)
		{
			if (!IsValid(Player) || Player->IsDead())
			{
				continue;
			}

			const float DistSq = FVector::DistSquared2D(Enemy->GetActorLocation(), Player->GetActorLocation());
			if (DistSq < NearestDistSq)
			{
				NearestDistSq = DistSq;
				Nearest = Player;
			}
		}

		if (Nearest)
		{
			Enemy->SetAttackTarget(Nearest);
		}
	}
}

void APrototypeGameMode::CheckMatchEnd()
{
	if (bMatchOver)
	{
		return;
	}

	const int32 PlayerAlive = GetAliveCount(PlayerFaction);
	const int32 EnemyAlive = GetAliveCount(EnemyFaction);

	if (PlayerAlive == 0 && EnemyAlive == 0)
	{
		bMatchOver = true;
		bPlayerWon = false;
	}
	else if (EnemyAlive == 0)
	{
		bMatchOver = true;
		bPlayerWon = true;
	}
	else if (PlayerAlive == 0)
	{
		bMatchOver = true;
		bPlayerWon = false;
	}

	if (bMatchOver)
	{
		UE_LOG(LogTemp, Log, TEXT("[战斗] 对局结束：%s"), bPlayerWon ? TEXT("胜利") : TEXT("失败"));
	}
}

void APrototypeGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bMatchOver || bCombatTestMode)
	{
		return;
	}

	UpdateProduction(DeltaSeconds);
	UpdateHarvesting(DeltaSeconds);
	UpdateBuildings(DeltaSeconds);

	const double Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextAiThinkTime)
	{
		NextAiThinkTime = Now + 0.35;
		AssignEnemyTargets();
		UpdateEnemyEconomy();
	}

	if (Now >= NextMatchCheckTime)
	{
		NextMatchCheckTime = Now + 0.25;
		CheckMatchEnd();
	}
}

void APrototypeGameMode::BuildEnvironment()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	BuildCheckerGround(World, SpawnParams);
	BuildBases(World, SpawnParams);
	BuildResourceNodes(World, SpawnParams);

	// ---------------------------------------------------------------- 导航
	// AStrategyUnit 的移动走 AI 寻路（AIController::MoveTo），没有 NavMesh 就
	// 一步都走不动，单位只会停在原地对着空气 —— 表现就是「血量完全不变」。
	// Entry 是引擎自带的空地图，没有 NavMeshBoundsVolume，所以必须在这里补一个。
	if (ANavMeshBoundsVolume* NavBounds = World->SpawnActor<ANavMeshBoundsVolume>(
		ANavMeshBoundsVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
	{
		// 覆盖整个战场：8000×8000×600 的盒体
		NavBounds->SetActorScale3D(FVector(80.0f, 80.0f, 6.0f));

		// 通知导航系统重新收集边界，否则新体积不会被算进去
		if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
		{
			NavSys->OnNavigationBoundsUpdated(NavBounds);
			NavSys->Build();
		}
	}

	// ---------------------------------------------------------------- 曝光
	// 用「锁定自动曝光的上下限到同一个值」而不是手动 EV：
	// 手动 EV 在本工程的后处理配置下会把画面压到接近全黑（实测像素只有 4~5），
	// 而把 AutoExposureMinBrightness / MaxBrightness 钉成同一个数，等于固定曝光，
	// 效果可预测且不受项目默认 EV 曲线影响。
	if (APostProcessVolume* PostVolume = World->SpawnActor<APostProcessVolume>(
		APostProcessVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
	{
		PostVolume->bUnbound = true;	// 无边界，整个场景生效

		FPostProcessSettings& PP = PostVolume->Settings;

		PP.bOverride_AutoExposureMethod = true;
		PP.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;

		// 上下限相等 = 固定曝光。0.85 比 1.0 稍亮，把地面灰阶从 #7A 提到 #90 附近。
		PP.bOverride_AutoExposureMinBrightness = true;
		PP.AutoExposureMinBrightness = 0.85f;
		PP.bOverride_AutoExposureMaxBrightness = true;
		PP.AutoExposureMaxBrightness = 0.85f;

		// 关掉泛光，避免血条与单位边缘糊成一团
		PP.bOverride_BloomIntensity = true;
		PP.BloomIntensity = 0.0f;

		// 地面是纯色大平面，环境光遮蔽会在地面边缘拉出一圈黑边，原型不需要
		PP.bOverride_AmbientOcclusionIntensity = true;
		PP.AmbientOcclusionIntensity = 0.0f;
	}

	// ---------------------------------------------------------------- 光照
	if (ADirectionalLight* SunLight = World->SpawnActor<ADirectionalLight>(
		ADirectionalLight::StaticClass(), FVector(0.0f, 0.0f, 2000.0f),
		FRotator(-50.0f, 35.0f, 0.0f), SpawnParams))
	{
		SunLight->SetMobility(EComponentMobility::Movable);

		if (ULightComponent* LightComp = SunLight->GetLightComponent())
		{
			LightComp->SetIntensity(3.4f);
			LightComp->SetLightColor(FLinearColor(1.0f, 0.96f, 0.90f));
		}
	}

	// 补光：点光源而不是第二盏方向光。
	// 两盏方向光会触发 "Multiple directional lights are competing" 警告，
	// 而点光源在原型这种小场景里够用，且不会干扰主光的方向阴影。
	if (APointLight* FillLight = World->SpawnActor<APointLight>(
		APointLight::StaticClass(), FVector(0.0f, 0.0f, 900.0f),
		FRotator::ZeroRotator, SpawnParams))
	{
		FillLight->SetMobility(EComponentMobility::Movable);

		if (ULightComponent* FillComp = FillLight->GetLightComponent())
		{
			FillComp->SetIntensity(3200.0f);
			FillComp->SetLightColor(FLinearColor(0.60f, 0.70f, 0.90f));

			// 衰减半径在 LocalLightComponent 上（ULightComponent 没有这个接口）
			if (ULocalLightComponent* LocalLight = Cast<ULocalLightComponent>(FillComp))
			{
				LocalLight->SetAttenuationRadius(9000.0f);
			}
		}
	}

	// 网格线要在所有物体生成之后画，否则会被地面遮挡；
	// 放到下一帧执行，保证地面 Actor 已完成注册。
	FTimerHandle GridTimer;
	World->GetTimerManager().SetTimer(GridTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			DrawGroundGrid();
		}), 0.1f, false);
}

void APrototypeGameMode::BuildBases(UWorld* World, const FActorSpawnParameters& SpawnParams)
{
	auto SpawnBase = [&](const FVector& Location, const FString& Faction)
	{
		AStaticMeshActor* Base = World->SpawnActor<AStaticMeshActor>(
			AStaticMeshActor::StaticClass(), Location, FRotator::ZeroRotator, SpawnParams);
		if (!Base)
		{
			return;
		}

		UStaticMeshComponent* MeshComp = Base->GetStaticMeshComponent();
		MeshComp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, CubeMeshPath));
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp->SetCollisionProfileName(FName("BlockAll"));
		Base->SetActorScale3D(FVector(3.0f, 3.0f, 1.6f));

		if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, BasicMaterialPath))
		{
			if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Base))
			{
				TArray<FMaterialParameterInfo> Params;
				TArray<FGuid> Ids;
				Material->GetAllVectorParameterInfo(Params, Ids);
				for (const FMaterialParameterInfo& Info : Params)
				{
					Material->SetVectorParameterValue(Info.Name, FactionColor(Faction));
				}
				MeshComp->SetMaterial(0, Material);
			}
		}

		BaseActors.Add(Base);
	};

	const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);
	SpawnBase(Map.PlayerBase, PlayerFaction);
	SpawnBase(Map.EnemyBase, EnemyFaction);
}

void APrototypeGameMode::BuildResourceNodes(UWorld* World, const FActorSpawnParameters& SpawnParams)
{
	ResourceNodes.Reset();

	const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);

	for (const FCombatMapResourceSpawn& Spec : Map.Resources)
	{
		if (AResourceNode* Node = World->SpawnActor<AResourceNode>(
			AResourceNode::StaticClass(), Spec.Location, FRotator::ZeroRotator, SpawnParams))
		{
			Node->InitNode(Spec.Kind, Spec.Location);
			ResourceNodes.Add(Node);
		}
	}
}

void APrototypeGameMode::BuildCheckerGround(UWorld* World, const FActorSpawnParameters& SpawnParams)
{
	// 棋盘格不用贴图，用一批扁方块拼出来。
	// 俯视 RTS 没有地面纹理就完全看不出位移，这是最省事又最有效的做法。
	//
	// 格子取 600cm：视野宽 2000cm，画面上约 3.3 格，既能看清位移又不至于碎成马赛克。
	// 格数取偶数（14），保证世界原点 (0,0) 正好落在格子边界上，中线不会切在格子中间。
	constexpr int32 GridCount = 14;
	constexpr float TileSize = 600.0f;
	constexpr float HalfExtent = TileSize * GridCount * 0.5f;

	// 两种灰阶交替。目标是「平均亮度接近 #909090、相邻格差约 26 级」——
	// 差异太小看不出棋盘，太大会抢单位的视觉重量。
	// 线性值与 sRGB 的换算：linear = (sRGB/255)^2.2
	const FLinearColor DarkTile(0.205f, 0.207f, 0.212f);	// ≈ #808080
	const FLinearColor LightTile(0.310f, 0.312f, 0.318f);	// ≈ #9A9A9A

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, CubeMeshPath);
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, BasicMaterialPath);

	// 64 块共享同一个网格，材质则每块一个动态实例（颜色不同）
	for (int32 Row = 0; Row < GridCount; ++Row)
	{
		for (int32 Col = 0; Col < GridCount; ++Col)
		{
			const float CenterX = -HalfExtent + TileSize * (Row + 0.5f);
			const float CenterY = -HalfExtent + TileSize * (Col + 0.5f);

			// 顶面要正好落在 Z=0：方块厚 40cm，所以中心放 -20
			AStaticMeshActor* Tile = World->SpawnActor<AStaticMeshActor>(
				AStaticMeshActor::StaticClass(),
				FVector(CenterX, CenterY, -20.0f), FRotator::ZeroRotator, SpawnParams);

			if (!Tile)
			{
				continue;
			}

			UStaticMeshComponent* MeshComp = Tile->GetStaticMeshComponent();
			if (!MeshComp)
			{
				continue;
			}

			if (CubeMesh)
			{
				MeshComp->SetStaticMesh(CubeMesh);
			}

			// Cube 原始 100cm → 缩放到 600×600×40
			Tile->SetActorScale3D(FVector(TileSize / 100.0f, TileSize / 100.0f, 0.4f));

			MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			MeshComp->SetCollisionProfileName(FName("BlockAll"));
			MeshComp->SetMobility(EComponentMobility::Static);

			if (BaseMaterial)
			{
				if (UMaterialInstanceDynamic* TileMaterial =
					UMaterialInstanceDynamic::Create(BaseMaterial, Tile))
				{
					const FLinearColor TileColor = ((Row + Col) % 2 == 0) ? LightTile : DarkTile;

					// BasicShapeMaterial 只有 Color 一个向量参数，但不同版本可能改名，
					// 按枚举结果逐个设，不写死名字。
					TArray<FMaterialParameterInfo> VectorParams;
					TArray<FGuid> VectorIds;
					TileMaterial->GetAllVectorParameterInfo(VectorParams, VectorIds);

					for (const FMaterialParameterInfo& Info : VectorParams)
					{
						TileMaterial->SetVectorParameterValue(Info.Name, TileColor);
					}

					MeshComp->SetMaterial(0, TileMaterial);
				}
			}

			// 留一块当 GroundActor 记录，其余不用单独持有
			if (Row == 0 && Col == 0)
			{
				GroundActor = Tile;
			}
		}
	}

	// 棋盘格尺寸要传给 DrawGroundGrid 对齐，存成成员
	GroundGridHalfExtent = HalfExtent;
	GroundGridTileSize = TileSize;
}

void APrototypeGameMode::DrawGroundGrid()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 网格线只画在棋盘格覆盖范围内，间距与格子对齐（600cm）。
	// LifeTime 给 -1 + bPersistentLines，只画一次就够，不必每帧重画。
	const float HalfExtent = FMath::Max(GroundGridHalfExtent, 600.0f);
	const float LineStep = FMath::Max(GroundGridTileSize, 100.0f);
	constexpr float LineZ = 2.0f;				// 抬 2cm 避免与地面 Z-fighting
	const FColor GridColor(20, 21, 24);			// 比最暗的格子再暗一档，形成清晰分格
	const FColor AxisColor(214, 158, 62);		// 中线用亮金色，一眼分出两个半场

	for (float Offset = -HalfExtent; Offset <= HalfExtent + 1.0f; Offset += LineStep)
	{
		const bool bIsMidLine = FMath::IsNearlyZero(Offset, 1.0f);

		// 中线要明显粗于普通网格线。正交相机下 DrawDebugLine 的 Thickness
		// 按世界单位解释，所以要给到 8 才能在画面上看出「一条粗线」。
		const float Thickness = bIsMidLine ? 8.0f : 3.0f;
		const FColor Color = bIsMidLine ? AxisColor : GridColor;

		// 沿 Y 方向的线（决定 X 坐标）
		DrawDebugLine(World,
			FVector(Offset, -HalfExtent, LineZ), FVector(Offset, HalfExtent, LineZ),
			Color, true, -1.0f, 0, Thickness);

		// 沿 X 方向的线（决定 Y 坐标）
		DrawDebugLine(World,
			FVector(-HalfExtent, Offset, LineZ), FVector(HalfExtent, Offset, LineZ),
			Color, true, -1.0f, 0, Thickness);
	}
}

void APrototypeGameMode::SetupCamera()
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}

	// 两军沿 Y 轴相距 2400cm（±1200），正交宽度 1800 装不下，
	// 所以两军间距收窄到 ±900（相距 1800），视野给 2000 留出边距。
	// 这样每辆坦克在 1600px 宽的画面上约 90px 宽，能看出是坦克而不是条码。
	constexpr float CameraHeight = 1600.0f;
	constexpr float CameraPitch = -55.0f;
	constexpr float OrthoWidth = 2000.0f;

	if (AStrategyPawn* StrategyPawn = Cast<AStrategyPawn>(PlayerPawn))
	{
		if (UCameraComponent* Camera = StrategyPawn->GetCamera())
		{
			// 正交相机：OrthoWidth 是横向可视宽度（cm）
			Camera->SetOrthoWidth(OrthoWidth);

			// 俯角 55 度：更接近正俯视，RTS 常见视角，减少单位互相遮挡
			Camera->SetRelativeRotation(FRotator(CameraPitch, 0.0f, 0.0f));

			// 正交相机的裁剪面要跟着放大，否则远处单位会被裁掉
			Camera->SetOrthoFarClipPlane(30000.0f);
			Camera->SetOrthoNearClipPlane(-30000.0f);
		}
	}

	// 正交相机沿自身前向看出去，视点落点 = 位置 + 前向 * 高度 / tan(|pitch|)。
	// 55 度时前移量 = 1600 / tan(55°) ≈ 1120，所以 Pawn 要退到 -1120，
	// 才能让世界原点（战场中心）落在屏幕正中央。
	const float ForwardOffset = CameraHeight / FMath::Tan(FMath::DegreesToRadians(FMath::Abs(CameraPitch)));
	PlayerPawn->SetActorLocation(FVector(-ForwardOffset, 0.0f, CameraHeight));
}

void APrototypeGameMode::SpawnArmies()
{
	PlayerUnits.Reset();
	EnemyUnits.Reset();
	HarvesterStates.Reset();

	const FCombatMapInfo& Map = CombatMapData::GetMap(MapId);

	for (int32 Tier = 0; Tier < 2; ++Tier)
	{
		const int32 Count = Tier == 0 ? 2 : 1;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Offset = (Index - (Count - 1) * 0.5f) * 180.0f;
			if (ACombatUnit* Unit = SpawnUnit(GetInfantryCode(PlayerFaction, Tier), PlayerFaction,
				Map.PlayerSpawnCenter + FVector(Offset, 0.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f)))
			{
				PlayerUnits.Add(Unit);
			}
			if (ACombatUnit* Unit = SpawnUnit(GetInfantryCode(EnemyFaction, Tier), EnemyFaction,
				Map.EnemySpawnCenter + FVector(Offset, 0.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f)))
			{
				EnemyUnits.Add(Unit);
			}
		}
	}

	// 每方一台通用采矿车，开局就在基地旁，玩家可左键点矿脉派它去采矿。
	for (const bool bPlayer : { true, false })
	{
		const FVector Base = bPlayer ? Map.PlayerBase : Map.EnemyBase;
		const FString& Faction = bPlayer ? PlayerFaction : EnemyFaction;
		if (ACombatUnit* Harvester = SpawnUnit(TEXT("GEN_VEH_001"), Faction,
			Base + FVector(220.0f, 0.0f, 0.0f), FRotator(0.0f, bPlayer ? 90.0f : -90.0f, 0.0f)))
		{
			(bPlayer ? PlayerUnits : EnemyUnits).Add(Harvester);
			HarvesterStates.Add(Harvester, FHarvesterState());
		}
	}

	// 开局基地：兵营 + 战车工厂 + 机场 + 发电厂 + 精炼厂。双方对称。
	for (const bool bPlayer : { true, false })
	{
		const FVector Base = bPlayer ? Map.PlayerBase : Map.EnemyBase;
		const FString& Faction = bPlayer ? PlayerFaction : EnemyFaction;
		const TCHAR* FactionCode = bPlayer
			? (PlayerFaction == TEXT("US") ? TEXT("US") : (PlayerFaction == TEXT("RU") ? TEXT("RU") : TEXT("CN")))
			: (EnemyFaction == TEXT("US") ? TEXT("US") : (EnemyFaction == TEXT("RU") ? TEXT("RU") : TEXT("CN")));

		const FString Codes[] = {
			FString::Printf(TEXT("%s_BLD_001"), FactionCode),
			FString::Printf(TEXT("%s_BLD_002"), FactionCode),
			FString::Printf(TEXT("%s_BLD_003"), FactionCode),
			TEXT("GEN_BLD_005"),
			TEXT("GEN_BLD_002")
		};

		const FVector Offsets[] = {
			FVector(-260.0f, -180.0f, 0.0f),
			FVector(-260.0f, 180.0f, 0.0f),
			FVector(-520.0f, 0.0f, 0.0f),
			FVector(120.0f, -300.0f, 0.0f),
			FVector(320.0f, 0.0f, 0.0f)
		};

		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Codes); ++Index)
		{
			if (ACombatUnit* Building = SpawnUnit(Codes[Index], Faction, Base + Offsets[Index], FRotator::ZeroRotator))
			{
				(bPlayer ? PlayerUnits : EnemyUnits).Add(Building);
				FBuildingRecord Record;
				Record.Actor = Building;
				Record.AssetCode = Codes[Index];
				Record.bComplete = true;
				Buildings.Add(Record);
			}
		}
	}

	RebuildBuildOptions();

	// AI 先向集结点收拢，避免开局就全部追着最近目标跑。
	EnemyAttackTime = GetWorld()->GetTimeSeconds() + 12.0;

	UE_LOG(LogTemp, Log, TEXT("[经济] 编队：%s 2×基础步兵+1×工程师+1×采矿车+5座建筑 / %s 同编制"),
		*PlayerFaction, *EnemyFaction);
}

ACombatUnit* APrototypeGameMode::SpawnUnit(const FString& AssetCode, const FString& FactionId,
	const FVector& Location, const FRotator& Rotation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ACombatUnit* Unit = World->SpawnActor<ACombatUnit>(
		ACombatUnit::StaticClass(), Location, Rotation, SpawnParams);

	if (!Unit)
	{
		UE_LOG(LogTemp, Error, TEXT("APrototypeGameMode::SpawnUnit - 生成失败: %s"), *AssetCode);
		return nullptr;
	}

	// 初始化失败也保留 Actor（至少看得见一个灰块），但日志要留痕
	if (!Unit->InitFromAsset(AssetCode, FactionId))
	{
		UE_LOG(LogTemp, Warning, TEXT("APrototypeGameMode::SpawnUnit - 数值表缺少资产: %s"), *AssetCode);
	}

	SpawnedUnits.Add(Unit);

	return Unit;
}

void APrototypeGameMode::ScheduleCombatScreenshot()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// -combattest：跑一遍指令判定自检后退出，不需要人操作。
	// 注意这段必须在 -combatshot 的早退之前，两者是独立开关。
	if (FParse::Param(FCommandLine::Get(), TEXT("combattest")))
	{
		FTimerHandle TestTimer;
		World->GetTimerManager().SetTimer(TestTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				RunCommandSelfTest();

				if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
				{
					UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
				}
			}), 1.5f, false);

		return;
	}

	if (!FParse::Param(FCommandLine::Get(), TEXT("combatshot")))
	{
		return;
	}

	// 等 2 秒让画面稳定，再自动交火
	FTimerHandle EngageTimer;
	World->GetTimerManager().SetTimer(EngageTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			AutoEngage();
		}), 2.0f, false);

	// 截图时机：默认 5 秒（打了几轮，血条有明显变化但还没打完）。
	// -combatfight 延到 25 秒验证「真的能打死人」；
	// -combatdelay=N 精确指定秒数，用来截血条处于黄 / 红区间的画面。
	float ShotDelay = 5.0f;
	if (FParse::Param(FCommandLine::Get(), TEXT("combatfight")))
	{
		ShotDelay = 25.0f;
	}

	FString DelayValue;
	if (FParse::Value(FCommandLine::Get(), TEXT("combatdelay="), DelayValue))
	{
		const float Parsed = FCString::Atof(*DelayValue);
		if (Parsed > 0.0f)
		{
			ShotDelay = Parsed;
		}
	}

	FTimerHandle ShotTimer;
	World->GetTimerManager().SetTimer(ShotTimer,
		FTimerDelegate::CreateWeakLambda(this, [this, ShotDelay]()
		{
			// 截图前把存活情况打进日志，便于无图也能核对
			LogSurvivors(FString::Printf(TEXT("交战 %.1f 秒"), ShotDelay));

			FScreenshotRequest::RequestScreenshot(TEXT("CombatShot.png"), true, false);

			// 留 2 秒写盘再退出
			if (UWorld* InnerWorld = GetWorld())
			{
				FTimerHandle QuitTimer;
				InnerWorld->GetTimerManager().SetTimer(QuitTimer,
					FTimerDelegate::CreateWeakLambda(this, [this]()
					{
						if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
						{
							UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
						}
					}), 2.0f, false);
			}
		}), ShotDelay, false);
}

void APrototypeGameMode::RunCommandSelfTest()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("=== 指令判定自检开始 ==="));

	// 配置与编队检查
	{
		const bool bConfigOk = MenuData::IsRealFaction(PlayerFaction)
			&& MenuData::IsRealFaction(EnemyFaction)
			&& PlayerFaction != EnemyFaction;
		const bool bCountOk = PlayerUnits.Num() == 4 && EnemyUnits.Num() == 4;
		const bool bResourcesOk = ResourceNodes.Num() >= 8;
		const bool bMapOk = CombatMapData::GetMaps().Num() >= 2
			&& CombatMapData::GetMap(MapId).Id == MapId;
		UE_LOG(LogTemp, Log, TEXT("[自检] 配置/编队/资源：%s vs %s，我方 %d / 敌方 %d，资源点 %d → %s"),
			*PlayerFaction, *EnemyFaction, PlayerUnits.Num(), EnemyUnits.Num(), ResourceNodes.Num(),
			(bConfigOk && bCountOk && bResourcesOk) ? TEXT("通过") : TEXT("失败"));
		UE_LOG(LogTemp, Log, TEXT("[自检] P2 地图目录：%d 张，当前=%s(%s)，资源点 %d → %s"),
			CombatMapData::GetMaps().Num(), *CombatMapData::GetMap(MapId).Name, *MapId,
			CombatMapData::GetMap(MapId).Resources.Num(), bMapOk ? TEXT("通过") : TEXT("失败"));
		UE_LOG(LogTemp, Log, TEXT("[自检] P2 AI 集结：开局进攻=%s（期望 false）→ %s"),
			IsEnemyAttacking() ? TEXT("true") : TEXT("false"),
			IsEnemyAttacking() ? TEXT("失败") : TEXT("通过"));
	}

	ACombatUnit* Friendly = PlayerUnits.Num() > 0 ? PlayerUnits[0].Get() : nullptr;
	ACombatUnit* Enemy = EnemyUnits.Num() > 0 ? EnemyUnits[0].Get() : nullptr;

	if (!IsValid(Friendly) || !IsValid(Enemy))
	{
		UE_LOG(LogTemp, Error, TEXT("[自检] 失败：找不到双方单位"));
		return;
	}

	// ---- 用例 1：点空地，应当不产生攻击目标 ----
	{
		FHitResult Hit;
		// 从高空垂直向下打到一块远离所有单位的空地上
		const FVector EmptyGround(0.0f, 0.0f, 0.0f);
		const bool bHit = World->LineTraceSingleByObjectType(Hit,
			EmptyGround + FVector(0.0f, 0.0f, 1000.0f),
			EmptyGround - FVector(0.0f, 0.0f, 1000.0f),
			FCollisionObjectQueryParams(ECC_Pawn));

		const bool bIsCombatUnit = bHit && Cast<ACombatUnit>(Hit.GetActor()) != nullptr;
		UE_LOG(LogTemp, Log, TEXT("[自检] 用例1 点空地：命中单位=%s（期望 false）→ %s"),
			bIsCombatUnit ? TEXT("是") : TEXT("否"),
			bIsCombatUnit ? TEXT("失败") : TEXT("通过"));
	}

	// ---- 用例 2：点自己人，阵营比较应判定为「非敌对」→ 走移动 ----
	{
		const bool bIsEnemy = Friendly->IsEnemyOf(Friendly);
		UE_LOG(LogTemp, Log, TEXT("[自检] 用例2 点自己人：IsEnemyOf=%s（期望 false）→ %s"),
			bIsEnemy ? TEXT("true") : TEXT("false"),
			bIsEnemy ? TEXT("失败") : TEXT("通过"));
	}

	// ---- 用例 3：点敌人，应判定为敌对并成功设置攻击目标 ----
	{
		const bool bIsEnemy = Friendly->IsEnemyOf(Enemy);

		Friendly->SetAttackTarget(Enemy);
		const bool bTargetSet = (Friendly->GetAttackTarget() == Enemy);

		UE_LOG(LogTemp, Log, TEXT("[自检] 用例3 点敌人：IsEnemyOf=%s（期望 true）, 已设目标=%s → %s"),
			bIsEnemy ? TEXT("true") : TEXT("false"),
			bTargetSet ? TEXT("是") : TEXT("否"),
			(bIsEnemy && bTargetSet) ? TEXT("通过") : TEXT("失败"));

		// 清掉，避免影响后续自动交火的观测
		Friendly->ClearAttackTarget();
	}

	// ---- 用例 4：工程师拒绝攻击 ----
	{
		ACombatUnit* Engineer = nullptr;
		for (const TObjectPtr<ACombatUnit>& UnitPtr : PlayerUnits)
		{
			if (IsValid(UnitPtr.Get()) && UnitPtr->GetAssetCode().EndsWith(TEXT("_INF_002")))
			{
				Engineer = UnitPtr.Get();
				break;
			}
		}

		if (Engineer)
		{
			const bool bCanAttack = Engineer->CanAttack();
			Engineer->SetAttackTarget(Enemy);
			const bool bTargetSet = (Engineer->GetAttackTarget() == Enemy);

			UE_LOG(LogTemp, Log, TEXT("[自检] 用例4 工程师（不可攻击）：CanAttack=%s（期望 false）, 已设目标=%s（期望 否）→ %s"),
				bCanAttack ? TEXT("true") : TEXT("false"),
				bTargetSet ? TEXT("是") : TEXT("否"),
				(!bCanAttack && !bTargetSet) ? TEXT("通过") : TEXT("失败"));
		}
	}

	// ---- 用例 5：经济与训练扣费 ----
	{
		const int32 Before = GetFactionGold(PlayerFaction);
		const int32 Cost = GetInfantryCost(PlayerFaction, 0);
		const bool bTrained = TryTrainInfantry(PlayerFaction, 0);
		const int32 After = GetFactionGold(PlayerFaction);
		const bool bCostOk = bTrained && After == Before - Cost && GetFactionQueueCount(PlayerFaction) > 0;
		UE_LOG(LogTemp, Log, TEXT("[自检] 用例5 步兵入队扣费：%d → %d，造价 %d，队列 %d → %s"),
			Before, After, Cost, GetFactionQueueCount(PlayerFaction), bCostOk ? TEXT("通过") : TEXT("失败"));
	}

	// ---- 用例 6：矿脉可采空 ----
	{
		if (ResourceNodes.Num() > 0)
		{
			AResourceNode* Node = ResourceNodes[0].Get();
			const int32 Before = Node->GetRemainingAmount();
			const int32 Harvested = Node->Harvest(100);
			const bool bHarvestOk = Harvested == 100 && Node->GetRemainingAmount() == Before - 100;
			UE_LOG(LogTemp, Log, TEXT("[自检] 用例6 采矿：%s 剩余 %d → %d，采出 %d → %s"),
				*Node->GetDisplayName(), Before, Node->GetRemainingAmount(), Harvested,
				bHarvestOk ? TEXT("通过") : TEXT("失败"));
		}
	}

	// ---- 用例 7：暂停状态切换 ----
	{
		APlayerController* PC = World->GetFirstPlayerController();
		bool bPaused = false;
		bool bResumed = false;
		if (PC)
		{
			PC->SetPause(true);
			bPaused = PC->IsPaused();
			PC->SetPause(false);
			bResumed = !PC->IsPaused();
		}
		const bool bPauseOk = bPaused && bResumed;
		UE_LOG(LogTemp, Log, TEXT("[自检] P2 暂停/继续：暂停后=%s，继续后=%s → %s"),
			bPaused ? TEXT("true") : TEXT("false"),
			bResumed ? TEXT("true") : TEXT("false"),
			bPauseOk ? TEXT("通过") : TEXT("失败"));
	}

	UE_LOG(LogTemp, Log, TEXT("[自检] 建造时间：基础 %.1fs / 工程师 %.1fs / 特种兵 %.1fs"),
		GetInfantryTrainDuration(0), GetInfantryTrainDuration(1), GetInfantryTrainDuration(2));

	UE_LOG(LogTemp, Log, TEXT("=== 指令判定自检结束 ==="));
}

void APrototypeGameMode::LogSurvivors(const FString& PhaseLabel) const
{
	int32 PlayerAlive = 0;
	int32 EnemyAlive = 0;
	int32 PlayerHpTotal = 0;
	int32 EnemyHpTotal = 0;

	for (const TObjectPtr<ACombatUnit>& UnitPtr : PlayerUnits)
	{
		const ACombatUnit* Unit = UnitPtr.Get();
		if (IsValid(Unit) && !Unit->IsDead())
		{
			++PlayerAlive;
			PlayerHpTotal += Unit->GetCurrentHp();
		}
	}

	for (const TObjectPtr<ACombatUnit>& UnitPtr : EnemyUnits)
	{
		const ACombatUnit* Unit = UnitPtr.Get();
		if (IsValid(Unit) && !Unit->IsDead())
		{
			++EnemyAlive;
			EnemyHpTotal += Unit->GetCurrentHp();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[战斗] === %s === 我方 %s 存活 %d (总 HP %d) / 敌方 %s 存活 %d (总 HP %d)"),
		*PhaseLabel, *PlayerFaction, PlayerAlive, PlayerHpTotal, *EnemyFaction, EnemyAlive, EnemyHpTotal);
}

void APrototypeGameMode::AutoEngage()
{
	auto PairUp = [](TArray<TObjectPtr<ACombatUnit>>& Attackers,
		TArray<TObjectPtr<ACombatUnit>>& Defenders)
	{
		for (int32 Index = 0; Index < Attackers.Num() && Defenders.Num() > 0; ++Index)
		{
			ACombatUnit* Attacker = Attackers[Index].Get();
			ACombatUnit* Target = Defenders[Index % Defenders.Num()].Get();
			if (IsValid(Attacker) && IsValid(Target) && !Attacker->IsDead() && !Target->IsDead())
			{
				Attacker->SetAttackTarget(Target);
			}
		}
	};

	PairUp(PlayerUnits, EnemyUnits);
	PairUp(EnemyUnits, PlayerUnits);

	UE_LOG(LogTemp, Log, TEXT("APrototypeGameMode::AutoEngage - 我方 %d / 敌方 %d 已进入交战"),
		PlayerUnits.Num(), EnemyUnits.Num());
}
