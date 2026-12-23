#include "CardEffect.h"

#include <algorithm>
#include <limits>

namespace battle {
namespace {

void dealDamage(Combatant& target, int damage)
{
    const int absorbed = std::min(target.block, damage);
    target.block -= absorbed;
    target.health = std::max(0, target.health - (damage - absorbed));
}

} // namespace

bool isValidCard(const Card& card)
{
    if (card.id.empty() || card.name.empty()
        || card.cost < 0 || card.damage < 0 || card.block < 0) {
        return false;
    }

    if (card.effects.empty()) {
        return card.damage > 0 || card.block > 0;
    }

    for (const auto& effect : card.effects) {
        if (effect.amount < 0
            || effect.times < 1
            || effect.statusStacks < 0) {
            return false;
        }
    }

    return true;
}

PlayCardResult playCard(const Card& card, Combatant& player,
                        Combatant& enemy, int& energy)
{
    if (!isValidCard(card)) {
        return PlayCardResult::InvalidCard;
    }
    if (&player == &enemy || player.health <= 0 || enemy.health <= 0
        || player.block < 0 || enemy.block < 0 || energy < 0
        || card.block > std::numeric_limits<int>::max() - player.block) {
        return PlayCardResult::InvalidState;
    }
    if (energy < card.cost) {
        return PlayCardResult::NotEnoughEnergy;
    }

    energy -= card.cost;
    dealDamage(enemy, card.damage);
    player.block += card.block;
    return PlayCardResult::Success;
}

void playCardA(Combatant& target)
{
    dealDamage(target, 6);
}

void playCardB(Combatant& player)
{
    player.block += 5;
}

} // namespace battle
