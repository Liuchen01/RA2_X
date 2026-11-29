using System;
using System.Collections.Generic;

namespace RA2X.Core
{
    /// <summary>
    /// 极简全局事件总线。Battle 只发布，UI 只订阅，保证 Battle 不感知 UI。
    /// </summary>
    public static class EventBus
    {
        private static readonly Dictionary<Type, Delegate> _handlers = new Dictionary<Type, Delegate>();

        public static void Subscribe<T>(Action<T> handler) where T : struct
        {
            if (handler == null) return;
            Delegate existing = null;
            _handlers.TryGetValue(typeof(T), out existing);
            Delegate combined = Delegate.Combine(existing, handler);
            _handlers[typeof(T)] = combined;
        }

        public static void Unsubscribe<T>(Action<T> handler) where T : struct
        {
            if (handler == null) return;
            Delegate existing;
            if (!_handlers.TryGetValue(typeof(T), out existing)) return;
            var result = Delegate.Remove(existing, handler);
            if (result == null) _handlers.Remove(typeof(T));
            else _handlers[typeof(T)] = result;
        }

        public static void Publish<T>(T evt) where T : struct
        {
            Delegate existing;
            if (!_handlers.TryGetValue(typeof(T), out existing)) return;
            var action = existing as Action<T>;
            if (action != null) action(evt);
        }

        /// <summary>场景切换时清空，避免持有已销毁对象的回调。</summary>
        public static void ClearAll()
        {
            _handlers.Clear();
        }
    }
}
