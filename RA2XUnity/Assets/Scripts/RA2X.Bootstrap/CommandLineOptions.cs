using RA2X.Core;
using RA2X.Data;
using UnityEngine;

namespace RA2X.Bootstrap
{
    /// <summary>
    /// 命令行开关解析。用于无人值守验收，避免依赖 GUI 自动点击。
    /// 支持：-ra2xautostart（菜单自动开局）、-ra2xconfig "CN,RU,GoldenValley,10000"。
    /// </summary>
    public static class CommandLineOptions
    {
        public static bool AutoStart
        {
            get { return HasArg("-ra2xautostart"); }
        }

        /// <summary>-ra2xshot：自动遍历菜单页并截图，用于无人值守验收。</summary>
        public static bool ShotMode
        {
            get { return HasArg("-ra2xshot"); }
        }

        /// <summary>解析 -ra2xconfig，格式：玩家,敌方,地图,资金。解析失败返回 null。</summary>
        public static MatchConfig ParseConfig()
        {
            string raw = GetArgValue("-ra2xconfig");
            if (string.IsNullOrEmpty(raw)) return null;

            var parts = raw.Split(',');
            if (parts.Length < 4) return null;

            FactionId player, enemy;
            if (!FactionIds.TryParse(parts[0], out player)) return null;
            if (!FactionIds.TryParse(parts[1], out enemy)) return null;

            int money;
            if (!int.TryParse(parts[3], out money)) money = 10000;

            return new MatchConfig
            {
                playerFaction = player,
                enemyFaction = enemy,
                mapId = parts[2].Trim(),
                startMoney = money
            };
        }

        private static bool HasArg(string name)
        {
            var args = System.Environment.GetCommandLineArgs();
            foreach (var a in args)
            {
                if (string.Equals(a, name, System.StringComparison.OrdinalIgnoreCase)) return true;
            }
            return false;
        }

        private static string GetArgValue(string name)
        {
            var args = System.Environment.GetCommandLineArgs();
            for (int i = 0; i < args.Length - 1; i++)
            {
                if (string.Equals(args[i], name, System.StringComparison.OrdinalIgnoreCase))
                {
                    return args[i + 1];
                }
            }
            return null;
        }
    }
}
