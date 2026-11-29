using RA2X.Core;
using RA2X.UI;
using UnityEngine;

namespace RA2X.Bootstrap
{
    /// <summary>
    /// 无人值守验收：按 -ra2xshot 参数自动遍历菜单页并截图。
    /// 因为 Input System 只接受真实设备事件，自动化工具模拟的键鼠不可靠，
    /// 所以用这个开关直接驱动页面切换并截图，用于回归验收。
    /// 用法：RA2X.exe -ra2xshot all
    /// </summary>
    public class MenuAutoCapture : MonoBehaviour
    {
        private MainMenuUI _menu;
        private int _step;
        private float _timer;
        private bool _active;

        public void Begin(MainMenuUI menu)
        {
            _menu = menu;
            _active = CommandLineOptions.ShotMode;
            if (_active) _timer = 1.5f;
        }

        private void Update()
        {
            if (!_active || _menu == null) return;

            _timer -= Time.unscaledDeltaTime;
            if (_timer > 0f) return;

            _timer = 1.5f;
            switch (_step)
            {
                case 0:
                    Capture("menu_main");
                    _menu.ShowPageForCapture(MainMenuUI.Page.Campaign);
                    break;
                case 1:
                    Capture("menu_campaign");
                    _menu.ShowPageForCapture(MainMenuUI.Page.Codex);
                    break;
                case 2:
                    Capture("menu_codex");
                    _menu.ShowPageForCapture(MainMenuUI.Page.Help);
                    break;
                case 3:
                    Capture("menu_help");
                    Debug.Log("[AutoCapture] 全部页面截图完成");
                    _active = false;
                    Application.Quit();
                    break;
            }
            _step++;
        }

        private void Capture(string name)
        {
            string dir = System.IO.Path.GetFullPath(
                System.IO.Path.Combine(Application.dataPath, "../..", "Screenshots"));
            if (!System.IO.Directory.Exists(dir)) System.IO.Directory.CreateDirectory(dir);
            string path = System.IO.Path.Combine(dir, name + ".png");
            ScreenCapture.CaptureScreenshot(path);
            Debug.Log($"[AutoCapture] 截图：{path}");
        }
    }
}
