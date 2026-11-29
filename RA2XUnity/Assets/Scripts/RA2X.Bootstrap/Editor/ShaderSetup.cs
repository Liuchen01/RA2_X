using UnityEditor;
using UnityEngine;
using UnityEngine.Rendering;

namespace RA2X.Bootstrap.Editor
{
    /// <summary>
    /// 把运行时用到的 Shader 加入 Graphics Settings 的 Always Included Shaders。
    /// 否则打包后 Shader.Find("Standard") 返回 null，所有程序化物体变成品红色。
    /// 菜单：RA2X → Setup → Ensure Shaders
    /// </summary>
    public static class ShaderSetup
    {
        private static readonly string[] RequiredShaders =
        {
            "Standard",
            "Sprites/Default",
            "Unlit/Color",
            "UI/Default"
        };

        [MenuItem("RA2X/Setup/Ensure Shaders")]
        public static void EnsureShaders()
        {
            var graphicsSettings = AssetDatabase.LoadAllAssetsAtPath("ProjectSettings/GraphicsSettings.asset");
            if (graphicsSettings == null || graphicsSettings.Length == 0)
            {
                Debug.LogError("[ShaderSetup] 无法加载 GraphicsSettings.asset");
                return;
            }

            var so = new SerializedObject(graphicsSettings[0]);
            var prop = so.FindProperty("m_AlwaysIncludedShaders");
            if (prop == null)
            {
                Debug.LogError("[ShaderSetup] 未找到 m_AlwaysIncludedShaders");
                return;
            }

            int added = 0;
            foreach (var name in RequiredShaders)
            {
                var shader = Shader.Find(name);
                if (shader == null)
                {
                    Debug.LogWarning($"[ShaderSetup] 找不到 shader：{name}");
                    continue;
                }

                bool exists = false;
                for (int i = 0; i < prop.arraySize; i++)
                {
                    var element = prop.GetArrayElementAtIndex(i);
                    if (element.objectReferenceValue == shader)
                    {
                        exists = true;
                        break;
                    }
                }

                if (!exists)
                {
                    prop.InsertArrayElementAtIndex(prop.arraySize);
                    prop.GetArrayElementAtIndex(prop.arraySize - 1).objectReferenceValue = shader;
                    added++;
                }
            }

            so.ApplyModifiedPropertiesWithoutUndo();
            AssetDatabase.SaveAssets();
            Debug.Log($"[ShaderSetup] Always Included Shaders 已更新，新增 {added} 个");
        }
    }
}
