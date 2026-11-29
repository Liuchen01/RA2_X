using RA2X.Core;
using RA2X.Data;
using UnityEngine;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 主菜单 + 自定义战役页。P0 用代码构建 UI，不依赖 Prefab 与 TMP 资源，
    /// 目的是先跑通「菜单 → 战斗 → 返回」的闭环。
    /// </summary>
    public class MainMenuUI : MonoBehaviour
    {
        public enum Page { Main, Campaign }

        private GameObject _mainPage;
        private GameObject _campaignPage;

        private FactionId _playerFaction = FactionId.CN;
        private FactionId _enemyFaction = FactionId.RU;
        private int _moneyIndex = MatchConfigLimits.DefaultMoneyIndex;
        private bool _enemyRandom;

        private Text _summary;
        private Text _playerLabel;
        private Text _enemyLabel;
        private Text _moneyLabel;

        public void BuildUI()
        {
            var canvasGo = new GameObject("Menu Canvas");
            canvasGo.transform.SetParent(transform, false);
            var canvas = canvasGo.AddComponent<Canvas>();
            canvas.renderMode = RenderMode.ScreenSpaceOverlay;
            var scaler = canvasGo.AddComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            scaler.referenceResolution = new Vector2(1920f, 1080f);
            scaler.matchWidthOrHeight = 0.5f;
            canvasGo.AddComponent<GraphicRaycaster>();

            var bg = canvasGo.AddComponent<Image>();
            bg.color = new Color(0.027f, 0.031f, 0.039f);

            BuildMainPage(canvasGo.transform);
            BuildCampaignPage(canvasGo.transform);
            ShowPage(Page.Main);
        }

        private void BuildMainPage(Transform parent)
        {
            _mainPage = new GameObject("MainPage", typeof(RectTransform));
            _mainPage.transform.SetParent(parent, false);
            Fill(_mainPage.GetComponent<RectTransform>());

            var title = Label(_mainPage.transform, "Title", "红警：中华崛起", 76, new Vector2(0.5f, 0.72f));
            title.color = new Color(0.98f, 0.98f, 0.94f);

            var sub = Label(_mainPage.transform, "Sub", "CHINA RISING  ·  P0 纵向切片", 22, new Vector2(0.5f, 0.65f));
            sub.color = new Color(0.49f, 0.47f, 0.41f);

            Button(_mainPage.transform, "开始战役", new Vector2(0.5f, 0.45f), () => ShowPage(Page.Campaign));
            Button(_mainPage.transform, "退出", new Vector2(0.5f, 0.34f), Quit);
        }

        private void BuildCampaignPage(Transform parent)
        {
            _campaignPage = new GameObject("CampaignPage", typeof(RectTransform));
            _campaignPage.transform.SetParent(parent, false);
            Fill(_campaignPage.GetComponent<RectTransform>());

            var head = Label(_campaignPage.transform, "Head", "自定义战役", 38, new Vector2(0.5f, 0.88f));
            head.color = new Color(0.98f, 0.98f, 0.94f);

            _playerLabel = Label(_campaignPage.transform, "PlayerLabel", "", 24, new Vector2(0.5f, 0.76f));
            var row1 = Row(_campaignPage.transform, "PlayerRow", new Vector2(0.5f, 0.70f));
            foreach (var f in FactionIds.Playable)
            {
                var captured = f;
                Button(row1, FactionIds.ToDisplayName(f), Vector2.zero,
                    () => { _playerFaction = captured; RefreshCampaign(); }, true);
            }

            _enemyLabel = Label(_campaignPage.transform, "EnemyLabel", "", 24, new Vector2(0.5f, 0.58f));
            var row2 = Row(_campaignPage.transform, "EnemyRow", new Vector2(0.5f, 0.52f));
            Button(row2, "随机", Vector2.zero, () => { _enemyRandom = true; RefreshCampaign(); }, true);
            foreach (var f in FactionIds.Playable)
            {
                var captured = f;
                Button(row2, FactionIds.ToDisplayName(f), Vector2.zero,
                    () => { _enemyRandom = false; _enemyFaction = captured; RefreshCampaign(); }, true);
            }

            _moneyLabel = Label(_campaignPage.transform, "MoneyLabel", "", 24, new Vector2(0.5f, 0.40f));
            var row3 = Row(_campaignPage.transform, "MoneyRow", new Vector2(0.5f, 0.34f));
            for (int i = 0; i < MatchConfigLimits.MoneyOptions.Length; i++)
            {
                int idx = i;
                Button(row3, MatchConfigLimits.MoneyOptions[i].ToString("N0"), Vector2.zero,
                    () => { _moneyIndex = idx; RefreshCampaign(); }, true);
            }

            _summary = Label(_campaignPage.transform, "Summary", "", 26, new Vector2(0.5f, 0.22f));
            _summary.color = new Color(0.91f, 0.64f, 0.24f);

            Button(_campaignPage.transform, "开始战役", new Vector2(0.42f, 0.12f), StartBattle);
            Button(_campaignPage.transform, "返回", new Vector2(0.58f, 0.12f), () => ShowPage(Page.Main));
        }

        private void ShowPage(Page page)
        {
            _mainPage.SetActive(page == Page.Main);
            _campaignPage.SetActive(page == Page.Campaign);
            if (page == Page.Campaign) RefreshCampaign();
        }

        private void RefreshCampaign()
        {
            if (_playerLabel != null)
                _playerLabel.text = $"选择阵营：{FactionIds.ToDisplayName(_playerFaction)}";

            if (_enemyLabel != null)
            {
                _enemyLabel.text = _enemyRandom
                    ? "对战 AI：随机"
                    : $"对战 AI：{FactionIds.ToDisplayName(_enemyFaction)}";
            }

            if (_moneyLabel != null)
                _moneyLabel.text = $"开局资金：{MatchConfigLimits.MoneyOptions[_moneyIndex]:N0}";

            if (_summary != null)
            {
                string enemy = _enemyRandom
                    ? $"随机（{FactionIds.ToDisplayName(ResolveEnemy())}）"
                    : FactionIds.ToDisplayName(_enemyFaction);
                _summary.text =
                    $"{FactionIds.ToDisplayName(_playerFaction)}  vs  {enemy}   ·   鎏金河谷   ·   开局 {MatchConfigLimits.MoneyOptions[_moneyIndex]:N0}";
            }
        }

        /// <summary>随机在开局那一刻定死，用 System.Random 保证局内不再变化。</summary>
        private FactionId ResolveEnemy()
        {
            if (!_enemyRandom) return _enemyFaction;

            var candidates = new System.Collections.Generic.List<FactionId>();
            foreach (var f in FactionIds.Playable)
            {
                if (f != _playerFaction) candidates.Add(f);
            }
            if (candidates.Count == 0) return _enemyFaction;

            var rng = new System.Random();
            return candidates[rng.Next(candidates.Count)];
        }

        private void StartBattle()
        {
            var config = new MatchConfig
            {
                playerFaction = _playerFaction,
                enemyFaction = ResolveEnemy(),
                startMoney = MatchConfigLimits.MoneyOptions[_moneyIndex],
                mapId = "GoldenValley"
            };
            GameFlow.Instance.StartBattle(config);
        }

        private void Quit()
        {
#if UNITY_EDITOR
            UnityEditor.EditorApplication.isPlaying = false;
#else
            Application.Quit();
#endif
        }

        // ---------- 代码构建 UI 的小工具 ----------

        private static void Fill(RectTransform rt)
        {
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
        }

        private static Text Label(Transform parent, string name, string content, int size, Vector2 anchor)
        {
            var text = UIFont.CreateText(parent, name);
            UIFont.Anchor(text, anchor, Vector2.zero, new Vector2(1400f, 120f));
            text.text = content;
            text.fontSize = size;
            text.alignment = TextAnchor.MiddleCenter;
            return text;
        }

        private static Transform Row(Transform parent, string name, Vector2 anchor)
        {
            var go = new GameObject(name, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.sizeDelta = new Vector2(820f, 60f);
            var layout = go.AddComponent<HorizontalLayoutGroup>();
            layout.childAlignment = TextAnchor.MiddleCenter;
            layout.spacing = 14f;
            layout.childForceExpandWidth = true;
            layout.childForceExpandHeight = false;
            layout.childControlWidth = true;
            layout.childControlHeight = true;
            return go.transform;
        }

        private static Button Button(Transform parent, string label, Vector2 anchor,
            UnityEngine.Events.UnityAction onClick, bool inLayout = false)
        {
            var go = new GameObject("Btn_" + label, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();

            if (inLayout)
            {
                var le = go.AddComponent<LayoutElement>();
                le.minWidth = 120f;
                le.preferredHeight = 52f;
            }
            else
            {
                rt.anchorMin = rt.anchorMax = anchor;
                rt.pivot = anchor;
                rt.anchoredPosition = Vector2.zero;
                rt.sizeDelta = new Vector2(300f, 62f);
            }

            var img = go.AddComponent<Image>();
            img.color = new Color(0.09f, 0.10f, 0.13f);

            var btn = go.AddComponent<Button>();
            btn.targetGraphic = img;
            var colors = btn.colors;
            colors.highlightedColor = new Color(0.16f, 0.14f, 0.10f);
            colors.pressedColor = new Color(0.20f, 0.16f, 0.10f);
            btn.colors = colors;
            btn.onClick.AddListener(onClick);

            var text = UIFont.CreateText(go.transform, "Text");
            Fill(text.rectTransform);
            text.text = label;
            text.fontSize = 24;
            text.alignment = TextAnchor.MiddleCenter;

            return btn;
        }
    }
}
