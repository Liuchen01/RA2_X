using RA2X.Core;
using RA2X.UI;
using UnityEngine;

namespace RA2X.Bootstrap
{
    /// <summary>
    /// 主菜单场景入口。挂空物体即可，自动构建菜单 UI 与 EventSystem。
    /// 支持 -ra2xautostart 直接进入战斗、-ra2xshot 自动遍历页面截图。
    /// </summary>
    public class MenuSceneBootstrap : MonoBehaviour
    {
        private void Awake()
        {
            // 确保全局服务存活
            var _ = GameFlow.Instance;

            SceneBootstrapUtil.EnsureEventSystem();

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

            // 无人值守截图模式
            if (CommandLineOptions.ShotMode)
            {
                var cap = gameObject.AddComponent<MenuAutoCapture>();
                cap.Begin(menu);
            }
        }
    }
}
