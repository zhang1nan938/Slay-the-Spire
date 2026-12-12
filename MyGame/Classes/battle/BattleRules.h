#pragma once

namespace battle {
namespace rules {

constexpr int energyPerTurn = 3;
constexpr int cardsDrawnPerTurn = 5;
constexpr int maxHandSize = 10;

enum class ClearTiming {
    BeforeEnemyAttack,
    AfterEnemyAttackBeforeNextTurn
};

constexpr ClearTiming blockClearTiming =
    ClearTiming::AfterEnemyAttackBeforeNextTurn;

constexpr ClearTiming poisonClearTiming =
    ClearTiming::BeforeEnemyAttack;

} // namespace rules
} // namespace battle
