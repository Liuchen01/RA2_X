using RA2X.Core;
using UnityEngine;

namespace RA2X.Data
{
    /// <summary>
    /// 阵营配置。两套颜色必须分开：representativeColor 用于菜单，
    /// battleColor 用于战场染色，混用会破坏视觉规范。
    /// </summary>
    [CreateAssetMenu(menuName = "RA2X/Faction Definition", fileName = "Faction_NEW")]
    public class FactionDefinition : ScriptableObject
    {
        public FactionId id;
        public string displayName;

        [Header("颜色")]
        [Tooltip("菜单代表色，用于阵营卡描边与图鉴页签")]
        public Color representativeColor = Color.white;
        [Tooltip("战场染色，要求高饱和、易区分敌我")]
        public Color battleColor = Color.white;

        [Header("属性系数")]
        [Tooltip("只作用于 HP，伤害已在资产表中定值")]
        public float hitPointMultiplier = 1f;
        [Tooltip("只作用于移动速度")]
        public float moveSpeedMultiplier = 1f;

        [Header("初始编队")]
        public string[] startingUnits = new string[0];
        public string[] startingBuildings = new string[0];
    }
}
