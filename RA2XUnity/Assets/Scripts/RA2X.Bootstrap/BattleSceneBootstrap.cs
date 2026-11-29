using RA2X.Battle;
using RA2X.Core;
using RA2X.Data;
using RA2X.UI;
using UnityEngine;
using UnityEngine.InputSystem;

namespace RA2X.Bootstrap
{
    /// <summary>
    /// 战斗场景入口：装配 BattleDirector、SelectionSystem、CommandSystem 与 HUD。
    /// 优先使用 GameFlow 传入的 MatchConfig；直接从编辑器 Play 时回退到 DebugMatchConfig 资产。
    /// </summary>
    public class BattleSceneBootstrap : MonoBehaviour
    {
        [SerializeField] private MatchConfigAsset debugConfig;
        [SerializeField] private MapDefinition mapOverride;

        private BattleDirector _director;
        private SelectionSystem _selection;
        private CommandSystem _command;
        private BattleHUD _hud;
        private bool _paused;

        private void Awake()
        {
            MenuSceneBootstrap.EnsureEventSystem();

            var config = ResolveConfig();
            var map = ResolveMap(config.mapId);

            _director = gameObject.GetComponent<BattleDirector>();
            if (_director == null) _director = gameObject.AddComponent<BattleDirector>();

            _selection = gameObject.AddComponent<SelectionSystem>();
            _selection.SetDirector(_director);

            _command = gameObject.AddComponent<CommandSystem>();
            _command.SetRefs(_director, _selection);

            _hud = gameObject.AddComponent<BattleHUD>();
            _hud.SetDirector(_director);
            _hud.BuildUI();

            // 拖框可视化
            BuildDragBox();

            // 返回菜单按钮
            BuildBackButton();

            _director.Initialize(config, map);
        }

        private MatchConfig ResolveConfig()
        {
            var pending = GameFlow.Instance.PendingConfig;
            if (pending != null) return pending;

            if (debugConfig != null)
            {
                return new MatchConfig
                {
                    playerFaction = debugConfig.playerFaction,
                    enemyFaction = debugConfig.enemyFaction,
                    startMoney = debugConfig.startMoney,
                    mapId = debugConfig.mapId
                };
            }
            return new MatchConfig();
        }

        private MapDefinition ResolveMap(string mapId)
        {
            if (mapOverride != null) return mapOverride;
            var catalog = Resources.Load<AssetCatalog>("AssetCatalog");
            if (catalog != null && catalog.maps != null && catalog.maps.Length > 0)
            {
                foreach (var m in catalog.maps)
                {
                    if (m != null && m.mapId == mapId) return m;
                }
                return catalog.maps[0];
            }
            return null;
        }

        private void BuildDragBox()
        {
            var canvas = GameObject.Find("HUD Canvas");
            if (canvas == null) return;

            var go = new GameObject("DragBox", typeof(RectTransform));
            go.transform.SetParent(canvas.transform, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = Vector2.zero;
            rt.pivot = Vector2.zero;
            var img = go.AddComponent<UnityEngine.UI.Image>();
            img.color = new Color(0.91f, 0.64f, 0.24f, 0.18f);
            img.raycastTarget = false;

            var view = go.AddComponent<DragBoxView>();
            view.SetSelection(_selection);
        }

        private void BuildBackButton()
        {
            var canvas = GameObject.Find("HUD Canvas");
            if (canvas == null) return;

            var go = new GameObject("BackButton", typeof(RectTransform));
            go.transform.SetParent(canvas.transform, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = new Vector2(1f, 1f);
            rt.pivot = new Vector2(1f, 1f);
            rt.anchoredPosition = new Vector2(-28f, -28f);
            rt.sizeDelta = new Vector2(140f, 52f);

            var img = go.AddComponent<UnityEngine.UI.Image>();
            img.color = new Color(0.09f, 0.10f, 0.13f);

            var btn = go.AddComponent<UnityEngine.UI.Button>();
            btn.targetGraphic = img;
            btn.onClick.AddListener(() => GameFlow.Instance.ReturnToMenu());

            var textGo = new GameObject("Text", typeof(RectTransform));
            textGo.transform.SetParent(go.transform, false);
            var trt = textGo.GetComponent<RectTransform>();
            trt.anchorMin = Vector2.zero;
            trt.anchorMax = Vector2.one;
            trt.offsetMin = Vector2.zero;
            trt.offsetMax = Vector2.zero;
            var tmp = textGo.AddComponent<UnityEngine.UI.Text>();
            tmp.font = RA2X.UI.UIFont.Get();
            tmp.text = "返回菜单";
            tmp.fontSize = 22;
            tmp.alignment = TextAnchor.MiddleCenter;
            tmp.color = new Color(0.85f, 0.83f, 0.78f);
            tmp.raycastTarget = false;
        }

        private void Update()
        {
            var keyboard = Keyboard.current;
            if (keyboard == null) return;

            if (keyboard.spaceKey.wasPressedThisFrame)
            {
                _paused = !_paused;
                Time.timeScale = _paused ? 0f : 1f;
            }

            if (keyboard.escapeKey.wasPressedThisFrame)
            {
                Time.timeScale = 1f;
                GameFlow.Instance.ReturnToMenu();
            }
        }

        private void OnDestroy()
        {
            // 退出战斗时恢复时间缩放，避免回到菜单仍是暂停状态
            Time.timeScale = 1f;
        }
    }
}
