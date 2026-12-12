//“战斗数据变了，请更新画面
#pragma once

namespace battle {

enum class BattleEvent {
    BattleStarted,
    HandChanged,
    PlayerChanged,
    EnemyChanged,
    TurnChanged,
    BattleFinished
};

class BattleObserver {
public:
    virtual ~BattleObserver() = default;
    virtual void onBattleChanged(BattleEvent event) = 0;
};

} // namespace battle