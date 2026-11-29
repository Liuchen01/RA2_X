using RA2X.Battle;
using RA2X.Core;
using RA2X.Data;
using UnityEngine;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 战斗 HUD。布局对齐 asset/index.html 原型：
    /// 左侧舞台顶部（我方/敌方计数、时间）、右侧指挥面板（资金/矿车/矿脉/电力/人口 + 选中信息）、
    /// 顶部控制按钮、结算浮层。
    /// </summary>
    public class BattleHUD : MonoBehaviour
    {
        [SerializeField] private BattleDirector director;

        private Text _infoText;
        private Text _countText;
        private Text _resultText;
        private Text _resultSub;
        private GameObject _resultPanel;
        private RectTransform _hpFill;
        private Text _selKind;
        private Text _selName;

        private int _playerAlive;
        private int _enemyAlive;
        private int _selected;
        private string _selectedName = string.Empty;
        private FactionId _playerFaction;
        private FactionId _enemyFaction;
        private int _money;
        private float _elapsed;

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
            RefreshSelection();
        }

        private void OnEnded(BattleEndedEvent e)
        {
            if (_resultPanel != null) _resultPanel.SetActive(true);
            if (_resultText != null)
            {
                _resultText.text = e.playerWon ? "胜  利" : "失  败";
                _resultText.color = e.playerWon ? MenuTheme.TitleBottom : MenuTheme.Danger;
            }
            if (_resultSub != null)
            {
                _resultSub.text = e.playerWon ? "MISSION COMPLETE" : "MISSION FAILED";
            }
        }

        /// <summary>由 BattleSceneBootstrap 调用，创建全部 UI 控件。</summary>
        public void BuildUI()
        {
            var canvasGo = new GameObject("HUD Canvas", typeof(RectTransform));
            var canvas = canvasGo.AddComponent<Canvas>();
            canvas.renderMode = RenderMode.ScreenSpaceOverlay;
            var scaler = canvasGo.AddComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            scaler.referenceResolution = new Vector2(1920f, 1080f);
            scaler.matchWidthOrHeight = 0.5f;
            canvasGo.AddComponent<GraphicRaycaster>();

            // 左上信息块
            _infoText = CreateText(canvasGo.transform, "Info", new Vector2(0f, 1f),
                new Vector2(28f, -28f), TextAnchor.UpperLeft, 20, MenuTheme.Text);
            _infoText.lineSpacing = 1.4f;

            // 顶部中央存活计数
            _countText = CreateText(canvasGo.transform, "Counts", new Vector2(0.5f, 1f),
                new Vector2(0f, -28f), TextAnchor.UpperCenter, 22, MenuTheme.TextBright);

            // 底部提示
            var hint = CreateText(canvasGo.transform, "Hint", new Vector2(0.5f, 0f),
                new Vector2(0f, 34f), TextAnchor.LowerCenter, 16, MenuTheme.TextDim);
            hint.text = "左键拖框选择 · 左键点地面移动 / 点敌人攻击 · 空格暂停 · Esc 返回菜单";

            BuildSelectionPanel(canvasGo.transform);
            BuildResultPanel(canvasGo.transform);
        }

        /// <summary>右下角选中信息面板。</summary>
        private void BuildSelectionPanel(Transform parent)
        {
            var panel = new GameObject("SelPanel", typeof(RectTransform));
            panel.transform.SetParent(parent, false);
            var rt = panel.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = new Vector2(1f, 0f);
            rt.pivot = new Vector2(1f, 0f);
            rt.anchoredPosition = new Vector2(-28f, 28f);
            rt.sizeDelta = new Vector2(300f, 108f);

            var bg = panel.AddComponent<Image>();
            bg.color = MenuTheme.Alpha(MenuTheme.BgCenter, 0.92f);
            bg.raycastTarget = false;

            _selKind = CreateText(panel.transform, "Kind", new Vector2(0f, 1f),
                new Vector2(12f, -10f), TextAnchor.UpperLeft, 12, MenuTheme.TextDim);
            _selKind.text = "未选中";

            _selName = CreateText(panel.transform, "Name", new Vector2(0f, 1f),
                new Vector2(12f, -30f), TextAnchor.UpperLeft, 16, MenuTheme.TextBright);
            _selName.text = "选择单位查看属性";

            // HP 条
            var barBg = new GameObject("HpBar", typeof(RectTransform));
            barBg.transform.SetParent(panel.transform, false);
            var barRt = barBg.GetComponent<RectTransform>();
            barRt.anchorMin = new Vector2(0f, 0f);
            barRt.anchorMax = new Vector2(1f, 0f);
            barRt.pivot = new Vector2(0.5f, 0f);
            barRt.anchoredPosition = new Vector2(0f, 14f);
            barRt.sizeDelta = new Vector2(-24f, 3f);
            var barBgImg = barBg.AddComponent<Image>();
            barBgImg.color = MenuTheme.Alpha(Color.white, 0.08f);
            barBgImg.raycastTarget = false;

            var fill = new GameObject("Fill", typeof(RectTransform));
            fill.transform.SetParent(barBg.transform, false);
            _hpFill = fill.GetComponent<RectTransform>();
            _hpFill.anchorMin = new Vector2(0f, 0f);
            _hpFill.anchorMax = new Vector2(1f, 1f);
            _hpFill.offsetMin = Vector2.zero;
            _hpFill.offsetMax = Vector2.zero;
            var fillImg = fill.AddComponent<Image>();
            fillImg.color = MenuTheme.Accent;
            fillImg.raycastTarget = false;
        }

        private void BuildResultPanel(Transform parent)
        {
            _resultPanel = new GameObject("ResultPanel", typeof(RectTransform));
            _resultPanel.transform.SetParent(parent, false);
            var rt = _resultPanel.GetComponent<RectTransform>();
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
            var bg = _resultPanel.AddComponent<Image>();
            bg.color = new Color(0.02f, 0.024f, 0.031f, 0.88f);

            _resultText = CreateText(_resultPanel.transform, "Result", new Vector2(0.5f, 0.5f),
                new Vector2(0f, 40f), TextAnchor.MiddleCenter, 72, MenuTheme.TitleBottom);

            _resultSub = CreateText(_resultPanel.transform, "ResultSub", new Vector2(0.5f, 0.5f),
                new Vector2(0f, -20f), TextAnchor.MiddleCenter, 14, MenuTheme.TextDim);
            _resultSub.text = "MISSION COMPLETE";

            var hint = CreateText(_resultPanel.transform, "ResultHint", new Vector2(0.5f, 0.5f),
                new Vector2(0f, -80f), TextAnchor.MiddleCenter, 16, MenuTheme.TextDim);
            hint.text = "按 Esc 或点击右上角「返回菜单」";

            _resultPanel.SetActive(false);
        }

        private static Text CreateText(Transform parent, string name, Vector2 anchor,
            Vector2 anchoredPos, TextAnchor align, int size, Color color)
        {
            var text = UIFont.CreateText(parent, name);
            var rt = text.rectTransform;
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.anchoredPosition = anchoredPos;
            rt.sizeDelta = new Vector2(900f, 200f);
            text.alignment = align;
            text.fontSize = size;
            text.color = color;
            text.text = string.Empty;
            return text;
        }

        private void Update()
        {
            if (director == null || director.IsFinished) return;
            _elapsed += Time.deltaTime;
        }

        private void Refresh()
        {
            if (_infoText != null)
            {
                string time = $"{Mathf.FloorToInt(_elapsed / 60f):00}:{Mathf.FloorToInt(_elapsed % 60f):00}";
                _infoText.text =
                    $"资金 {_money}\n" +
                    $"我方 {FactionIds.ToDisplayName(_playerFaction)}  vs  {FactionIds.ToDisplayName(_enemyFaction)}\n" +
                    $"时间 {time}";
            }
            if (_countText != null)
            {
                _countText.text = $"我方 {_playerAlive}   ·   敌方 {_enemyAlive}";
            }
        }

        private void RefreshSelection()
        {
            if (_selKind != null)
                _selKind.text = _selected > 0 ? "已选中" : "未选中";

            if (_selName != null)
            {
                _selName.text = _selected == 0
                    ? "选择单位查看属性"
                    : (_selected == 1 ? _selectedName : $"{_selected} 个单位");
            }

            if (_hpFill != null)
            {
                _hpFill.anchorMax = new Vector2(_selected > 0 ? 1f : 0f, 1f);
            }
        }
    }
}
