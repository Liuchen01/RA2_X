using RA2X.Core;
using UnityEngine;

namespace RA2X.Battle
{
    /// <summary>
    /// 场景内调试用配置。从编辑器直接 Play Battle.unity 时使用；
    /// 从菜单进入时由 GameFlow 注入，不使用本资产。
    /// </summary>
    [CreateAssetMenu(menuName = "RA2X/Debug Match Config", fileName = "DebugMatchConfig")]
    public class MatchConfigAsset : ScriptableObject
    {
        public FactionId playerFaction = FactionId.CN;
        public FactionId enemyFaction = FactionId.RU;
        public int startMoney = 10000;
        public string mapId = "GoldenValley";
    }
}
