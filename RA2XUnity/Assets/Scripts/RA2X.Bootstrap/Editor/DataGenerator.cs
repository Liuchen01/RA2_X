using RA2X.Core;
using System.Collections.Generic;
using System.IO;
using RA2X.Data;
using UnityEditor;
using UnityEngine;

namespace RA2X.Bootstrap.Editor
{
    /// <summary>
    /// 按 docs/01-产品与设计/游戏设计概要.md 生成 42 项资产、3 个阵营、2 张地图，
    /// 并写出 AssetCatalog。数值为「分类基线 × 阵营系数」后的终值。
    /// 菜单：RA2X → Generate → All Data
    /// </summary>
    public static class DataGenerator
    {
        private const string DataRoot = "Assets/Data";
        private const string AssetsRoot = DataRoot + "/Assets";
        private const string FactionRoot = DataRoot + "/Factions";
        private const string MapRoot = DataRoot + "/Maps";
        private const string ResourcesRoot = "Assets/Resources";

        private struct Row
        {
            public string code;
            public string name;
            public string role;
            public AssetCategory cat;
            public int cost;
            public int damage;
            public int hp;
            public float range;
            public float fireInterval;
            public float moveSpeed;
            public int population;
            public int powerDrain;
            public int powerSupply;
            public float buildSeconds;
            public float radius;
            public string[] prereq;
        }

        [MenuItem("RA2X/Generate/All Data")]
        public static void GenerateAll()
        {
            EnsureFolders();

            var allAssets = new List<AssetDefinition>();
            allAssets.AddRange(GenerateFaction(FactionId.CN, 1.00f, 1.00f));
            allAssets.AddRange(GenerateFaction(FactionId.US, 0.95f, 1.05f));
            allAssets.AddRange(GenerateFaction(FactionId.RU, 1.15f, 0.95f));
            allAssets.AddRange(GenerateGeneric());

            var factions = GenerateFactions();
            var maps = GenerateMaps();
            WriteCatalog(allAssets, factions, maps);

            AssetDatabase.Refresh();
            Debug.Log($"[DataGenerator] 生成完成：{allAssets.Count} 项资产（应为 42），{factions.Count} 个阵营，{maps.Count} 张地图");
        }

        private static void EnsureFolders()
        {
            string[] folders =
            {
                DataRoot, AssetsRoot, FactionRoot, MapRoot, ResourcesRoot,
                AssetsRoot + "/CN", AssetsRoot + "/US", AssetsRoot + "/RU", AssetsRoot + "/Generic"
            };
            foreach (var f in folders)
            {
                if (!Directory.Exists(f)) Directory.CreateDirectory(f);
            }
        }

        // ---------- 三阵营：步兵 3 + 载具 3 + 建筑 3 + 防御 2 = 11 ----------

        private static List<AssetDefinition> GenerateFaction(FactionId faction, float hpMul, float spdMul)
        {
            string f = FactionIds.ToCode(faction);
            var rows = new List<Row>();

            // 步兵：HP 125/90/220，移速 3.5，射程 5/0/6，间隔 0.8/-/0.5，训练 1/2/5
            rows.Add(Inf(f + "_INF_001", InfantryName(faction, 1), "基础步兵", 100, 12, ScaleHp(125, hpMul), 5f, 0.8f, ScaleSpd(3.5f, spdMul), 1f, 1));
            rows.Add(Inf(f + "_INF_002", "工程师", "工程师", EngineerCost(faction), 0, ScaleHp(90, hpMul), 0f, 0f, ScaleSpd(3.5f, spdMul), 2f, 1));
            rows.Add(Inf(f + "_INF_003", InfantryName(faction, 3), "特种兵", SpecCost(faction), SpecDamage(faction), ScaleHp(220, hpMul), 6f, 0.5f, ScaleSpd(3.5f, spdMul), 5f, 1));

            // 载具：HP 600/450/380，移速 4.0/4.6/5.0，射程 6.5/6.0/5.5，间隔 1.2/1.0/0.8，训练 4
            rows.Add(Veh(f + "_VEH_001", VehicleName(faction, 1), "主战坦克", MBTCost(faction), MBTDamage(faction), ScaleHp(600, hpMul), 6.5f, 1.2f, ScaleSpd(4.0f, spdMul)));
            rows.Add(Veh(f + "_VEH_002", VehicleName(faction, 2), "轻型坦克", LightCost(faction), LightDamage(faction), ScaleHp(450, hpMul), 6.0f, 1.0f, ScaleSpd(4.6f, spdMul)));
            rows.Add(Veh(f + "_VEH_003", VehicleName(faction, 3), "步战车", IfvCost(faction), IfvDamage(faction), ScaleHp(380, hpMul), 5.5f, 0.8f, ScaleSpd(5.0f, spdMul)));

            // 建筑：兵营 / 战车工厂 / 雷达，HP 800/1000/800，耗电 20/40/30，建造 7
            rows.Add(Bld(f + "_BLD_001", "兵营", BarracksCost(faction), 800, 20, 7f, new[] { "GEN_BLD_001" }));
            rows.Add(Bld(f + "_BLD_002", "战车工厂", FactoryCost(faction), faction == FactionId.RU ? 1100 : 1000, 40, 7f, new[] { f + "_BLD_001" }));
            rows.Add(Bld(f + "_BLD_003", "雷达", RadarCost(faction), 800, 30, 7f, new[] { f + "_BLD_002" }));

            // 防御：机枪堡 / 城墙，建造 5
            rows.Add(Def(f + "_DEF_001", "机枪堡", MgNestCost(faction), MgNestDamage(faction), faction == FactionId.US ? 550 : (faction == FactionId.RU ? 650 : 600), 5f, new[] { f + "_BLD_001" }));
            rows.Add(Def(f + "_DEF_002", "城墙", 200, 0, faction == FactionId.RU ? 550 : 500, 5f, new[] { f + "_BLD_001" }));

            return WriteRows(rows, faction);
        }

        // ---------- 通用 9 项 ----------
        private static List<AssetDefinition> GenerateGeneric()
        {
            var rows = new List<Row>
            {
                new Row { code="GEN_BLD_001", name="建造中心", role="基地核心", cat=AssetCategory.Building, cost=3000, hp=1500, buildSeconds=7f, radius=2.5f, prereq=new string[0] },
                new Row { code="GEN_BLD_002", name="矿石精炼厂", role="矿车卸货点", cat=AssetCategory.Building, cost=2000, hp=1000, powerDrain=30, buildSeconds=7f, radius=2.5f, prereq=new[]{"GEN_BLD_001"} },
                new Row { code="GEN_BLD_004", name="桥梁控制站", role="地图机制", cat=AssetCategory.Building, cost=1000, hp=600, buildSeconds=7f, radius=2.5f, prereq=new string[0] },
                new Row { code="GEN_BLD_005", name="火力发电厂", role="基础供电", cat=AssetCategory.Building, cost=800, hp=750, powerSupply=100, buildSeconds=7f, radius=2.5f, prereq=new[]{"GEN_BLD_001"} },
                new Row { code="GEN_BLD_006", name="核能发电厂", role="高级供电", cat=AssetCategory.Building, cost=2000, hp=900, powerSupply=250, buildSeconds=7f, radius=2.5f, prereq=new[]{"GEN_BLD_004"} },
                new Row { code="GEN_VEH_001", name="采矿车", role="经济单位", cat=AssetCategory.Vehicle, cost=1400, hp=400, moveSpeed=3.0f, population=1, buildSeconds=4f, radius=1.2f, prereq=new[]{"GEN_BLD_002"} },
                new Row { code="GEN_NEU_001", name="民用建筑群", role="中立可驻守", cat=AssetCategory.Neutral, cost=-1, hp=800, radius=2.5f, prereq=new string[0] },
                new Row { code="GEN_NEU_002", name="油井", role="中立资源点", cat=AssetCategory.Neutral, cost=-1, hp=500, radius=2.5f, prereq=new string[0] },
                new Row { code="GEN_FX_001", name="通用爆炸特效包", role="特效", cat=AssetCategory.Effect, cost=-1, hp=-1, prereq=new string[0] }
            };
            return WriteRows(rows, FactionId.GEN);
        }

        // ---------- 数值辅助 ----------
        private static int ScaleHp(int baseHp, float mul) => Mathf.RoundToInt(baseHp * mul);
        private static float ScaleSpd(float baseSpd, float mul) => Mathf.Round(baseSpd * mul * 100f) / 100f;

        private static string InfantryName(FactionId f, int idx)
        {
            switch (f)
            {
                case FactionId.CN: return idx == 1 ? "解放军" : "南国利剑";
                case FactionId.US: return idx == 1 ? "美国大兵" : "海豹";
                default: return idx == 1 ? "俄罗斯战士" : "格鲁乌";
            }
        }
        private static int EngineerCost(FactionId f) => f == FactionId.CN ? 400 : 500;
        private static int SpecCost(FactionId f) => f == FactionId.CN ? 1200 : (f == FactionId.US ? 1000 : 1100);
        private static int SpecDamage(FactionId f) => f == FactionId.CN ? 55 : (f == FactionId.US ? 45 : 50);

        private static string VehicleName(FactionId f, int idx)
        {
            if (idx == 1) return f == FactionId.CN ? "99 式" : (f == FactionId.US ? "M1A2 艾布拉姆斯" : "T-90");
            if (idx == 2) return f == FactionId.CN ? "96 式" : (f == FactionId.US ? "M10 布克" : "T-72B3");
            return f == FactionId.CN ? "ZBD-04" : (f == FactionId.US ? "布雷德利" : "BMPT 终结者");
        }
        private static int MBTCost(FactionId f) => f == FactionId.CN ? 900 : (f == FactionId.US ? 1000 : 950);
        private static int MBTDamage(FactionId f) => f == FactionId.CN ? 70 : (f == FactionId.US ? 80 : 75);
        private static int LightCost(FactionId f) => f == FactionId.CN ? 700 : (f == FactionId.US ? 750 : 720);
        private static int LightDamage(FactionId f) => f == FactionId.CN ? 55 : (f == FactionId.US ? 58 : 56);
        private static int IfvCost(FactionId f) => f == FactionId.CN ? 800 : (f == FactionId.US ? 800 : 1100);
        private static int IfvDamage(FactionId f) => f == FactionId.CN ? 45 : (f == FactionId.US ? 45 : 55);

        private static int BarracksCost(FactionId f) => 500;
        private static int FactoryCost(FactionId f) => 2000;
        private static int RadarCost(FactionId f) => f == FactionId.US ? 1200 : 1000;
        private static int MgNestCost(FactionId f) => f == FactionId.RU ? 450 : 400;
        private static int MgNestDamage(FactionId f) => f == FactionId.RU ? 22 : 20;

        private static Row Inf(string code, string name, string role, int cost, int dmg, int hp,
            float range, float interval, float spd, float build, int pop)
        {
            return new Row
            {
                code = code, name = name, role = role, cat = AssetCategory.Infantry,
                cost = cost, damage = dmg, hp = hp, range = range, fireInterval = interval,
                moveSpeed = spd, buildSeconds = build, population = pop, radius = 0.4f,
                prereq = new[] { code.Substring(0, 2) + "_BLD_001" }
            };
        }

        private static Row Veh(string code, string name, string role, int cost, int dmg, int hp,
            float range, float interval, float spd)
        {
            return new Row
            {
                code = code, name = name, role = role, cat = AssetCategory.Vehicle,
                cost = cost, damage = dmg, hp = hp, range = range, fireInterval = interval,
                moveSpeed = spd, buildSeconds = 4f, population = 2, radius = 1.2f,
                prereq = new[] { code.Substring(0, 2) + "_BLD_002" }
            };
        }

        private static Row Bld(string code, string name, int cost, int hp, int drain, float build, string[] prereq)
        {
            return new Row
            {
                code = code, name = name, role = "建筑", cat = AssetCategory.Building,
                cost = cost, damage = 0, hp = hp, powerDrain = drain, buildSeconds = build,
                radius = 2.5f, prereq = prereq
            };
        }

        private static Row Def(string code, string name, int cost, int dmg, int hp, float build, string[] prereq)
        {
            return new Row
            {
                code = code, name = name, role = "防御", cat = AssetCategory.Defense,
                cost = cost, damage = dmg, hp = hp,
                range = dmg > 0 ? 6f : 0f, fireInterval = dmg > 0 ? 1f : 0f,
                buildSeconds = build, radius = 2.5f, prereq = prereq
            };
        }

        // ---------- 写资产文件 ----------
        private static List<AssetDefinition> WriteRows(List<Row> rows, FactionId faction)
        {
            string dir = $"{AssetsRoot}/{FactionIds.ToCode(faction)}";
            if (!Directory.Exists(dir)) Directory.CreateDirectory(dir);

            var list = new List<AssetDefinition>();
            foreach (var r in rows)
            {
                string path = $"{dir}/{r.code}.asset";
                var def = AssetDatabase.LoadAssetAtPath<AssetDefinition>(path);
                if (def == null)
                {
                    def = ScriptableObject.CreateInstance<AssetDefinition>();
                    AssetDatabase.CreateAsset(def, path);
                }

                def.code = r.code;
                def.displayName = r.name;
                def.role = r.role;
                def.category = r.cat;
                def.faction = faction;
                def.cost = r.cost;
                def.population = r.population;
                def.powerDrain = r.powerDrain;
                def.powerSupply = r.powerSupply;
                def.damage = r.damage;
                def.hitPoints = r.hp;
                def.range = r.range;
                def.fireInterval = r.fireInterval;
                def.moveSpeed = r.moveSpeed;
                def.radius = r.radius > 0 ? r.radius : 1f;
                def.prerequisites = r.prereq ?? new string[0];
                def.buildSeconds = r.buildSeconds;

                EditorUtility.SetDirty(def);
                list.Add(def);
            }
            return list;
        }

        // ---------- 阵营 ----------
        private static List<FactionDefinition> GenerateFactions()
        {
            var list = new List<FactionDefinition>();

            list.Add(WriteFaction(FactionId.CN, "中国", new Color(0.78f, 0.22f, 0.17f), new Color(0.91f, 0.64f, 0.24f), 1.00f, 1.00f));
            list.Add(WriteFaction(FactionId.US, "美国", new Color(0.24f, 0.44f, 0.71f), new Color(0.29f, 0.56f, 0.85f), 0.95f, 1.05f));
            list.Add(WriteFaction(FactionId.RU, "俄罗斯", new Color(0.55f, 0.35f, 0.64f), new Color(0.85f, 0.26f, 0.24f), 1.15f, 0.95f));
            list.Add(WriteFaction(FactionId.GEN, "通用", new Color(0.59f, 0.57f, 0.54f), new Color(0.72f, 0.70f, 0.67f), 1f, 1f));

            return list;
        }

        private static FactionDefinition WriteFaction(FactionId id, string name, Color rep, Color battle,
            float hpMul, float spdMul)
        {
            string path = $"{FactionRoot}/Faction_{FactionIds.ToCode(id)}.asset";
            var def = AssetDatabase.LoadAssetAtPath<FactionDefinition>(path);
            if (def == null)
            {
                def = ScriptableObject.CreateInstance<FactionDefinition>();
                AssetDatabase.CreateAsset(def, path);
            }
            def.id = id;
            def.displayName = name;
            def.representativeColor = rep;
            def.battleColor = battle;
            def.hitPointMultiplier = hpMul;
            def.moveSpeedMultiplier = spdMul;
            def.startingUnits = new[] { $"{FactionIds.ToCode(id)}_INF_001", $"{FactionIds.ToCode(id)}_INF_002" };
            def.startingBuildings = new[] { "GEN_BLD_001", $"{FactionIds.ToCode(id)}_BLD_001", "GEN_BLD_005", "GEN_BLD_002" };
            EditorUtility.SetDirty(def);
            return def;
        }

        // ---------- 地图 ----------
        private static List<MapDefinition> GenerateMaps()
        {
            var list = new List<MapDefinition>();

            // 鎏金河谷：唯一地图，9 片矿脉，4 黄金 / 3 宝石 / 2 油田，总储量 48,000
            var valley = WriteMap("GoldenValley", "鎏金河谷",
                new Vector3(-38f, 0f, -38f), new Vector3(38f, 0f, 38f),
                BuildMineLayout());
            list.Add(valley);

            return list;
        }

        /// <summary>
        /// 玩家半场 2 黄金 + 1 宝石 + 1 油田，AI 半场同构，中线 1 宝石。
        /// 总计 4 黄金 / 3 宝石 / 2 油田 = 48,000。
        /// </summary>
        private static List<ResourcePointSpec> BuildMineLayout()
        {
            var pts = new List<ResourcePointSpec>();

            // 玩家半场
            pts.Add(Gold("黄金矿", new Vector3(-26f, 0f, -22f)));
            pts.Add(Gold("黄金矿", new Vector3(-18f, 0f, -34f)));
            pts.Add(Gem("宝石矿", new Vector3(-32f, 0f, -12f)));
            pts.Add(Oil("油田", new Vector3(-12f, 0f, -28f)));

            // AI 半场（与玩家半场点对称）
            pts.Add(Gold("黄金矿", new Vector3(26f, 0f, 22f)));
            pts.Add(Gold("黄金矿", new Vector3(18f, 0f, 34f)));
            pts.Add(Gem("宝石矿", new Vector3(32f, 0f, 12f)));
            pts.Add(Oil("油田", new Vector3(12f, 0f, 28f)));

            // 中线争夺区
            pts.Add(Gem("宝石矿", new Vector3(0f, 0f, 0f)));

            return pts;
        }

        private static ResourcePointSpec Gold(string label, Vector3 pos) => new ResourcePointSpec
        {
            label = label, perSecond = 15, totalAmount = 6500,
            tint = new Color(0.91f, 0.64f, 0.24f), position = pos
        };

        private static ResourcePointSpec Gem(string label, Vector3 pos) => new ResourcePointSpec
        {
            label = label, perSecond = 25, totalAmount = 5000,
            tint = new Color(0.35f, 0.85f, 0.82f), position = pos
        };

        private static ResourcePointSpec Oil(string label, Vector3 pos) => new ResourcePointSpec
        {
            label = label, perSecond = 10, totalAmount = 3500,
            tint = new Color(0.18f, 0.45f, 0.28f), position = pos
        };

        private static MapDefinition WriteMap(string id, string name, Vector3 player, Vector3 enemy,
            List<ResourcePointSpec> points)
        {
            string path = $"{MapRoot}/Map_{id}.asset";
            var def = AssetDatabase.LoadAssetAtPath<MapDefinition>(path);
            if (def == null)
            {
                def = ScriptableObject.CreateInstance<MapDefinition>();
                AssetDatabase.CreateAsset(def, path);
            }
            def.mapId = id;
            def.displayName = name;
            def.playerSpawn = player;
            def.enemySpawn = enemy;
            def.resourcePoints = points.ToArray();
            EditorUtility.SetDirty(def);
            return def;
        }

        // ---------- Catalog ----------
        private static void WriteCatalog(List<AssetDefinition> assets, List<FactionDefinition> factions,
            List<MapDefinition> maps)
        {
            string path = $"{ResourcesRoot}/AssetCatalog.asset";
            var catalog = AssetDatabase.LoadAssetAtPath<AssetCatalog>(path);
            if (catalog == null)
            {
                catalog = ScriptableObject.CreateInstance<AssetCatalog>();
                AssetDatabase.CreateAsset(catalog, path);
            }
            catalog.assets = assets.ToArray();
            catalog.factions = factions.ToArray();
            catalog.maps = maps.ToArray();
            EditorUtility.SetDirty(catalog);
            AssetDatabase.SaveAssets();
        }
    }
}
