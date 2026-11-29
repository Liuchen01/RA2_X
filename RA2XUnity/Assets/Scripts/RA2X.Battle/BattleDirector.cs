using System.Collections.Generic;
using RA2X.Core;
using RA2X.Data;
using UnityEngine;

namespace RA2X.Battle
{
    /// <summary>
    /// 对局导演：读取 MapDefinition、生成双方基地与单位、集中式 Tick 驱动、
    /// 胜负判定。Battle 不引用 UI，状态通过 EventBus 发布。
    /// </summary>
    public class BattleDirector : MonoBehaviour
    {
        [Header("配置（由场景或 GameFlow 注入）")]
        [SerializeField] private MatchConfigAsset configSource;
        [SerializeField] private MapDefinition mapOverride;

        [Header("生成参数")]
        [SerializeField] private float unitScale = 1f;
        [SerializeField] private float tickInterval = 0.2f;
        [SerializeField] private float searchRadius = 60f;

        [Header("初始编队（P0：基础步兵 + 工程师）")]
        [SerializeField] private int startingInfantry = 2;
        [SerializeField] private int startingEngineers = 1;

        private MatchConfig _config;
        private readonly List<UnitController> _playerUnits = new List<UnitController>();
        private readonly List<UnitController> _enemyUnits = new List<UnitController>();
        private float _tickTimer;
        private bool _finished;

        public MatchConfig Config => _config;
        public IReadOnlyList<UnitController> PlayerUnits => _playerUnits;
        public IReadOnlyList<UnitController> EnemyUnits => _enemyUnits;
        public MapDefinition Map => mapOverride;
        public bool IsFinished => _finished;

        /// <summary>
        /// 运行时获取可用 Shader。
        /// 打包后 Shader.Find("Standard") 可能返回 null（未包含进包），
        /// 因此按优先级回退到内置 Sprites/Default，最后回退到 primitive 自带材质。
        /// </summary>
        private static Shader GetUsableShader()
        {
            var s = Shader.Find("Standard");
            if (s != null) return s;
            s = Shader.Find("Sprites/Default");
            if (s != null) return s;
            s = Shader.Find("Unlit/Color");
            return s;
        }

        /// <summary>由场景引导脚本调用。</summary>
        public void Initialize(MatchConfig config, MapDefinition map)
        {
            _config = config ?? new MatchConfig();
            if (map != null) mapOverride = map;
            if (mapOverride == null) mapOverride = FindMap(_config.mapId);

            EnsureCamera();
            BuildGround();
            SpawnFaction(_config.playerFaction, true);
            SpawnFaction(_config.enemyFaction, false);

            EventBus.Publish(new BattleStartedEvent
            {
                playerFaction = _config.playerFaction,
                enemyFaction = _config.enemyFaction,
                startMoney = _config.startMoney
            });
        }

        private MapDefinition FindMap(string mapId)
        {
            var catalog = Resources.Load<AssetCatalog>("AssetCatalog");
            if (catalog != null && catalog.maps != null)
            {
                foreach (var m in catalog.maps)
                {
                    if (m != null && m.mapId == mapId) return m;
                }
                if (catalog.maps.Length > 0) return catalog.maps[0];
            }
            return null;
        }

        private void EnsureCamera()
        {
            var cam = Camera.main;
            if (cam == null)
            {
                var go = new GameObject("Main Camera");
                go.tag = "MainCamera";
                cam = go.AddComponent<Camera>();
                go.AddComponent<AudioListener>();
            }
            cam.transform.position = new Vector3(0f, 55f, -38f);
            cam.transform.rotation = Quaternion.Euler(55f, 0f, 0f);
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = new Color(0.05f, 0.06f, 0.08f);
            cam.fieldOfView = 50f;
        }

        private void BuildGround()
        {
            var ground = GameObject.CreatePrimitive(PrimitiveType.Plane);
            ground.name = "Ground";
            ground.transform.localScale = new Vector3(18f, 1f, 18f);
            ApplyColor(ground, new Color(0.16f, 0.18f, 0.15f));

            var lightGo = new GameObject("Directional Light");
            var light = lightGo.AddComponent<Light>();
            light.type = LightType.Directional;
            light.intensity = 1.1f;
            light.color = new Color(1f, 0.96f, 0.88f);
            lightGo.transform.rotation = Quaternion.Euler(50f, -35f, 0f);

            // 中线标识，便于观察交战位置
            var line = GameObject.CreatePrimitive(PrimitiveType.Cube);
            line.name = "Midline";
            line.transform.position = new Vector3(0f, 0.02f, 0f);
            line.transform.localScale = new Vector3(90f, 0.02f, 0.4f);
            ApplyColor(line, new Color(0.91f, 0.64f, 0.24f));
            Object.Destroy(line.GetComponent<Collider>());

            DrawResourcePoints();
        }

        /// <summary>给物体着色。优先用 MaterialPropertyBlock，避免 shader 缺失时崩溃。</summary>
        private static void ApplyColor(GameObject go, Color color)
        {
            var renderer = go.GetComponent<Renderer>();
            if (renderer == null) return;

            var shader = GetUsableShader();
            if (shader != null)
            {
                var mat = new Material(shader) { color = color };
                renderer.material = mat;
                return;
            }

            // shader 全部不可用时，至少保留 primitive 自带材质，只尝试改颜色块
            var block = new MaterialPropertyBlock();
            renderer.GetPropertyBlock(block);
            block.SetColor(Shader.PropertyToID("_Color"), color);
            block.SetColor(Shader.PropertyToID("_BaseColor"), color);
            renderer.SetPropertyBlock(block);
        }

        private void DrawResourcePoints()
        {
            if (mapOverride == null || mapOverride.resourcePoints == null) return;
            foreach (var p in mapOverride.resourcePoints)
            {
                var node = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
                node.name = "Resource_" + p.label;
                node.transform.position = p.position + new Vector3(0f, 0.3f, 0f);
                node.transform.localScale = new Vector3(2.4f, 0.3f, 2.4f);
                ApplyColor(node, p.tint);
                Object.Destroy(node.GetComponent<Collider>());
            }
        }

        private void SpawnFaction(FactionId faction, bool isPlayer)
        {
            var list = isPlayer ? _playerUnits : _enemyUnits;
            Vector3 origin = mapOverride != null
                ? (isPlayer ? mapOverride.playerSpawn : mapOverride.enemySpawn)
                : (isPlayer ? new Vector3(-25f, 0f, -25f) : new Vector3(25f, 0f, 25f));

            var color = GetBattleColor(faction);

            // P0 只生成基础步兵与工程师；载具与建筑留到 P1
            var infantry = AssetRegistry.ByCode($"{FactionIds.ToCode(faction)}_INF_001");
            var engineer = AssetRegistry.ByCode($"{FactionIds.ToCode(faction)}_INF_002");

            int index = 0;
            for (int i = 0; i < startingInfantry; i++)
            {
                SpawnUnit(infantry, faction, color, origin + Offset(index++, 3.5f), list);
            }
            for (int i = 0; i < startingEngineers; i++)
            {
                SpawnUnit(engineer, faction, color, origin + Offset(index++, 3.5f), list);
            }
        }

        private static Vector3 Offset(int index, float spacing)
        {
            int col = index % 4;
            int row = index / 4;
            return new Vector3((col - 1.5f) * spacing, 0f, row * spacing);
        }

        private void SpawnUnit(AssetDefinition def, FactionId faction, Color color, Vector3 pos, List<UnitController> list)
        {
            var go = GameObject.CreatePrimitive(PrimitiveType.Capsule);
            go.name = def != null ? def.code : "Unit";
            go.transform.position = new Vector3(pos.x, 1f, pos.z);
            go.transform.localScale = new Vector3(0.9f, 1.1f, 0.9f) * unitScale;

            // 用 trigger 胶囊做选择判定，避免物理推挤
            var col = go.GetComponent<Collider>();
            if (col != null) col.isTrigger = true;

            var unit = go.AddComponent<UnitController>();
            unit.Initialize(def, faction, color);
            list.Add(unit);
        }

        private Color GetBattleColor(FactionId faction)
        {
            var catalog = Resources.Load<AssetCatalog>("AssetCatalog");
            if (catalog != null && catalog.factions != null)
            {
                foreach (var f in catalog.factions)
                {
                    if (f != null && f.id == faction) return f.battleColor;
                }
            }
            // 兜底：按文档第 2 节的战场染色
            switch (faction)
            {
                case FactionId.CN: return new Color(0.91f, 0.64f, 0.24f);
                case FactionId.US: return new Color(0.29f, 0.56f, 0.85f);
                case FactionId.RU: return new Color(0.85f, 0.26f, 0.24f);
                default: return new Color(0.72f, 0.70f, 0.67f);
            }
        }

        private void Update()
        {
            if (_finished) return;
            _tickTimer -= Time.deltaTime;
            if (_tickTimer > 0f) return;
            _tickTimer = tickInterval;

            var playerAlive = Snapshot(_playerUnits);
            var enemyAlive = Snapshot(_enemyUnits);

            foreach (var u in _playerUnits)
            {
                if (u != null && u.IsAlive) u.Tick(tickInterval, enemyAlive, searchRadius);
            }
            foreach (var u in _enemyUnits)
            {
                if (u != null && u.IsAlive) u.Tick(tickInterval, playerAlive, searchRadius);
            }

            EventBus.Publish(new BattleTickEvent
            {
                playerAlive = CountAlive(_playerUnits),
                enemyAlive = CountAlive(_enemyUnits)
            });

            CheckVictory();
        }

        private static UnitController[] Snapshot(List<UnitController> list)
        {
            var arr = new UnitController[list.Count];
            for (int i = 0; i < list.Count; i++) arr[i] = list[i];
            return arr;
        }

        private static int CountAlive(List<UnitController> list)
        {
            int n = 0;
            foreach (var u in list) if (u != null && u.IsAlive) n++;
            return n;
        }

        private void CheckVictory()
        {
            int p = CountAlive(_playerUnits);
            int e = CountAlive(_enemyUnits);
            if (p > 0 && e > 0) return;

            _finished = true;
            bool playerWon = p > 0;
            EventBus.Publish(new BattleEndedEvent { playerWon = playerWon });
            Debug.Log(playerWon ? "[Battle] 玩家胜利" : "[Battle] 玩家失败");
        }
    }
}
