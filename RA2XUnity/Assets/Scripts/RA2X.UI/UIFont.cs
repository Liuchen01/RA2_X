using UnityEngine;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 运行时 UI 字体与文本构建工具。
    /// Unity 内置 Arial 不含中文字形，直接用会显示方块。
    /// 这里优先用工程内置中文字体，其次回退到系统字体（Windows 的微软雅黑）。
    /// 正式发布前应把有商用授权的中文字体放到 Assets/Resources/Fonts/ChineseFont.ttf。
    /// </summary>
    public static class UIFont
    {
        private static Font _cached;
        private static bool _tried;

        public static Font Get()
        {
            if (_tried) return _cached;
            _tried = true;

            // 1. 工程内置字体（放 Assets/Resources/Fonts/ChineseFont 下即可按名加载）
            _cached = Resources.Load<Font>("Fonts/ChineseFont");
            if (_cached != null) return _cached;

            // 2. 系统字体回退：Windows 常见中文字体
            string[] candidates = { "Microsoft YaHei UI", "Microsoft YaHei", "SimHei", "SimSun", "Arial Unicode MS" };
            try
            {
                _cached = Font.CreateDynamicFontFromOSFont(candidates, 32);
            }
            catch
            {
                _cached = null;
            }

            // 3. 最后回退到内置字体（中文可能显示为方块，但不至于崩溃）
            if (_cached == null) _cached = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
            return _cached;
        }

        /// <summary>
        /// 创建 Text。注意 Text 是 Graphic，添加时会自动带 RectTransform，
        /// 不能再次 AddComponent&lt;RectTransform&gt;，否则返回 null。
        /// </summary>
        public static Text CreateText(Transform parent, string name)
        {
            var go = new GameObject(name, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var text = go.AddComponent<Text>();
            text.font = Get();
            text.color = new Color(0.85f, 0.83f, 0.78f);
            text.raycastTarget = false;
            text.horizontalOverflow = HorizontalWrapMode.Overflow;
            text.verticalOverflow = VerticalWrapMode.Overflow;
            return text;
        }

        /// <summary>设置 Text 的锚点与尺寸。</summary>
        public static void Anchor(Text text, Vector2 anchor, Vector2 anchoredPos, Vector2 size)
        {
            var rt = text.rectTransform;
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.anchoredPosition = anchoredPos;
            rt.sizeDelta = size;
        }
    }
}
