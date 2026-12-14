
#pragma once

namespace battle {

enum class BattlePhase {
    NotStarted,
    PlayerTurn,
    EnemyTurn,
    Finished
};

struct TurnState {
    int round = 0;
    BattlePhase phase = BattlePhase::NotStarted;
    int energy = 0;
};

} // namespace battle