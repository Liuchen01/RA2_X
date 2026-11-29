using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.InputSystem.UI;

namespace RA2X.Bootstrap
{
    /// <summary>
    /// 场景引导公共工具：确保 EventSystem 存在。
    /// UGUI 没有 EventSystem 就收不到任何点击，两个场景都要调用。
    /// </summary>
    public static class SceneBootstrapUtil
    {
        /// <summary>
        /// 创建 EventSystem + InputSystemUIInputModule。
        /// 用 InputSystemUIInputModule 而不是 StandaloneInputModule：
        /// 后者是旧 Input Manager 的模块，在 Active Input Handling = New 下会抛异常。
        /// AssignDefaultActions 会创建默认 UI Action 资产，鼠标与键盘事件才能送达 UGUI。
        /// </summary>
        public static void EnsureEventSystem()
        {
            if (EventSystem.current != null) return;

            var go = new GameObject("EventSystem");
            go.AddComponent<EventSystem>();
            var module = go.AddComponent<InputSystemUIInputModule>();
            module.AssignDefaultActions();
            Debug.Log("[Bootstrap] EventSystem + InputSystemUIInputModule 已创建");
        }
    }
}
