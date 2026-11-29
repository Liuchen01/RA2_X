using System.Collections.Generic;
using System.IO;
using RA2X.Battle;
using RA2X.Bootstrap;
using RA2X.Data;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace RA2X.Bootstrap.Editor
{
    /// <summary>
    /// 生成 MainMenu 与 Battle 两个场景，并写入 Build Settings。
    /// 菜单：RA2X → Generate → Scenes
    /// </summary>
    public static class SceneGenerator
    {
        private const string SceneRoot = "Assets/Scenes";
        private const string MenuPath = SceneRoot + "/MainMenu.unity";
        private const string BattlePath = SceneRoot + "/Battle.unity";

        [MenuItem("RA2X/Generate/Scenes")]
        public static void GenerateScenes()
        {
            if (!Directory.Exists(SceneRoot)) Directory.CreateDirectory(SceneRoot);

            CreateMenuScene();
            CreateBattleScene();
            WriteBuildSettings();

            AssetDatabase.Refresh();
            Debug.Log("[SceneGenerator] 场景生成完成：MainMenu.unity / Battle.unity");
        }

        private static void CreateMenuScene()
        {
            var scene = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);

            var camGo = new GameObject("Main Camera");
            var cam = camGo.AddComponent<Camera>();
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = new Color(0.027f, 0.031f, 0.039f);
            camGo.tag = "MainCamera";
            camGo.transform.position = new Vector3(0f, 1f, -10f);

            var bootGo = new GameObject("MenuSceneBootstrap");
            bootGo.AddComponent<MenuSceneBootstrap>();

            EditorSceneManager.SaveScene(scene, MenuPath);
        }

        private static void CreateBattleScene()
        {
            var scene = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);

            var bootGo = new GameObject("BattleSceneBootstrap");
            var boot = bootGo.AddComponent<BattleSceneBootstrap>();

            // 绑定 DebugMatchConfig，便于从编辑器直接 Play
            string debugPath = "Assets/Data/DebugMatchConfig.asset";
            var debug = AssetDatabase.LoadAssetAtPath<MatchConfigAsset>(debugPath);
            if (debug == null)
            {
                debug = ScriptableObject.CreateInstance<MatchConfigAsset>();
                AssetDatabase.CreateAsset(debug, debugPath);
            }
            var so = new SerializedObject(boot);
            var prop = so.FindProperty("debugConfig");
            if (prop != null)
            {
                prop.objectReferenceValue = debug;
                so.ApplyModifiedPropertiesWithoutUndo();
            }

            EditorSceneManager.SaveScene(scene, BattlePath);
        }

        private static void WriteBuildSettings()
        {
            var scenes = new List<EditorBuildSettingsScene>
            {
                new EditorBuildSettingsScene(MenuPath, true),
                new EditorBuildSettingsScene(BattlePath, true)
            };
            EditorBuildSettings.scenes = scenes.ToArray();
        }

        [MenuItem("RA2X/Build/Windows x64")]
        public static void BuildWindows()
        {
            // 确保运行时 shader 不被剥离，否则程序化物体会变品红
            ShaderSetup.EnsureShaders();

            // IL2CPP 模块未安装时退回 Mono，保证能出包验证
            if (PlayerSettings.GetScriptingBackend(BuildTargetGroup.Standalone) == ScriptingImplementation.IL2CPP)
            {
                PlayerSettings.SetScriptingBackend(BuildTargetGroup.Standalone, ScriptingImplementation.Mono2x);
                Debug.Log("[Build] 未检测到 IL2CPP 模块，改用 Mono 后端");
            }

            var scenes = new[] { MenuPath, BattlePath };
            string outDir = "Builds/Windows";
            if (!Directory.Exists(outDir)) Directory.CreateDirectory(outDir);

            // 构建摘要额外写一份到仓库根的 logs/，统一日志位置
            string logDir = Path.GetFullPath(Path.Combine(Application.dataPath, "../..", "logs"));
            if (!Directory.Exists(logDir)) Directory.CreateDirectory(logDir);
            string summaryPath = Path.Combine(logDir, "build_summary.log");

            var options = new BuildPlayerOptions
            {
                scenes = scenes,
                locationPathName = outDir + "/RA2X.exe",
                target = BuildTarget.StandaloneWindows64,
                options = BuildOptions.None
            };
            var report = BuildPipeline.BuildPlayer(options);

            string line = $"[{System.DateTime.Now:yyyy-MM-dd HH:mm:ss}] 结果={report.summary.result} " +
                          $"大小={report.summary.totalSize / 1024 / 1024}MB 错误={report.summary.totalErrors}";
            Debug.Log("[Build] " + line);
            try
            {
                File.AppendAllText(summaryPath, line + System.Environment.NewLine);
            }
            catch (System.Exception ex)
            {
                Debug.LogWarning($"[Build] 写构建摘要失败：{ex.Message}");
            }

            if (report.summary.result != UnityEditor.Build.Reporting.BuildResult.Succeeded)
            {
                EditorApplication.Exit(1);
            }
        }
    }
}
