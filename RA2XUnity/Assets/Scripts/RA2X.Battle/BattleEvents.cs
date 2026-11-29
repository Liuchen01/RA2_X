using RA2X.Core;
using RA2X.Data;

namespace RA2X.Battle
{
    /// <summary>战斗开始，携带本局阵营与资金。</summary>
    public struct BattleStartedEvent
    {
        public FactionId playerFaction;
        public FactionId enemyFaction;
        public int startMoney;
    }

    /// <summary>每次集中式 Tick 后发布，供 HUD 刷新存活数。</summary>
    public struct BattleTickEvent
    {
        public int playerAlive;
        public int enemyAlive;
    }

    /// <summary>选择集合变化。</summary>
    public struct SelectionChangedEvent
    {
        public int selectedCount;
        public string primaryName;
    }

    /// <summary>胜负判定结束。</summary>
    public struct BattleEndedEvent
    {
        public bool playerWon;
    }
}
