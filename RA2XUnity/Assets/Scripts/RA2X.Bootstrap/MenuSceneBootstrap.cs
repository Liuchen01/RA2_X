using RA2X.Core;
using RA2X.UI;
using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.InputSystem.UI;

namespace RA2X.Bootstrap
{
    /// <summary>
    /// 主菜单场景入口。挂空物体即可，自动构建菜单 UI 与 EventSystem。
    /// UGUI 没有 EventSystem 就完全收不到点击，必须在这里确保存在。
    /// 支持 -ra2xautostart 直接进入战斗，便于无人值守验收。
    /// </summary>
    public class MenuSceneBootstrap : MonoBehaviour
    {
        private void Awake()
        {
            // 确保全局服务存活
            var _ = GameFlow.Instance;

            EnsureEventSystem();

            // 命令行直开战斗：绕过 GUI，避免自动点击不稳定
            var cliConfig = CommandLineOptions.ParseConfig();
            if (CommandLineOptions.AutoStart)
            {
                var config = cliConfig ?? new MatchConfig();
                Debug.Log($"[Bootstrap] 命令行自动开局：{config}");
                GameFlow.Instance.StartBattle(config);
                return;
            }

            var menu = gameObject.GetComponent<MainMenuUI>();
            if (menu == null) menu = gameObject.AddComponent<MainMenuUI>();
            menu.BuildUI();
        }

        /// <summary>
        /// 创建 EventSystem + InputSystemUIInputModule。
        /// 用 InputSystemUIInputModule 而不是 StandaloneInputModule：
        /// 后者是旧 Input Manager 的模块，在 Active Input Handling = New 下会抛异常。
        /// </summary>
        public static void EnsureEventSystem()
        {
            if (EventSystem.current != null) return;

            var go = new GameObject("EventSystem");
            go.AddComponent<EventSystem>();
            var module = go.AddComponent<InputSystemUIInputModule>();
            module.AssignDefaultActions();
        }
    }
}
