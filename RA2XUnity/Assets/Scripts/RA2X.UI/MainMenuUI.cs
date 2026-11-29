using RA2X.Core;
using RA2X.Data;
using UnityEngine;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 主菜单。结构还原 asset/index.html：
    /// 品牌区（左上）+ 大标题 + 三项菜单（开始战役 / 资产图鉴 / 操作说明）+ 页脚 + 状态灯。
    /// 主菜单与二级页共用一个 Canvas，用页面显隐切换。
    /// </summary>
    public class MainMenuUI : MonoBehaviour
    {
        public enum Page { Main, Campaign, Codex, Help }

        private GameObject _mainPage;
        private GameObject _campaignPage;
        private GameObject _codexPage;
        private GameObject _helpPage;

        // 战役页状态
        private FactionId _playerFaction = FactionId.CN;
        private FactionId _enemyFaction = FactionId.RU;
        private bool _enemyRandom;
        private int _moneyIndex = MatchConfigLimits.DefaultMoneyIndex;

        private Text _playerLabel;
        private Text _enemyLabel;
        private Text _moneyLabel;
        private Text _summary;
        private RectTransform _playerRow;
        private RectTransform _enemyRow;
        private RectTransform _moneyRow;

        /// <summary>主菜单三项，供键盘导航循环焦点。</summary>
        private readonly System.Collections.Generic.List<Button> _menuButtons =
            new System.Collections.Generic.List<Button>();

        public void BuildUI()
        {
            try
            {
                BuildUIInternal();
                Debug.Log("[Menu] BuildUI 完成");
            }
            catch (System.Exception ex)
            {
                Debug.LogError($"[Menu] BuildUI 异常：{ex}");
            }
        }

        private void BuildUIInternal()
        {
            var canvasGo = new GameObject("Menu Canvas", typeof(RectTransform));
            canvasGo.transform.SetParent(transform, false);
            var canvas = canvasGo.AddComponent<Canvas>();
            canvas.renderMode = RenderMode.ScreenSpaceOverlay;
            var scaler = canvasGo.AddComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            scaler.referenceResolution = new Vector2(1920f, 1080f);
            scaler.matchWidthOrHeight = 0.5f;
            canvasGo.AddComponent<GraphicRaycaster>();

            // 背景层（所有页面共用）
            var bgHost = new GameObject("BackgroundHost", typeof(RectTransform));
            bgHost.transform.SetParent(canvasGo.transform, false);
            var bgRt = bgHost.GetComponent<RectTransform>();
            bgRt.anchorMin = Vector2.zero;
            bgRt.anchorMax = Vector2.one;
            bgRt.offsetMin = Vector2.zero;
            bgRt.offsetMax = Vector2.zero;
            bgHost.AddComponent<MenuBackground>().Build(bgHost.transform);

            BuildMainPage(canvasGo.transform);
            BuildCampaignPage(canvasGo.transform);
            BuildCodexPage(canvasGo.transform);
            BuildHelpPage(canvasGo.transform);

            ShowPage(Page.Main);
        }

        // ===================== 主菜单 =====================

        private void BuildMainPage(Transform parent)
        {
            _mainPage = PageRoot("MainPage", parent);

            // 品牌区：菱形标记 + 中英双行
            var brand = Group("Brand", _mainPage.transform,
                new Vector2(0f, 1f), new Vector2(MenuTheme.PagePaddingX, -MenuTheme.PagePaddingTop));

            var mark = Panel("BrandMark", brand, new Vector2(0f, 1f), Vector2.zero, new Vector2(16f, 16f));
            mark.rectTransform.pivot = new Vector2(0f, 1f);
            mark.rectTransform.localRotation = Quaternion.Euler(0f, 0f, 45f);
            mark.color = Color.clear;
            // 菱形用旋转的方框边框模拟：内嵌一个小方块
            var markInner = Panel("MarkInner", mark.transform, new Vector2(0.5f, 0.5f), Vector2.zero, new Vector2(11f, 11f));
            markInner.color = MenuTheme.Accent;

            var brandText = Group("BrandText", brand,
                new Vector2(0f, 1f), new Vector2(28f, 0f));
            Label(brandText, "BrandCn", "红警：中华崛起", MenuTheme.FontBrandCn, TextAnchor.UpperLeft,
                MenuTheme.TextBright, new Vector2(0f, 1f), Vector2.zero, new Vector2(400f, 24f));
            Label(brandText, "BrandEn", "RED LINE · CHINA RISING", MenuTheme.FontBrandEn, TextAnchor.UpperLeft,
                MenuTheme.TextDim, new Vector2(0f, 1f), new Vector2(0f, -20f), new Vector2(400f, 16f));

            // 主内容区：标题 + 副标题 + 菜单列表
            // 全部锚定到页面左侧，用显式 anchoredPosition 定位，避免嵌套容器尺寸塌陷
            var leftAnchor = new Vector2(0f, 0.5f);

            // 注意：leftAnchor 的 pivot 是 (0, 0.5)，anchoredPosition.y 代表文本框垂直中心，
            // 所以相邻元素必须按「各自高度的一半之和」留间距，否则会重叠。
            // T1 高 92（中心 300 → 覆盖 254~346）
            var t1 = Label(_mainPage.transform, "T1", "红警", MenuTheme.FontTitle, TextAnchor.LowerLeft,
                MenuTheme.TitleTop, leftAnchor,
                new Vector2(MenuTheme.PagePaddingX, 300f), new Vector2(560f, 92f));

            // T2 高 92（中心 208 → 覆盖 162~254）
            var t2 = Label(_mainPage.transform, "T2", "中华崛起", MenuTheme.FontTitle, TextAnchor.LowerLeft,
                MenuTheme.TitleBottom, leftAnchor,
                new Vector2(MenuTheme.PagePaddingX, 208f), new Vector2(560f, 92f));

            // 副标题高 20（中心 132 → 覆盖 122~142），落在 T2 下方 20px
            Label(_mainPage.transform, "Subtitle", "RTS 战斗原型 · 三阵营 · 纯地面作战", 12, TextAnchor.UpperLeft,
                MenuTheme.TextDim, leftAnchor,
                new Vector2(MenuTheme.PagePaddingX, 132f), new Vector2(560f, 20f));

            // 菜单列表：逐项按固定行高定位，与标题拉开距离
            float itemY = 60f;
            MenuItem(_mainPage.transform, "开始战役", "START CAMPAIGN", itemY, () => ShowPage(Page.Campaign));
            MenuItem(_mainPage.transform, "资产图鉴", "ASSET CODEX", itemY - MenuTheme.MenuItemHeight, () => ShowPage(Page.Codex));
            MenuItem(_mainPage.transform, "操作说明", "HOW TO PLAY", itemY - MenuTheme.MenuItemHeight * 2f, () => ShowPage(Page.Help));

            // 页脚
            Label(_mainPage.transform, "Foot",
                "P3 红警式玩法原型 · 开发期几何占位 · 42 项资产对齐设计概要 v1.1",
                MenuTheme.FontFoot, TextAnchor.LowerLeft, MenuTheme.TextDim,
                new Vector2(0f, 0f), new Vector2(MenuTheme.PagePaddingX, MenuTheme.PagePaddingBottom),
                new Vector2(900f, 20f));

            // 右下角阵营状态灯（直接定位，不用布局组）
            string[] codes = { "CN", "US", "RU" };
            Color[] colors = { MenuTheme.FactionCN, MenuTheme.FactionUS, MenuTheme.FactionRU };
            for (int s = 0; s < codes.Length; s++)
            {
                float sx = -MenuTheme.PagePaddingX - (codes.Length - 1 - s) * 80f;
                var item = Group("Status_" + codes[s], _mainPage.transform,
                    new Vector2(1f, 0f), new Vector2(sx, MenuTheme.PagePaddingBottom + 4f));
                item.GetComponent<RectTransform>().sizeDelta = new Vector2(62f, 18f);
                item.GetComponent<RectTransform>().pivot = new Vector2(1f, 0f);

                var dot = Panel("Dot", item, new Vector2(0f, 0.5f), Vector2.zero, new Vector2(5f, 5f));
                dot.color = colors[s];

                Label(item, "Code", codes[s], MenuTheme.FontFoot, TextAnchor.MiddleLeft,
                    MenuTheme.TextDim, new Vector2(0f, 0.5f), new Vector2(11f, 0f), new Vector2(50f, 16f));
            }
        }

        /// <summary>单条菜单项：中文 + 英文副标题 + 左侧金色竖条 + 悬停右移 + 键盘焦点。</summary>
        private Button MenuItem(Transform parent, string cn, string en, float y, UnityEngine.Events.UnityAction onClick)
        {
            var go = new GameObject("Item_" + cn, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = new Vector2(0f, 0.5f);
            rt.pivot = new Vector2(0f, 0.5f);
            rt.anchoredPosition = new Vector2(MenuTheme.PagePaddingX, y);
            rt.sizeDelta = new Vector2(MenuTheme.MenuItemWidth, MenuTheme.MenuItemHeight);

            // 透明点击区：alpha 不能为 0，否则 UGUI 不参与射线检测
            var hit = go.AddComponent<Image>();
            hit.color = new Color(0f, 0f, 0f, 0.004f);
            hit.raycastTarget = true;

            var btn = go.AddComponent<Button>();
            btn.targetGraphic = hit;
            btn.transition = Selectable.Transition.None;
            btn.onClick.AddListener(onClick);

            // 左侧金色竖条（悬停时显现）
            var bar = Panel("Bar", go.transform, new Vector2(0f, 0.5f), new Vector2(0f, 0f),
                new Vector2(2f, MenuTheme.MenuItemHeight));
            bar.rectTransform.pivot = new Vector2(0f, 0.5f);
            bar.color = Color.clear;

            var cnText = Label(go.transform, "Cn", cn, MenuTheme.FontMenuCn, TextAnchor.MiddleLeft,
                MenuTheme.Text, new Vector2(0f, 0.5f), new Vector2(16f, 10f), new Vector2(400f, 30f));
            var enText = Label(go.transform, "En", en, MenuTheme.FontMenuEn, TextAnchor.MiddleLeft,
                MenuTheme.TextDim, new Vector2(0f, 0.5f), new Vector2(16f, -14f), new Vector2(400f, 16f));

            var view = go.AddComponent<MenuItemView>();
            view.Configure(rt, bar, cnText, enText, MenuTheme.MenuItemHoverShift);

            _menuButtons.Add(btn);
            return btn;
        }

        /// <summary>键盘导航：上下键切换菜单项焦点，回车触发。仅在主菜单页生效。</summary>
        private void Update()
        {
            if (!_updateLogged)
            {
                _updateLogged = true;
                Debug.Log($"[Menu] Update 首次执行：mainPage={(_mainPage != null ? _mainPage.activeSelf.ToString() : "null")} " +
                          $"buttons={_menuButtons.Count} kb={(UnityEngine.InputSystem.Keyboard.current != null)}");
            }

            if (_mainPage == null || !_mainPage.activeSelf) return;
            if (_menuButtons.Count == 0) return;

            var kb = UnityEngine.InputSystem.Keyboard.current;
            if (kb == null) return;

            if (kb.downArrowKey.wasPressedThisFrame)
            {
                Debug.Log("[Menu] 按下下箭头");
                MoveFocus(1);
            }
            else if (kb.upArrowKey.wasPressedThisFrame)
            {
                MoveFocus(-1);
            }
            else if (kb.enterKey.wasPressedThisFrame || kb.numpadEnterKey.wasPressedThisFrame)
            {
                Debug.Log("[Menu] 按下回车");
                var es = UnityEngine.EventSystems.EventSystem.current;
                var cur = es != null ? es.currentSelectedGameObject : null;
                if (cur != null)
                {
                    var b = cur.GetComponent<Button>();
                    if (b != null && b.interactable) b.onClick.Invoke();
                }
                else if (_menuButtons.Count > 0 && _menuButtons[0] != null)
                {
                    _menuButtons[0].onClick.Invoke();
                }
            }
        }

        private bool _updateLogged;

        private void MoveFocus(int delta)
        {
            var es = UnityEngine.EventSystems.EventSystem.current;
            if (es == null) return;

            int current = -1;
            var cur = es.currentSelectedGameObject;
            if (cur != null)
            {
                for (int i = 0; i < _menuButtons.Count; i++)
                {
                    if (_menuButtons[i] != null && _menuButtons[i].gameObject == cur) { current = i; break; }
                }
            }

            int next = current < 0
                ? (delta > 0 ? 0 : _menuButtons.Count - 1)
                : (current + delta + _menuButtons.Count) % _menuButtons.Count;

            if (_menuButtons[next] != null)
            {
                es.SetSelectedGameObject(_menuButtons[next].gameObject);
            }
        }

        // ===================== 自定义战役 =====================

        private void BuildCampaignPage(Transform parent)
        {
            _campaignPage = PageRoot("CampaignPage", parent);

            // 页头
            var head = Group("Head", _campaignPage.transform,
                new Vector2(0f, 1f), new Vector2(MenuTheme.PagePaddingX, -MenuTheme.PagePaddingTop));
            Label(head, "Title", "自定义战役", MenuTheme.FontPageTitle, TextAnchor.UpperLeft,
                MenuTheme.TitleTop, new Vector2(0f, 1f), Vector2.zero, new Vector2(600f, 46f));
            Label(head, "Sub", "CUSTOM SKIRMISH · 单机对局配置", MenuTheme.FontPageSub, TextAnchor.UpperLeft,
                MenuTheme.TextDim, new Vector2(0f, 1f), new Vector2(0f, -44f), new Vector2(600f, 16f));

            Button(_campaignPage.transform, "返回主菜单", new Vector2(1f, 1f),
                new Vector2(-MenuTheme.PagePaddingX, -MenuTheme.PagePaddingTop), new Vector2(160f, 40f),
                () => ShowPage(Page.Main), ghost: true);

            // 左侧配置区：直接锚定页面左侧，扁平定位
            var leftAnchor = new Vector2(0f, 0.5f);

            _playerLabel = SectionLabel(_campaignPage.transform, 0, "玩家阵营");
            _playerRow = OptionRow(_campaignPage.transform, 0);

            _enemyLabel = SectionLabel(_campaignPage.transform, 1, "AI 阵营（自动排除玩家阵营）");
            _enemyRow = OptionRow(_campaignPage.transform, 1);

            SectionLabel(_campaignPage.transform, 2, "地图");
            var mapRow = OptionRow(_campaignPage.transform, 2);
            OptionChip(mapRow, "鎏金河谷", 240f, 0, () => { }, selected: true, locked: true);

            _moneyLabel = SectionLabel(_campaignPage.transform, 3, "开局资金");
            _moneyRow = OptionRow(_campaignPage.transform, 3);

            // 底部汇总 + 开始按钮
            _summary = Label(_campaignPage.transform, "Summary", "", 16, TextAnchor.MiddleLeft,
                MenuTheme.Accent, new Vector2(0f, 0f),
                new Vector2(MenuTheme.PagePaddingX, MenuTheme.PagePaddingBottom + 20f), new Vector2(900f, 26f));

            Button(_campaignPage.transform, "开始战役", new Vector2(1f, 0f),
                new Vector2(-MenuTheme.PagePaddingX, MenuTheme.PagePaddingBottom + 10f),
                new Vector2(200f, 52f), StartBattle, ghost: false);

            RebuildCampaignOptions();
        }

        /// <summary>区块标题。section 为 0..3，与 OptionRow 使用同一编号。</summary>
        private Text SectionLabel(Transform parent, int section, string text)
        {
            float y = 250f - section * 95f;
            var label = Label(parent, "Sec_" + section, text, MenuTheme.FontSection, TextAnchor.MiddleLeft,
                MenuTheme.TextDim, new Vector2(0f, 0.5f),
                new Vector2(MenuTheme.PagePaddingX, y), new Vector2(900f, 22f));
            return label;
        }

        /// <summary>选项行。与 SectionLabel 同编号，紧贴标题下方 32px。</summary>
        private RectTransform OptionRow(Transform parent, int section)
        {
            float y = 218f - section * 95f;
            var go = new GameObject("Row_" + section, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = new Vector2(0f, 0.5f);
            rt.pivot = new Vector2(0f, 1f);
            rt.anchoredPosition = new Vector2(MenuTheme.PagePaddingX, y);
            rt.sizeDelta = new Vector2(900f, 44f);
            return rt;
        }

        private void RebuildCampaignOptions()
        {
            if (_playerLabel != null)
                _playerLabel.text = $"玩家阵营：{FactionIds.ToDisplayName(_playerFaction)}";

            if (_enemyLabel != null)
            {
                _enemyLabel.text = _enemyRandom
                    ? "AI 阵营（自动排除玩家阵营）：随机"
                    : $"AI 阵营（自动排除玩家阵营）：{FactionIds.ToDisplayName(_enemyFaction)}";
            }

            if (_moneyLabel != null)
                _moneyLabel.text = $"开局资金：{MatchConfigLimits.MoneyOptions[_moneyIndex]:N0}";

            // 玩家阵营
            ClearChildren(_playerRow);
            int i = 0;
            foreach (var f in FactionIds.Playable)
            {
                var captured = f;
                OptionChip(_playerRow, FactionIds.ToDisplayName(f), 120f, i++,
                    () => { _playerFaction = captured; RebuildCampaignOptions(); },
                    selected: _playerFaction == f);
            }

            // AI 阵营：随机 + 三家，玩家阵营置灰
            ClearChildren(_enemyRow);
            i = 0;
            OptionChip(_enemyRow, "随机", 100f, i++,
                () => { _enemyRandom = true; RebuildCampaignOptions(); },
                selected: _enemyRandom);
            foreach (var f in FactionIds.Playable)
            {
                var captured = f;
                bool disabled = f == _playerFaction;
                OptionChip(_enemyRow, FactionIds.ToDisplayName(f), 120f, i++,
                    () => { _enemyRandom = false; _enemyFaction = captured; RebuildCampaignOptions(); },
                    selected: !_enemyRandom && _enemyFaction == f, disabled: disabled);
            }

            // 资金
            ClearChildren(_moneyRow);
            for (int m = 0; m < MatchConfigLimits.MoneyOptions.Length; m++)
            {
                int idx = m;
                OptionChip(_moneyRow, MatchConfigLimits.MoneyOptions[m].ToString("N0"), 120f, m,
                    () => { _moneyIndex = idx; RebuildCampaignOptions(); },
                    selected: _moneyIndex == m);
            }

            if (_summary != null)
            {
                string enemy = _enemyRandom
                    ? $"随机（{FactionIds.ToDisplayName(ResolveEnemy())}）"
                    : FactionIds.ToDisplayName(_enemyFaction);
                _summary.text =
                    $"{FactionIds.ToDisplayName(_playerFaction)}  vs  {enemy}   ·   鎏金河谷   ·   开局 {MatchConfigLimits.MoneyOptions[_moneyIndex]:N0}";
            }
        }

        /// <summary>选项按钮：选中金描边，禁用灰显。按 index 横向排布，不用布局组。</summary>
        private void OptionChip(Transform parent, string text, float width, int index,
            UnityEngine.Events.UnityAction onClick, bool selected = false, bool disabled = false, bool locked = false)
        {
            var go = new GameObject("Chip_" + text, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = new Vector2(0f, 1f);
            rt.pivot = new Vector2(0f, 1f);
            rt.anchoredPosition = new Vector2(index * (width + 10f), 0f);
            rt.sizeDelta = new Vector2(width, 40f);

            var img = go.AddComponent<Image>();
            img.color = selected
                ? MenuTheme.Alpha(MenuTheme.Accent, 0.14f)
                : MenuTheme.Alpha(Color.white, 0.03f);

            var btn = go.AddComponent<Button>();
            btn.targetGraphic = img;
            btn.transition = Selectable.Transition.None;
            if (!disabled && !locked) btn.onClick.AddListener(onClick);
            btn.interactable = !disabled && !locked;

            // 选中态：金色描边用四边细条模拟
            if (selected)
            {
                Edge(go.transform, new Vector2(0.5f, 1f), Vector2.zero, new Vector2(width, 1f), MenuTheme.Accent);
                Edge(go.transform, new Vector2(0.5f, 0f), Vector2.zero, new Vector2(width, 1f), MenuTheme.Accent);
                Edge(go.transform, new Vector2(0f, 0.5f), Vector2.zero, new Vector2(1f, 40f), MenuTheme.Accent);
                Edge(go.transform, new Vector2(1f, 0.5f), Vector2.zero, new Vector2(1f, 40f), MenuTheme.Accent);
            }

            var color = disabled ? MenuTheme.Alpha(MenuTheme.TextDim, 0.45f)
                       : selected ? MenuTheme.TextBright
                       : MenuTheme.Text;
            Label(go.transform, "Text", text, 15, TextAnchor.MiddleCenter, color,
                new Vector2(0.5f, 0.5f), Vector2.zero, new Vector2(width, 40f));
        }

        private static void Edge(Transform parent, Vector2 anchor, Vector2 pos, Vector2 size, Color color)
        {
            var e = Panel("Edge", parent, anchor, pos, size);
            e.color = color;
        }

        // ===================== 资产图鉴 =====================

        private void BuildCodexPage(Transform parent)
        {
            _codexPage = PageRoot("CodexPage", parent);

            var head = Group("Head", _codexPage.transform,
                new Vector2(0f, 1f), new Vector2(MenuTheme.PagePaddingX, -MenuTheme.PagePaddingTop));
            Label(head, "Title", "资产图鉴", MenuTheme.FontPageTitle, TextAnchor.UpperLeft,
                MenuTheme.TitleTop, new Vector2(0f, 1f), Vector2.zero, new Vector2(600f, 46f));
            Label(head, "Sub", "ASSET CODEX · 三阵营各 11 项 + 通用 9 项 = 42", MenuTheme.FontPageSub,
                TextAnchor.UpperLeft, MenuTheme.TextDim, new Vector2(0f, 1f), new Vector2(0f, -44f),
                new Vector2(800f, 16f));

            Button(_codexPage.transform, "返回", new Vector2(1f, 1f),
                new Vector2(-MenuTheme.PagePaddingX, -MenuTheme.PagePaddingTop), new Vector2(120f, 40f),
                () => ShowPage(Page.Main), ghost: true);

            // 内容区：三阵营 + 通用，逐组列出（扁平定位，锚定页面左上）
            float y = -100f;
            y = CodexGroup(_codexPage.transform, "中国 CN", FactionId.CN, MenuTheme.FactionCN, y);
            y = CodexGroup(_codexPage.transform, "美国 US", FactionId.US, MenuTheme.FactionUS, y);
            y = CodexGroup(_codexPage.transform, "俄罗斯 RU", FactionId.RU, MenuTheme.FactionRU, y);
            y = CodexGroup(_codexPage.transform, "通用 GEN", FactionId.GEN, MenuTheme.FactionGEN, y);
        }

        private float CodexGroup(Transform parent, string title, FactionId faction, Color color, float y)
        {
            var head = Group("CodexHead_" + faction, parent, new Vector2(0f, 1f),
                new Vector2(MenuTheme.PagePaddingX, y));
            head.GetComponent<RectTransform>().sizeDelta = new Vector2(600f, 26f);
            var dot = Panel("Dot", head, new Vector2(0f, 0.5f), Vector2.zero, new Vector2(8f, 8f));
            dot.color = color;
            Label(head, "Name", title, 18, TextAnchor.MiddleLeft, MenuTheme.TextBright,
                new Vector2(0f, 0.5f), new Vector2(18f, 0f), new Vector2(300f, 26f));

            y -= 30f;

            // 逐项一行：编号 + 名称 + 造价 + 伤害/HP
            var assets = new System.Collections.Generic.List<AssetDefinition>(AssetRegistry.ByFaction(faction));
            assets.Sort((a, b) => string.CompareOrdinal(a.code, b.code));

            const float colW = 440f;
            const float rowH = 26f;
            int col = 0;
            float x = MenuTheme.PagePaddingX;
            foreach (var a in assets)
            {
                if (a == null) continue;
                if (col >= 4) { col = 0; x = MenuTheme.PagePaddingX; y -= rowH; }

                string stat = a.damage > 0
                    ? $"造价 {a.cost}  伤害 {a.damage}"
                    : (a.hitPoints > 0 ? $"造价 {(a.cost > 0 ? a.cost.ToString() : "—")}  HP {a.hitPoints}" : "不可建造");

                Label(parent, "C_" + a.code, $"{a.code}  {a.displayName}", 12, TextAnchor.MiddleLeft,
                    MenuTheme.Text, new Vector2(0f, 1f), new Vector2(x, y), new Vector2(230f, 22f));
                Label(parent, "S_" + a.code, stat, 11, TextAnchor.MiddleLeft,
                    MenuTheme.TextDim, new Vector2(0f, 1f), new Vector2(x + 232f, y), new Vector2(190f, 22f));

                x += colW;
                col++;
            }

            y -= rowH + 14f;
            return y;
        }

        // ===================== 操作说明 =====================

        private void BuildHelpPage(Transform parent)
        {
            _helpPage = PageRoot("HelpPage", parent);

            var head = Group("Head", _helpPage.transform,
                new Vector2(0f, 1f), new Vector2(MenuTheme.PagePaddingX, -MenuTheme.PagePaddingTop));
            Label(head, "Title", "操作说明", MenuTheme.FontPageTitle, TextAnchor.UpperLeft,
                MenuTheme.TitleTop, new Vector2(0f, 1f), Vector2.zero, new Vector2(600f, 46f));
            Label(head, "Sub", "HOW TO PLAY · 红警式鼠标操作", MenuTheme.FontPageSub, TextAnchor.UpperLeft,
                MenuTheme.TextDim, new Vector2(0f, 1f), new Vector2(0f, -44f), new Vector2(800f, 16f));

            Button(_helpPage.transform, "返回", new Vector2(1f, 1f),
                new Vector2(-MenuTheme.PagePaddingX, -MenuTheme.PagePaddingTop), new Vector2(120f, 40f),
                () => ShowPage(Page.Main), ghost: true);

            string text =
                "鼠标\n" +
                "  左键点击己方单位：单选；按住 Shift 追加选择\n" +
                "  左键按住拖拽：框选己方单位\n" +
                "  左键点空地：移动；点敌方单位 / 建筑：攻击（射程外自动接近）\n" +
                "  左键点矿脉：选中的采矿车前往采集\n" +
                "  右键：取消建筑放置 / 取消当前选择\n\n" +
                "键盘\n" +
                "  1 / 2 / 3  训练基础步兵 / 工程师 / 特种兵\n" +
                "  4 / 5 / 6  生产主战坦克 / 轻型坦克 / 步战车\n" +
                "  空格  暂停 / 继续；Esc  返回菜单\n\n" +
                "经济\n" +
                "  采矿车靠近矿脉自动装载：黄金 15/秒、宝石 25/秒、油田 10/秒，满仓 600 回精炼厂卸货\n" +
                "  下单瞬间扣费；未开工的队列项可取消并全额退款\n" +
                "  断电（耗电 > 供电）时生产与建造速度降至 45%\n\n" +
                "城墙\n" +
                "  阻挡所有地面单位，不分敌我；己方无路可走时停在墙前并提示，不会攻击自家城墙";

            var label = Label(_helpPage.transform, "HelpText", text, 16, TextAnchor.UpperLeft,
                MenuTheme.Text, new Vector2(0f, 1f),
                new Vector2(MenuTheme.PagePaddingX, -110f), new Vector2(1100f, 780f));
            label.lineSpacing = 1.45f;
        }

        // ===================== 页面切换 =====================

        private void ShowPage(Page page)
        {
            if (_mainPage != null) _mainPage.SetActive(page == Page.Main);
            if (_campaignPage != null) _campaignPage.SetActive(page == Page.Campaign);
            if (_codexPage != null) _codexPage.SetActive(page == Page.Codex);
            if (_helpPage != null) _helpPage.SetActive(page == Page.Help);

            if (page == Page.Campaign) RebuildCampaignOptions();
        }

        /// <summary>供无人值守截图脚本切换页面。</summary>
        public void ShowPageForCapture(Page page) => ShowPage(page);

        // ===================== 对局启动 =====================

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

        // ===================== UI 构建工具 =====================

        private static GameObject PageRoot(string name, Transform parent)
        {
            var go = new GameObject(name, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
            return go;
        }

        private static Transform Group(string name, Transform parent, Vector2 anchor, Vector2 pos)
        {
            var go = new GameObject(name, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.anchoredPosition = pos;
            rt.sizeDelta = new Vector2(100f, 100f);
            return go.transform;
        }

        private static Image Panel(string name, Transform parent, Vector2 anchor, Vector2 pos, Vector2 size)
        {
            var go = new GameObject(name, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.anchoredPosition = pos;
            rt.sizeDelta = size;
            var img = go.AddComponent<Image>();
            img.raycastTarget = false;
            return img;
        }

        private static Text Label(Transform parent, string name, string content, int fontSize,
            TextAnchor align, Color color, Vector2 anchor, Vector2 pos, Vector2 boxSize)
        {
            var text = UIFont.CreateText(parent, name);
            var rt = text.rectTransform;
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.anchoredPosition = pos;
            rt.sizeDelta = boxSize;
            text.text = content;
            text.fontSize = fontSize;
            text.alignment = align;
            text.color = color;
            return text;
        }

        private static Button Button(Transform parent, string label, Vector2 anchor, Vector2 pos,
            Vector2 size, UnityEngine.Events.UnityAction onClick, bool ghost)
        {
            var go = new GameObject("Btn_" + label, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.anchoredPosition = pos;
            rt.sizeDelta = size;

            var img = go.AddComponent<Image>();
            img.color = ghost ? MenuTheme.Alpha(Color.white, 0.04f) : MenuTheme.Alpha(MenuTheme.Accent, 0.18f);

            var btn = go.AddComponent<Button>();
            btn.targetGraphic = img;
            btn.transition = Selectable.Transition.None;
            btn.onClick.AddListener(onClick);

            // 边框
            Edge(go.transform, new Vector2(0.5f, 1f), Vector2.zero, new Vector2(size.x, 1f),
                ghost ? MenuTheme.Alpha(Color.white, 0.14f) : MenuTheme.Accent);
            Edge(go.transform, new Vector2(0.5f, 0f), Vector2.zero, new Vector2(size.x, 1f),
                ghost ? MenuTheme.Alpha(Color.white, 0.14f) : MenuTheme.Accent);
            Edge(go.transform, new Vector2(0f, 0.5f), Vector2.zero, new Vector2(1f, size.y),
                ghost ? MenuTheme.Alpha(Color.white, 0.14f) : MenuTheme.Accent);
            Edge(go.transform, new Vector2(1f, 0.5f), Vector2.zero, new Vector2(1f, size.y),
                ghost ? MenuTheme.Alpha(Color.white, 0.14f) : MenuTheme.Accent);

            Label(go.transform, "Text", label, 16, TextAnchor.MiddleCenter,
                ghost ? MenuTheme.Text : MenuTheme.TextBright,
                new Vector2(0.5f, 0.5f), Vector2.zero, size);

            var hover = go.AddComponent<ButtonHover>();
            hover.Configure(img, ghost);
            return btn;
        }

        private static void ClearChildren(RectTransform parent)
        {
            if (parent == null) return;
            for (int i = parent.childCount - 1; i >= 0; i--)
            {
                Destroy(parent.GetChild(i).gameObject);
            }
        }
    }
}
