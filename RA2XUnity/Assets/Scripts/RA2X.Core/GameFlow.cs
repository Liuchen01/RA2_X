using UnityEngine;
using UnityEngine.SceneManagement;

namespace RA2X.Core
{
    /// <summary>
    /// 跨场景的全局服务容器（DontDestroyOnLoad）。
    /// 负责保留 MatchConfig 并在菜单与战斗场景之间切换。
    /// 放在 Core 层，因为 UI 与 Bootstrap 都要访问它，而 UI 不能依赖 Bootstrap。
    /// </summary>
    public class GameFlow : MonoBehaviour
    {
        private static GameFlow _instance;

        public static GameFlow Instance
        {
            get
            {
                if (_instance == null)
                {
                    var go = new GameObject("GameFlow");
                    _instance = go.AddComponent<GameFlow>();
                    DontDestroyOnLoad(go);
                }
                return _instance;
            }
        }

        public const string MenuSceneName = "MainMenu";
        public const string BattleSceneName = "Battle";

        /// <summary>菜单构造的对局配置，跨场景共享。</summary>
        public MatchConfig PendingConfig { get; private set; }

        private void Awake()
        {
            if (_instance != null && _instance != this)
            {
                Destroy(gameObject);
                return;
            }
            _instance = this;
            DontDestroyOnLoad(gameObject);
        }

        public void StartBattle(MatchConfig config)
        {
            PendingConfig = config;
            EventBus.ClearAll();
            SceneManager.LoadScene(BattleSceneName);
        }

        public void ReturnToMenu()
        {
            PendingConfig = null;
            EventBus.ClearAll();
            SceneManager.LoadScene(MenuSceneName);
        }

        public void RestartBattle()
        {
            var config = PendingConfig ?? new MatchConfig();
            StartBattle(config.Clone());
        }
    }
}
