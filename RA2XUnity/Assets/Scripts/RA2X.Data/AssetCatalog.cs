using UnityEngine;

namespace RA2X.Data
{
    /// <summary>
    /// 资产清单容器。放在 Assets/Resources/AssetCatalog.asset，
    /// 由 RA2X → Generate → Assets 生成，运行时由 AssetDatabase 加载。
    /// 用显式引用代替反射查找，避免打包后资源被剥离。
    /// </summary>
    [CreateAssetMenu(menuName = "RA2X/Asset Catalog", fileName = "AssetCatalog")]
    public class AssetCatalog : ScriptableObject
    {
        public AssetDefinition[] assets = new AssetDefinition[0];
        public FactionDefinition[] factions = new FactionDefinition[0];
        public MapDefinition[] maps = new MapDefinition[0];
    }
}
