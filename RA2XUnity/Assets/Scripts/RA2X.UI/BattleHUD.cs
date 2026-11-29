using RA2X.Battle;
using RA2X.Core;
using RA2X.Data;
using UnityEngine;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 战斗 HUD：资金、双方存活数、选中信息、胜负结算。
    /// 只订阅 EventBus，不直接引用 Battle 的内部实现（除公开的只读属性）。
    /// </summary>
    public class BattleHUD : MonoBehaviour
    {
        [SerializeField] private BattleDirector director;

        private Text _infoText;
        private Text _countText;
        private Text _resultText;
        private GameObject _resultPanel;

        private int _playerAlive;
        private int _enemyAlive;
        private int _selected;
        private string _selectedName = string.Empty;
        private FactionId _playerFaction;
        private FactionId _enemyFaction;
        private int _money;

        public void SetDirector(BattleDirector d) => director = d;

        private void OnEnable()
        {
            EventBus.Subscribe<BattleStartedEvent>(OnBattleStarted);
            EventBus.Subscribe<BattleTickEvent>(OnTick);
            EventBus.Subscribe<SelectionChangedEvent>(OnSelection);
            EventBus.Subscribe<BattleEndedEvent>(OnEnded);
        }

        private void OnDisable()
        {
            EventBus.Unsubscribe<BattleStartedEvent>(OnBattleStarted);
            EventBus.Unsubscribe<BattleTickEvent>(OnTick);
            EventBus.Unsubscribe<SelectionChangedEvent>(OnSelection);
            EventBus.Unsubscribe<BattleEndedEvent>(OnEnded);
        }

        private void OnBattleStarted(BattleStartedEvent e)
        {
            _playerFaction = e.playerFaction;
            _enemyFaction = e.enemyFaction;
            _money = e.startMoney;
            Refresh();
        }

        private void OnTick(BattleTickEvent e)
        {
            _playerAlive = e.playerAlive;
            _enemyAlive = e.enemyAlive;
            Refresh();
        }

        private void OnSelection(SelectionChangedEvent e)
        {
            _selected = e.selectedCount;
            _selectedName = e.primaryName;
            Refresh();
        }

        private void OnEnded(BattleEndedEvent e)
        {
            if (_resultPanel != null) _resultPanel.SetActive(true);
            if (_resultText != null)
            {
                _resultText.text = e.playerWon ? "胜  利" : "失  败";
                _resultText.color = e.playerWon
                    ? new Color(0.91f, 0.64f, 0.24f)
                    : new Color(0.86f, 0.27f, 0.26f);
            }
        }

        /// <summary>由 BattleSceneBootstrap 调用，创建全部 UI 控件。</summary>
        public void BuildUI()
        {
            var canvasGo = new GameObject("HUD Canvas");
            var canvas = canvasGo.AddComponent<Canvas>();
            canvas.renderMode = RenderMode.ScreenSpaceOverlay;
            var scaler = canvasGo.AddComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            scaler.referenceResolution = new Vector2(1920f, 1080f);
            scaler.matchWidthOrHeight = 0.5f;
            canvasGo.AddComponent<GraphicRaycaster>();

            _infoText = CreateText(canvasGo.transform, "Info", new Vector2(0f, 1f),
                new Vector2(28f, -28f), TextAnchor.UpperLeft, 24);
            _countText = CreateText(canvasGo.transform, "Counts", new Vector2(0.5f, 1f),
                new Vector2(0f, -28f), TextAnchor.UpperCenter, 26);

            _resultPanel = new GameObject("ResultPanel", typeof(RectTransform));
            _resultPanel.transform.SetParent(canvasGo.transform, false);
            var rt = _resultPanel.GetComponent<RectTransform>();
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
            var bg = _resultPanel.AddComponent<Image>();
            bg.color = new Color(0f, 0f, 0f, 0.72f);

            _resultText = CreateText(_resultPanel.transform, "Result", new Vector2(0.5f, 0.5f),
                Vector2.zero, TextAnchor.MiddleCenter, 96);
            _resultPanel.SetActive(false);

            var hint = CreateText(canvasGo.transform, "Hint", new Vector2(0.5f, 0f),
                new Vector2(0f, 40f), TextAnchor.LowerCenter, 20);
            hint.text = "左键拖框选择 · 左键点地面移动 / 点敌人攻击 · 空格暂停 · Esc 返回菜单";
            hint.color = new Color(0.55f, 0.53f, 0.48f);
        }

        private static Text CreateText(Transform parent, string name, Vector2 anchor,
            Vector2 anchoredPos, TextAnchor align, int size)
        {
            var text = UIFont.CreateText(parent, name);
            UIFont.Anchor(text, anchor, anchoredPos, new Vector2(900f, 200f));
            text.alignment = align;
            text.fontSize = size;
            text.text = string.Empty;
            return text;
        }

        private void Refresh()
        {
            if (_infoText != null)
            {
                string sel = _selected > 0
                    ? (_selected == 1 ? $"选中：{_selectedName}" : $"选中 {_selected} 个单位")
                    : "选中：无";
                _infoText.text =
                    $"资金 {_money}\n" +
                    $"我方 {FactionIds.ToDisplayName(_playerFaction)}  vs  {FactionIds.ToDisplayName(_enemyFaction)}\n" +
                    sel;
            }
            if (_countText != null)
            {
                _countText.text = $"我方存活 {_playerAlive}    敌方存活 {_enemyAlive}";
            }
        }
    }
}
