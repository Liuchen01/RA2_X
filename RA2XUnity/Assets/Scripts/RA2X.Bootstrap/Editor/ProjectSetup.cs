using RA2X.Data;
using RA2X.Core;
using UnityEditor;
using UnityEngine;

namespace RA2X.Bootstrap.Editor
{
    /// <summary>
    /// 一键应用工程设置：Active Input Handling = New、IL2CPP、Linear 色彩空间。
    /// 菜单：RA2X → Setup → Apply Project Settings
    /// </summary>
    public static class ProjectSetup
    {
        [MenuItem("RA2X/Setup/Apply Project Settings")]
        public static void Apply()
        {
            // Active Input Handling: 0=Old, 1=New, 2=Both
            var playerSettings = AssetDatabase.LoadAllAssetsAtPath("ProjectSettings/ProjectSettings.asset");
            if (playerSettings != null && playerSettings.Length > 0)
            {
                var so = new SerializedObject(playerSettings[0]);
                var prop = so.FindProperty("activeInputHandler");
                if (prop != null && prop.intValue != 1)
                {
                    prop.intValue = 1; // Input System Package (New)
                    so.ApplyModifiedPropertiesWithoutUndo();
                    Debug.Log("[ProjectSetup] Active Input Handling 已设为 Input System Package (New)");
                }
            }

            // 色彩空间
            if (PlayerSettings.colorSpace != ColorSpace.Linear)
            {
                PlayerSettings.colorSpace = ColorSpace.Linear;
                Debug.Log("[ProjectSetup] Color Space 已设为 Linear");
            }

            // 脚本后端
            if (PlayerSettings.GetScriptingBackend(BuildTargetGroup.Standalone) != ScriptingImplementation.IL2CPP)
            {
                PlayerSettings.SetScriptingBackend(BuildTargetGroup.Standalone, ScriptingImplementation.IL2CPP);
                Debug.Log("[ProjectSetup] Scripting Backend 已设为 IL2CPP");
            }

            // 产品名
            PlayerSettings.productName = "RA2X";
            PlayerSettings.companyName = "RA2X";

            AssetDatabase.SaveAssets();
            Debug.Log("[ProjectSetup] 工程设置应用完成（部分设置需重启编辑器生效）");
        }

        [MenuItem("RA2X/Setup/Validate Assets")]
        public static void ValidateAssets()
        {
            var catalog = AssetDatabase.LoadAssetAtPath<AssetCatalog>("Assets/Resources/AssetCatalog.asset");
            if (catalog == null)
            {
                Debug.LogError("[Validate] 未找到 AssetCatalog，请先执行 RA2X → Generate → All Data");
                return;
            }

            int total = catalog.assets.Length;
            int cn = 0, us = 0, ru = 0, gen = 0;
            foreach (var a in catalog.assets)
            {
                if (a == null) continue;
                switch (a.faction)
                {
                    case FactionId.CN: cn++; break;
                    case FactionId.US: us++; break;
                    case FactionId.RU: ru++; break;
                    default: gen++; break;
                }
                if (a.code != a.name)
                {
                    Debug.LogWarning($"[Validate] 编号与文件名不一致：{a.code} / {a.name}");
                }
            }

            bool ok = total == 42 && cn == 11 && us == 11 && ru == 11 && gen == 9;
            string msg = $"[Validate] 总数={total} CN={cn} US={us} RU={ru} GEN={gen} " +
                         $"（期望 42 / 11 / 11 / 11 / 9）→ {(ok ? "通过" : "不通过")}";
            if (ok) Debug.Log(msg); else Debug.LogError(msg);

            int mines = 0;
            foreach (var m in catalog.maps)
            {
                if (m == null) continue;
                mines += m.resourcePoints != null ? m.resourcePoints.Length : 0;
                Debug.Log($"[Validate] 地图 {m.displayName}({m.mapId}) 矿脉 {m.resourcePoints.Length} 总储量 {m.TotalResourceAmount}");
            }
        }
    }
}
