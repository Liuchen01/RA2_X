#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PrototypeGameMode.generated.h"

class ACombatUnit;
class AResourceNode;
class AStaticMeshActor;

/** 一条排队中的步兵生产任务 */
struct FQueuedInfantryProduction
{
	int32 Tier = 0;
	float RemainingSeconds = 0.0f;
	float TotalSeconds = 1.0f;
};

/** 一台采矿车的当前采集状态 */
struct FHarvesterState
{
	TWeakObjectPtr<AResourceNode> Target;
	int32 Cargo = 0;
	float ExtractionAccumulator = 0.0f;
	bool bAutoHarvest = true;
};

/** 通用生产任务：任何资产 Code 都走同一队列 */
struct FQueuedProduction
{
	FString AssetCode;
	float RemainingSeconds = 0.0f;
	float TotalSeconds = 1.0f;
};

/** 建筑记录 */
struct FBuildingRecord
{
	TWeakObjectPtr<ACombatUnit> Actor;
	FString AssetCode;
	bool bComplete = false;
	float RemainingSeconds = 0.0f;
	float TotalSeconds = 0.0f;
};

/** 建造栏选项 */
struct FBuildOption
{
	FString AssetCode;
	FString Name;
	int32 Cost = 0;
	float BuildSeconds = 0.0f;
	FString RequiredBuilding;
};

/**
 * 战斗原型关卡规则。
 *
 * 红警式对局：全兵种生产、基地建筑、电力、采矿车、建筑放置与 AI。
 * 美术仍使用可辨识的程序化方块，玩法数据来自 MenuData / UnitCombatStats。
 */
UCLASS()
class APrototypeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APrototypeGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** 当前对局是否已结束 */
	bool IsMatchOver() const { return bMatchOver; }

	/** 对局结束时玩家是否获胜 */
	bool DidPlayerWin() const { return bPlayerWon; }

	const FString& GetPlayerFaction() const { return PlayerFaction; }
	const FString& GetEnemyFaction() const { return EnemyFaction; }
	const FString& GetMapId() const { return MapId; }
	FString GetMapName() const;
	int32 GetStartMoney() const { return StartMoney; }

	/** 重开时复用当前地图、阵营与资金配置；不携带读档参数 */
	FString GetMatchOptions() const;

	/** AI 是否已从集结转入进攻 */
	bool IsEnemyAttacking() const;

	/** 指定阵营当前黄金 */
	int32 GetFactionGold(const FString& FactionId) const;

	/** 指定阵营当前采矿速率，用于 HUD 估算显示 */
	int32 GetFactionIncome(const FString& FactionId) const;

	/** 通用生产队首名称，供 HUD 显示 */
	FString GetFactionGenericQueueName(const FString& FactionId) const;

	/** 玩家建造中的建筑数量与进度，供 HUD 显示 */
	int32 GetPlayerBuildingCount() const;
	float GetPlayerBuildingProgress() const;

	/** 地图上尚未采空的矿脉数量 */
	int32 GetRemainingResourceNodeCount() const;

	/** 指定阵营存活采矿车数量 */
	int32 GetMiningVehicleCount(const FString& FactionId) const;

	/** 指定阵营的存活单位数 */
	int32 GetAliveCount(const FString& FactionId) const;

	/** 基础步兵资产 Code，例如 CN_INF_001 */
	static FString GetBasicInfantryCode(const FString& FactionId);

	/** 0=基础步兵 1=工程师 2=特种兵 */
	static FString GetInfantryCode(const FString& FactionId, int32 Tier);

	/** 入队并扣费；实际出兵由 UpdateProduction 计时完成。玩家和 AI 共用 */
	bool TryTrainInfantry(const FString& FactionId, int32 Tier);

	/** 每档步兵的建造时间：基础 1s / 工程师 2s / 特种兵 5s */
	static float GetInfantryTrainDuration(int32 Tier);

	/** 当前阵营队列中的任务数 */
	int32 GetFactionQueueCount(const FString& FactionId) const;

	/** 当前阵营队首剩余时间；无队列返回 0 */
	float GetFactionQueueRemaining(const FString& FactionId) const;

	/** 当前阵营队首的兵种档位；无队列返回 INDEX_NONE */
	int32 GetFactionQueueTier(const FString& FactionId) const;

	/** 通用生产队列信息，供 HUD 显示载具 / 空军 */
	int32 GetFactionGenericQueueCount(const FString& FactionId) const;
	float GetFactionGenericQueueRemaining(const FString& FactionId) const;
	FString GetFactionGenericQueueCode(const FString& FactionId) const;

	/** 指定阵营某档步兵的造价 */
	int32 GetInfantryCost(const FString& FactionId, int32 Tier) const;

	/** 玩家按 1/2/3 时调用 */
	void TryTrainPlayerInfantry(int32 Tier);

	/** 通用生产：任何单位 Code */
	bool TryTrainUnit(const FString& FactionId, const FString& AssetCode);

	/** 资产查询 */
	static int32 GetAssetCost(const FString& AssetCode);
	static int32 GetAssetHp(const FString& AssetCode);
	static FString GetAssetName(const FString& AssetCode);
	static FString GetAssetRole(const FString& AssetCode);
	static FString GetRequiredBuildingFor(const FString& AssetCode);
	static int32 GetBuildingPowerOutput(const FString& AssetCode);
	static int32 GetBuildingPowerUse(const FString& AssetCode);
	static int32 GetUnitPopulation(const FString& AssetCode);

	/** 玩家训练是否成功，用于 HUD 反馈 */
	bool DidLastPlayerTrainSucceed() const { return bLastPlayerTrainSucceeded; }
	FString GetLastPlayerTrainMessage() const { return LastPlayerTrainMessage; }

	/** 当前可生产单位 / 建筑 */
	TArray<FBuildOption> GetPlayerBuildOptions() const;
	TArray<FBuildOption> GetPlayerBuildingOptions() const;

	/** 玩家请求建造一项资产 */
	bool TryBuildPlayerAsset(const FString& AssetCode);

	/** 电力 / 人口 */
	int32 GetPlayerPower() const;
	int32 GetPlayerPowerCapacity() const;
	int32 GetPlayerPopulation() const;
	int32 GetPlayerPopulationCap() const;

	/** 已完工建筑查询 */
	bool HasCompletedBuilding(const FString& FactionId, const FString& AssetCode) const;
	bool HasBuildingRole(const FString& FactionId, const FString& RoleKeyword) const;

	/** 某阵营电力；不足时生产减速 */
	int32 GetFactionPower(const FString& FactionId) const;
	int32 GetFactionPowerCapacity(const FString& FactionId) const;
	int32 GetFactionPowerUse(const FString& FactionId) const;

	/** 存档 / 读档 */
	bool ExportSaveState(FString& OutJson) const;
	bool ImportSaveState(const FString& Json);

	/** 战斗内快捷存档：写入 MenuStore 槽位并保存完整局面 JSON */
	bool SaveMatchToSlot(int32 SlotIndex, const FString& CampaignName, const FString& FactionLabel);
	static bool LoadMatchStateFromSlot(int32 SlotIndex, FString& OutJson);

	/** 建筑放置 */
	bool IsPlacingBuilding() const { return !PendingBuildingCode.IsEmpty(); }
	const FString& GetPendingBuildingCode() const { return PendingBuildingCode; }
	bool TryPlacePendingBuilding(const FVector& Location);
	void CancelBuildingPlacement();

	/** 玩家左键点矿脉：让选中的采矿车前往采集 */
	void CommandHarvest(ACombatUnit* Unit, AResourceNode* Node);

	/** 玩家手动移动采矿车时取消自动采矿，直到再次点矿脉 */
	void ClearHarvestOrder(ACombatUnit* Unit);

	/** 是否为通用采矿车 */
	static bool IsMiningVehicle(const ACombatUnit* Unit);

protected:
	/** 解析 ?PlayerFaction=CN?EnemyFaction=US?StartMoney=10000 */
	void ParseMatchConfig();

	/** 搭地面 + 光照 + 基地 + 资源点 */
	void BuildEnvironment();

	/** 用 8×8 块不同灰度的扁方块拼出棋盘格地面（不用贴图） */
	void BuildCheckerGround(UWorld* World, const FActorSpawnParameters& SpawnParams);

	/** 在地面上画网格线与中线，只画一次 */
	void DrawGroundGrid();

	/** 把俯视相机拉近并压好俯角，让整个战场进画面 */
	void SetupCamera();

	/** 生成双方固定基地 */
	void BuildBases(UWorld* World, const FActorSpawnParameters& SpawnParams);

	/** 按地图数据生成多片矿脉 */
	void BuildResourceNodes(UWorld* World, const FActorSpawnParameters& SpawnParams);

	/** 按配置生成双方步兵与采矿车 */
	void SpawnArmies();

	/** 生成一个战斗单位并初始化 */
	ACombatUnit* SpawnUnit(const FString& AssetCode, const FString& FactionId,
		const FVector& Location, const FRotator& Rotation);

	/** 在所属基地附近生成训练完成的步兵 */
	ACombatUnit* SpawnTrainedUnit(const FString& FactionId, int32 Tier);

	/** 推进双方生产队列，完成时出兵 */
	void UpdateProduction(float DeltaSeconds);

	/** 开局只选中步兵，避免玩家还没操作就看到全选状态 */
	void AutoSelectPlayerUnits();

	/** 逐帧推进采矿车：去矿脉、装矿、回基地卸货 */
	void UpdateHarvesting(float DeltaSeconds);

	/** 每帧推进建筑建造与工程师维修 */
	void UpdateBuildings(float DeltaSeconds);

	/** 刷新玩家可用建造列表 */
	void RebuildBuildOptions();

	/** 敌方经济 / 建造树 / 生产 AI */
	void UpdateEnemyEconomy();
	bool TryBuildAIBuilding(const FString& AssetCode);

	/** 找到离指定位置最近的未采空矿脉 */
	AResourceNode* FindNearestResourceNode(const FVector& Location) const;

	/** AI 在开战前围绕集结点集结 */
	void RallyEnemyUnits();

	/** 到达集结时间或玩家逼近时，AI 才转入进攻 */
	bool ShouldEnemyAttack() const;

	/** 敌方 AI：寻找最近的玩家单位并攻击 */
	void AssignEnemyTargets();

	/** 检查一方是否全灭，并记录胜负 */
	void CheckMatchEnd();

	/** 资源点颜色 / 基地颜色 */
	static FLinearColor FactionColor(const FString& FactionId);

	/**
	 * -combatshot 开发开关：等场景搭好后自动截图再退出。
	 */
	void ScheduleCombatScreenshot();

	/** 让双方自动交火（仅截图用） */
	void AutoEngage();

	/** 把当前双方存活数与总血量打进日志 */
	void LogSurvivors(const FString& PhaseLabel) const;

	/** -combattest 自检：配置、编队、经济与指令判定 */
	void RunCommandSelfTest();

	/** 地面 Actor，便于后续清理 */
	UPROPERTY()
	TObjectPtr<AActor> GroundActor;

	/** 是否已经搭过场景，防止重复执行 */
	bool bSceneBuilt = false;

	/** 棋盘格地面覆盖半径，供 DrawGroundGrid 对齐 */
	float GroundGridHalfExtent = 0.0f;

	/** 棋盘格单格边长，供 DrawGroundGrid 对齐 */
	float GroundGridTileSize = 0.0f;

	/** 场景里生成的全部战斗单位 */
	UPROPERTY()
	TArray<TObjectPtr<ACombatUnit>> SpawnedUnits;

	/** 双方单位，便于 AI 与结算统计 */
	UPROPERTY()
	TArray<TObjectPtr<ACombatUnit>> PlayerUnits;

	UPROPERTY()
	TArray<TObjectPtr<ACombatUnit>> EnemyUnits;

	/** 地图矿脉 */
	UPROPERTY()
	TArray<TObjectPtr<AResourceNode>> ResourceNodes;

	/** 双方采矿车状态；用裸指针做键避免 TMap 对弱指针键的哈希限制 */
	TMap<ACombatUnit*, FHarvesterState> HarvesterStates;

	/** 双方基地视觉 */
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> BaseActors;

	/** 阵营黄金 */
	TMap<FString, int32> FactionGold;

	/** 每阵营一个顺序生产队列 */
	TMap<FString, TArray<FQueuedInfantryProduction>> ProductionQueues;

	/** 通用生产队列 */
	TMap<FString, TArray<FQueuedProduction>> GenericQueues;

	/** 建筑记录 */
	TArray<FBuildingRecord> Buildings;

	/** 玩家建造列表缓存 */
	TArray<FBuildOption> PlayerBuildOptions;
	TArray<FBuildOption> PlayerBuildingOptions;

	/** 等待放置的建筑 */
	FString PendingBuildingCode;

	/** 可序列化的存档状态；存档槽位索引与元数据在 MenuStore */
	UPROPERTY()
	FString LastSaveJson;

	/** 玩家电力 / 人口缓存 */
	mutable int32 CachedPower = 0;
	mutable int32 CachedPowerCapacity = 0;
	mutable int32 CachedPopulation = 0;
	mutable int32 CachedPopulationCap = 0;

	/** 读档时由 URL 传入的待恢复存档文件 */
	FString PendingLoadJson;

	/** 从 URL 解析出的对局配置 */
	FString PlayerFaction = TEXT("CN");
	FString EnemyFaction = TEXT("RU");
	FString MapId = TEXT("Crossroads");
	int32 StartMoney = 10000;

	/** -combattest 模式：跳过 AI 与胜负推进，只跑自检 */
	bool bCombatTestMode = false;

	/** 结算状态 */
	bool bMatchOver = false;
	bool bPlayerWon = false;

	/** 经济 / AI / 胜负检查节流 */
	double NextEconomyTickTime = 0.0;
	double NextAiThinkTime = 0.0;
	double NextMatchCheckTime = 0.0;
	double NextEnemyProductionTime = 0.0;
	double EnemyAttackTime = 0.0;
	double NextEnemyRallyTime = 0.0;

	/** HUD 训练反馈 */
	bool bLastPlayerTrainSucceeded = false;
	FString LastPlayerTrainMessage;
};