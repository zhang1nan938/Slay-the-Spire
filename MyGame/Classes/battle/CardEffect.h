#pragma once

#include "Card.h"

namespace battle {

struct Combatant {
    int health;
    int block = 0;
    int poison = 0;

    int strength = 0;
    int dexterity = 0;
    int weak = 0;
    int vulnerable = 0;

    // 当前测试敌人的行为；以后由 B 的敌人数据提供。
    bool intentAttack = true;
    int attackDamage = 5;

    explicit Combatant(int initialHealth = 0)
        : health(initialHealth) {}
};

enum class PlayCardResult {
    Success,
    InvalidCard,
    NotEnoughEnergy,
    InvalidState
};

// Cards may use legacy damage/block fields or the ordered effects list.
// All cards need a nonempty id/name and nonnegative numeric values.
bool isValidCard(const Card& card);

// On success: spend energy, damage the enemy, then give the player block.
// On failure: leave both combatants and energy unchanged.
// player/enemy must be different objects; energy must be a separate variable.
PlayCardResult playCard(const Card& card, Combatant& player,
                        Combatant& enemy, int& energy);

// Legacy fixed effects, without energy costs. Kept for existing callers.
void playCardA(Combatant& target);
void playCardB(Combatant& player);

} // namespace battle
