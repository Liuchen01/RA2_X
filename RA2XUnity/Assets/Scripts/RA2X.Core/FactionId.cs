using System;

namespace RA2X.Core
{
    /// <summary>阵营标识。GEN 为三阵营共用资产。</summary>
    public enum FactionId
    {
        CN = 0,
        US = 1,
        RU = 2,
        GEN = 3
    }

    /// <summary>资产分类。Air 已于 2026-11-28 随空军层整体删除。</summary>
    public enum AssetCategory
    {
        Infantry = 0,
        Vehicle = 1,
        Building = 2,
        Defense = 3,
        Neutral = 4,
        Effect = 5
    }

    /// <summary>单位在地面上的定位，用于索敌与目标过滤。</summary>
    public enum UnitLayer
    {
        Ground = 0
    }

    public static class FactionIds
    {
        /// <summary>可用于玩家选择的三个主阵营，不含 GEN。</summary>
        public static readonly FactionId[] Playable = { FactionId.CN, FactionId.US, FactionId.RU };

        public static string ToCode(FactionId id)
        {
            switch (id)
            {
                case FactionId.CN: return "CN";
                case FactionId.US: return "US";
                case FactionId.RU: return "RU";
                default: return "GEN";
            }
        }

        public static string ToDisplayName(FactionId id)
        {
            switch (id)
            {
                case FactionId.CN: return "中国";
                case FactionId.US: return "美国";
                case FactionId.RU: return "俄罗斯";
                default: return "通用";
            }
        }

        public static bool TryParse(string text, out FactionId id)
        {
            id = FactionId.CN;
            if (string.IsNullOrWhiteSpace(text)) return false;
            switch (text.Trim().ToUpperInvariant())
            {
                case "CN": id = FactionId.CN; return true;
                case "US": id = FactionId.US; return true;
                case "RU": id = FactionId.RU; return true;
                case "GEN": id = FactionId.GEN; return true;
                default: return false;
            }
        }
    }
}
