using System;
using UnityEngine;

namespace RA2X.Data
{
    /// <summary>地图上的一个资源点。</summary>
    [Serializable]
    public class ResourcePointSpec
    {
        public string label = "矿脉";
        [Tooltip("黄金 15/秒 6500 总储量；宝石 25/秒 5000；油田 10/秒 3500")]
        public int perSecond = 15;
        public int totalAmount = 6500;
        public Color tint = new Color(0.91f, 0.64f, 0.24f);
        public Vector3 position;
    }

    /// <summary>
    /// 地图定义。单战斗场景 + 本资产切换布局，新增地图只加一条定义。
    /// 当前只有一张地图：鎏金河谷（GoldenValley）。
    /// </summary>
    [CreateAssetMenu(menuName = "RA2X/Map Definition", fileName = "Map_NEW")]
    public class MapDefinition : ScriptableObject
    {
        public string mapId = "GoldenValley";
        public string displayName = "鎏金河谷";

        [Header("出生点")]
        public Vector3 playerSpawn = new Vector3(-40f, 0f, -40f);
        public Vector3 enemySpawn = new Vector3(40f, 0f, 40f);

        [Header("资源点（P0 仅展示，P1 接入采矿）")]
        public ResourcePointSpec[] resourcePoints = new ResourcePointSpec[0];

        public int TotalResourceAmount
        {
            get
            {
                int sum = 0;
                if (resourcePoints != null)
                {
                    foreach (var p in resourcePoints) sum += p.totalAmount;
                }
                return sum;
            }
        }
    }
}
