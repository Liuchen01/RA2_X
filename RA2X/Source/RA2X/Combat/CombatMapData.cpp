#include "CombatMapData.h"

namespace
{
	TArray<FCombatMapInfo> BuildMaps()
	{
		TArray<FCombatMapInfo> Maps;

		// 1. 中央十字：三类资源围绕中心，路线最直观，作为默认图。
		{
			FCombatMapInfo Map;
			Map.Id = TEXT("Crossroads");
			Map.Name = TEXT("中央十字");
			Map.En = TEXT("CROSSROADS");
			Map.Description = TEXT("多片矿脉分布在双方之间，矿车往返采集，正面接敌。");
			Map.PlayerBase = FVector(-1100.0f, -900.0f, 80.0f);
			Map.EnemyBase = FVector(-1100.0f, 900.0f, 80.0f);
			Map.PlayerSpawnCenter = FVector(0.0f, -900.0f, 100.0f);
			Map.EnemySpawnCenter = FVector(0.0f, 900.0f, 100.0f);
			Map.PlayerRally = FVector(-700.0f, -650.0f, 0.0f);
			Map.EnemyRally = FVector(-700.0f, 650.0f, 0.0f);
			Map.Resources = {
				{ EResourceKind::GoldOre, FVector(-1450.0f, -700.0f, 0.0f) },
				{ EResourceKind::GoldOre, FVector(-700.0f, -300.0f, 0.0f) },
				{ EResourceKind::GoldOre, FVector(-500.0f, 0.0f, 0.0f) },
				{ EResourceKind::GemOre, FVector(350.0f, -500.0f, 0.0f) },
				{ EResourceKind::GemOre, FVector(900.0f, -200.0f, 0.0f) },
				{ EResourceKind::GemOre, FVector(650.0f, 650.0f, 0.0f) },
				{ EResourceKind::OilField, FVector(-1450.0f, 700.0f, 0.0f) },
				{ EResourceKind::OilField, FVector(-700.0f, 300.0f, 0.0f) },
				{ EResourceKind::OilField, FVector(350.0f, 500.0f, 0.0f) }
			};
			Maps.Add(Map);
		}

		// 2. 双峰矿带：资源沿中轴错开，双方都要先横向展开再争夺。
		{
			FCombatMapInfo Map;
			Map.Id = TEXT("Ridge");
			Map.Name = TEXT("双峰矿带");
			Map.En = TEXT("TWIN RIDGE");
			Map.Description = TEXT("矿脉沿中轴错开，先展开采矿再争夺中间矿区。");
			Map.PlayerBase = FVector(-1050.0f, -1000.0f, 80.0f);
			Map.EnemyBase = FVector(-1050.0f, 1000.0f, 80.0f);
			Map.PlayerSpawnCenter = FVector(-100.0f, -900.0f, 100.0f);
			Map.EnemySpawnCenter = FVector(-100.0f, 900.0f, 100.0f);
			Map.PlayerRally = FVector(-650.0f, -700.0f, 0.0f);
			Map.EnemyRally = FVector(-650.0f, 700.0f, 0.0f);
			Map.Resources = {
				{ EResourceKind::GoldOre, FVector(-1400.0f, -800.0f, 0.0f) },
				{ EResourceKind::GoldOre, FVector(-900.0f, -450.0f, 0.0f) },
				{ EResourceKind::GoldOre, FVector(-150.0f, 0.0f, 0.0f) },
				{ EResourceKind::GemOre, FVector(250.0f, -550.0f, 0.0f) },
				{ EResourceKind::GemOre, FVector(700.0f, -250.0f, 0.0f) },
				{ EResourceKind::GemOre, FVector(1100.0f, 250.0f, 0.0f) },
				{ EResourceKind::OilField, FVector(-1400.0f, 800.0f, 0.0f) },
				{ EResourceKind::OilField, FVector(-900.0f, 450.0f, 0.0f) },
				{ EResourceKind::OilField, FVector(250.0f, 550.0f, 0.0f) }
			};
			Maps.Add(Map);
		}

		return Maps;
	}
}

const TArray<FCombatMapInfo>& CombatMapData::GetMaps()
{
	static const TArray<FCombatMapInfo> Maps = BuildMaps();
	return Maps;
}

const FCombatMapInfo& CombatMapData::GetMap(const FString& MapId)
{
	const TArray<FCombatMapInfo>& Maps = GetMaps();

	for (const FCombatMapInfo& Map : Maps)
	{
		if (Map.Id == MapId)
		{
			return Map;
		}
	}

	return Maps[0];
}