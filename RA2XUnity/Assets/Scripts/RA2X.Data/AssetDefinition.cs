using RA2X.Core;
using UnityEngine;

namespace RA2X.Data
{
    /// <summary>
    /// 单条资产定义。数值语义见 docs/01-产品与设计/游戏设计概要.md 第 8 节：
    /// 0 与 -1 含义不同，判断可攻击必须用 > 0 而不是 != 0。
    /// </summary>
    [CreateAssetMenu(menuName = "RA2X/Asset Definition", fileName = "NEW_ASSET")]
    public class AssetDefinition : ScriptableObject
    {
        [Header("标识")]
        [Tooltip("唯一编号，如 CN_VEH_001，必须与文件名一致")]
        public string code;
        [Tooltip("中文显示名")]
        public string displayName;
        [Tooltip("定位，如 主战坦克")]
        public string role;
        public AssetCategory category;
        public FactionId faction;

        [Header("经济")]
        [Tooltip(">0 造价 / -1 不可建造")]
        public int cost = -1;
        [Tooltip(">0 占人口 / 0 不占 / -1 无此概念")]
        public int population;
        [Tooltip(">0 耗电 / 0 不耗电")]
        public int powerDrain;
        [Tooltip(">0 供电 / 0 不供电")]
        public int powerSupply;

        [Header("战斗")]
        [Tooltip(">0 攻击力 / 0 不攻击 / -1 无此概念")]
        public int damage;
        [Tooltip(">0 HP / -1 无此概念")]
        public int hitPoints = -1;
        [Tooltip(">0 攻击距离 / 0 不攻击 / -1 无此概念")]
        public float range;
        [Tooltip(">0 射击间隔秒 / 0 不攻击")]
        public float fireInterval;
        [Tooltip(">0 移动速度 / 0 不可移动")]
        public float moveSpeed;
        [Tooltip("碰撞与框选半径")]
        public float radius = 1f;

        [Header("投放")]
        public Sprite portrait;
        public GameObject unitPrefab;
        public string[] prerequisites = new string[0];
        [Tooltip("建筑 7 / 防御 5 / 步兵 1~5 / 载具 4")]
        public float buildSeconds;

        public bool IsBuildable => cost > 0;
        public bool CanAttack => damage > 0;
        public bool IsMobile => moveSpeed > 0f;

        /// <summary>是否阻挡地面单位通行（建筑、防御、城墙）。</summary>
        public bool BlocksGround => category == AssetCategory.Building || category == AssetCategory.Defense;
    }
}
