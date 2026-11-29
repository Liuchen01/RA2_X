using UnityEngine;

namespace RA2X.UI
{
    /// <summary>
    /// 菜单视觉主题。色值与尺寸取自 asset/index.html 原型与 docs/03-开发指南/菜单视觉规范.md。
    /// 基准分辨率 1920×1080，所有尺寸按此设计稿标注。
    /// </summary>
    public static class MenuTheme
    {
        // ---------- 色板 ----------
        public static readonly Color Bg = Hex("#07080A");
        public static readonly Color BgCenter = Hex("#12141A");
        public static readonly Color Accent = Hex("#E8A33D");
        public static readonly Color Text = Hex("#D8D3C8");
        public static readonly Color TextDim = Hex("#7D7768");
        public static readonly Color TextBright = Hex("#F4EFE3");
        public static readonly Color TitleTop = Hex("#FBFAF0");
        public static readonly Color TitleBottom = Hex("#C98F3E");
        public static readonly Color Danger = Hex("#DC4642");

        // 阵营代表色（菜单）
        public static readonly Color FactionCN = Hex("#C8392B");
        public static readonly Color FactionUS = Hex("#3C6FB4");
        public static readonly Color FactionRU = Hex("#8B5AA4");
        public static readonly Color FactionGEN = Hex("#96918A");

        // ---------- 字号 ----------
        public const int FontTitle = 76;
        public const int FontMenuCn = 22;
        public const int FontMenuEn = 10;
        public const int FontBrandCn = 15;
        public const int FontBrandEn = 9;
        public const int FontPageTitle = 36;
        public const int FontPageSub = 10;
        public const int FontSection = 13;
        public const int FontBody = 15;
        public const int FontSmall = 10;
        public const int FontFoot = 10;

        // ---------- 布局 ----------
        public const float PagePaddingX = 60f;
        public const float PagePaddingTop = 26f;
        public const float PagePaddingBottom = 26f;
        public const float MenuItemWidth = 430f;
        public const float MenuItemHeight = 62f;
        public const float MenuItemHoverShift = 8f;

        /// <summary>半透明派生。不要在手写处 new Color(r,g,b,a)。</summary>
        public static Color Alpha(Color c, float a)
        {
            return new Color(c.r, c.g, c.b, a);
        }

        /// <summary>把 #RRGGBB 解析为 Color。</summary>
        public static Color Hex(string hex)
        {
            if (string.IsNullOrEmpty(hex)) return Color.white;
            if (hex[0] == '#') hex = hex.Substring(1);
            if (hex.Length < 6) return Color.white;
            int r = System.Convert.ToInt32(hex.Substring(0, 2), 16);
            int g = System.Convert.ToInt32(hex.Substring(2, 2), 16);
            int b = System.Convert.ToInt32(hex.Substring(4, 2), 16);
            return new Color(r / 255f, g / 255f, b / 255f, 1f);
        }
    }
}
