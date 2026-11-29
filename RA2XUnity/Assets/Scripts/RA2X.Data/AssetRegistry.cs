using RA2X.Core;
using System.Collections.Generic;
using System.Linq;
using UnityEngine;

namespace RA2X.Data
{
    /// <summary>
    /// 运行时资产查询入口。首次访问时加载 Assets/Data/Assets 下全部 AssetDefinition
    /// 并缓存为 code → definition 字典。
    /// 注意：Resources.LoadAll 只覆盖 Resources 目录，本类改用序列化引用集合，
    /// 由编辑器脚本在生成资产时写入 AssetCatalog。
    /// </summary>
    public static class AssetRegistry
    {
        private static readonly List<AssetDefinition> _all = new List<AssetDefinition>();
        private static readonly Dictionary<string, AssetDefinition> _byCode =
            new Dictionary<string, AssetDefinition>();
        private static bool _loaded;

        /// <summary>全部资产（只读）。</summary>
        public static IReadOnlyList<AssetDefinition> All
        {
            get { EnsureLoaded(); return _all; }
        }

        /// <summary>已加载资产数量，用于自检。</summary>
        public static int Count
        {
            get { EnsureLoaded(); return _all.Count; }
        }

        public static IEnumerable<AssetDefinition> ByFaction(FactionId faction, AssetCategory? category = null)
        {
            EnsureLoaded();
            return _all.Where(a =>
                a != null &&
                a.faction == faction &&
                (category == null || a.category == category.Value));
        }

        public static AssetDefinition ByCode(string code)
        {
            EnsureLoaded();
            if (string.IsNullOrEmpty(code)) return null;
            AssetDefinition def;
            return _byCode.TryGetValue(code, out def) ? def : null;
        }

        /// <summary>按分类取某阵营可建造项，供生产面板使用。</summary>
        public static IEnumerable<AssetDefinition> BuildableOf(FactionId faction, AssetCategory category)
        {
            return ByFaction(faction, category).Where(a => a.IsBuildable);
        }

        /// <summary>由编辑器生成脚本注入资产清单；运行时若未注入则尝试自动发现。</summary>
        public static void Register(IEnumerable<AssetDefinition> definitions)
        {
            _all.Clear();
            _byCode.Clear();
            if (definitions != null)
            {
                foreach (var def in definitions)
                {
                    if (def == null || string.IsNullOrEmpty(def.code)) continue;
                    if (_byCode.ContainsKey(def.code))
                    {
                        Debug.LogWarning($"[AssetDatabase] 重复编号：{def.code}，已跳过后者");
                        continue;
                    }
                    _all.Add(def);
                    _byCode.Add(def.code, def);
                }
            }
            _loaded = true;
        }

        public static void Clear()
        {
            _all.Clear();
            _byCode.Clear();
            _loaded = false;
        }

        private static void EnsureLoaded()
        {
            if (_loaded) return;
            // 运行时兜底：编辑器生成脚本会写入 AssetCatalog 资产，
            // 若未生成则从 Resources 加载（允许为空，不抛异常）。
            var catalog = Resources.Load<AssetCatalog>("AssetCatalog");
            Register(catalog != null ? catalog.assets : null);
        }
    }
}
