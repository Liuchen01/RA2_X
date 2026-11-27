#pragma once

#include "CoreMinimal.h"
#include "ResourceNode.h"

/** 地图里的一个资源点。 */
struct FCombatMapResourceSpawn
{
	EResourceKind Kind = EResourceKind::GoldOre;
	FVector Location = FVector::ZeroVector;
};

/**
 * 一张步兵对战地图的数据定义。
 *
 * 目前所有地图共用一个 LVL_CombatPrototype 宿主，布局由这里驱动；
 * 新增地图只需要追加一条定义，不需要复制关卡或改 GameMode。
 */
struct FCombatMapInfo
{
	FString Id;
	FString Name;
	FString En;
	FString Description;

	FVector PlayerBase = FVector::ZeroVector;
	FVector EnemyBase = FVector::ZeroVector;
	FVector PlayerSpawnCenter = FVector::ZeroVector;
	FVector EnemySpawnCenter = FVector::ZeroVector;
	FVector PlayerRally = FVector::ZeroVector;
	FVector EnemyRally = FVector::ZeroVector;

	TArray<FCombatMapResourceSpawn> Resources;
};

namespace CombatMapData
{
	/** 当前可玩的全部步兵地图。新增地图直接追加到这里。 */
	const TArray<FCombatMapInfo>& GetMaps();

	/** 按 MapId 查地图；无效 Id 回退到第一张，保证对局永远有布局。 */
	const FCombatMapInfo& GetMap(const FString& MapId);
}