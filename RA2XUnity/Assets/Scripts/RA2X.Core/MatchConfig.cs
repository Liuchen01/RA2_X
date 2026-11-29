namespace RA2X.Core
{
    /// <summary>
    /// 一局对局的配置。菜单「开始战役」时构造，经 GameFlow 传给战斗场景。
    /// loadSlot >= 0 表示从存档恢复（P3 接入）。
    /// </summary>
    public class MatchConfig
    {
        public FactionId playerFaction = FactionId.CN;
        public FactionId enemyFaction = FactionId.RU;
        public int startMoney = 10000;
        public string mapId = "GoldenValley";
        public int loadSlot = -1;

        public MatchConfig Clone()
        {
            return new MatchConfig
            {
                playerFaction = playerFaction,
                enemyFaction = enemyFaction,
                startMoney = startMoney,
                mapId = mapId,
                loadSlot = loadSlot
            };
        }

        public override string ToString()
        {
            return $"玩家={FactionIds.ToCode(playerFaction)} 敌方={FactionIds.ToCode(enemyFaction)} " +
                   $"地图={mapId} 开局资金={startMoney}";
        }
    }

    public static class MatchConfigLimits
    {
        /// <summary>菜单提供的开局资金档位，默认索引 1（10,000）。</summary>
        public static readonly int[] MoneyOptions = { 5000, 10000, 20000, 50000 };
        public const int DefaultMoneyIndex = 1;
    }
}
