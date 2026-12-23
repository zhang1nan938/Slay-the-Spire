#include "battle/CardEffect.h"
#include "content/CardDatabase.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <set>

namespace {
int checks = 0;

void expect(bool condition, const char* message)
{
    ++checks;
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testLegacyEffects()
{
    battle::Combatant enemy(20);
    battle::playCardA(enemy);
    expect(enemy.health == 14 && enemy.block == 0, "legacy 6 damage");
    battle::Combatant player(20);
    battle::playCardB(player);
    expect(player.health == 20 && player.block == 5, "legacy 5 block");
    battle::playCardB(player);
    expect(player.block == 10, "legacy block stacks");
    battle::playCardA(player);
    expect(player.health == 20 && player.block == 4, "block fully absorbs damage");
    battle::playCardA(player);
    expect(player.health == 18 && player.block == 0, "remaining damage hits health");
    battle::Combatant weakEnemy(3);
    battle::playCardA(weakEnemy);
    expect(weakEnemy.health == 0, "health never below zero");
}

void testDatabase()
{
    expect(!content::getAllCards().empty(), "card database is not empty");
    std::set<std::string> ids;
    for (const auto& card : content::getAllCards()) {
        expect(battle::isValidCard(card), "B's card definition is valid");
        expect(ids.insert(card.id).second, "B's card IDs are unique");
        expect(content::findCard(card.id) == &card, "lookup returns stable definition");
    }
    expect(content::findCard("missing_card") == nullptr, "missing ID is safe");
    const auto* strike = content::findCard("strike");
    const auto* defend = content::findCard("defend");
    expect(strike != nullptr && defend != nullptr, "sample IDs exist");
    expect(strike->cost == 1 && strike->damage == 6 && strike->block == 0,
           "strike sample contract");
    expect(defend->cost == 1 && defend->damage == 0 && defend->block == 5,
           "defend sample contract");

    battle::Combatant player(20), enemy(20);
    int energy = 3;
    expect(battle::playCard(*strike, player, enemy, energy)
           == battle::PlayCardResult::Success, "play B's strike through A's interface");
    expect(enemy.health == 14 && player.health == 20 && energy == 2,
           "strike changes the enemy and spends energy once");
    expect(battle::playCard(*defend, player, enemy, energy)
           == battle::PlayCardResult::Success, "play B's defend through A's interface");
    expect(player.block == 5 && player.health == 20 && enemy.health == 14 && energy == 1,
           "defend changes the player only and spends energy once");
    expect(battle::playCard(*defend, player, enemy, energy)
           == battle::PlayCardResult::Success && player.block == 10 && energy == 0,
           "defend stacks through generic interface");
    expect(strike->damage == 6 && defend->block == 5, "card definitions stay unchanged");
}

void testNewCardAndDamage()
{
    // A new ID needs no change to the rule engine, and may have both effects.
    battle::Card newCard{"b_custom", "New card from B", 2, 6, 5};
    battle::Combatant player(20), enemy(20);
    enemy.block = 4;
    int energy = 3;
    expect(battle::playCard(newCard, player, enemy, energy)
           == battle::PlayCardResult::Success, "arbitrary B card ID is supported");
    expect(enemy.health == 18 && enemy.block == 0 && player.block == 5 && energy == 1,
           "combined effects and partial absorption");

    battle::Card freeHit{"free_hit", "Free hit", 0, 6, 0};
    battle::Combatant blockedEnemy(20);
    blockedEnemy.block = 8;
    int noEnergy = 0;
    expect(battle::playCard(freeHit, player, blockedEnemy, noEnergy)
           == battle::PlayCardResult::Success, "zero cost card can be played");
    expect(blockedEnemy.health == 20 && blockedEnemy.block == 2 && noEnergy == 0,
           "full absorption and zero cost");
    battle::Combatant weakEnemy(3);
    expect(battle::playCard(freeHit, player, weakEnemy, noEnergy)
           == battle::PlayCardResult::Success && weakEnemy.health == 0,
           "generic interface clamps lethal damage");
}

void testFailureDoesNotChangeState()
{
    battle::Card card{"combo", "Combo", 2, 6, 5};
    battle::Combatant player(20), enemy(20);
    player.block = 3;
    enemy.block = 4;
    int energy = 1;
    expect(battle::playCard(card, player, enemy, energy)
           == battle::PlayCardResult::NotEnoughEnergy, "insufficient energy rejected");
    expect(player.health == 20 && player.block == 3 && enemy.health == 20
           && enemy.block == 4 && energy == 1, "insufficient energy has no partial effects");

    const battle::Card invalidCards[] = {
        {"", "No ID", 0, 1, 0}, {"blank_name", "", 0, 1, 0},
        {"bad_cost", "Bad cost", -1, 1, 0},
        {"bad_damage", "Bad damage", 0, -1, 5},
        {"bad_block", "Bad block", 0, 6, -1},
        {"no_effect", "No supported effect", 0, 0, 0}
    };
    energy = 3;
    for (const auto& invalid : invalidCards) {
        expect(!battle::isValidCard(invalid), "invalid card fails validation");
        expect(battle::playCard(invalid, player, enemy, energy)
               == battle::PlayCardResult::InvalidCard, "invalid card rejected");
        expect(player.health == 20 && player.block == 3 && enemy.health == 20
               && enemy.block == 4 && energy == 3, "invalid card has no partial effects");
    }

    player.block = std::numeric_limits<int>::max();
    expect(battle::playCard(card, player, enemy, energy)
           == battle::PlayCardResult::InvalidState, "block overflow rejected");
    expect(player.block == std::numeric_limits<int>::max() && enemy.health == 20
           && enemy.block == 4 && energy == 3, "overflow rejected before damage or payment");
    player.block = 0;
    expect(battle::playCard(card, player, player, energy)
           == battle::PlayCardResult::InvalidState && energy == 3,
           "player and enemy cannot be the same object");
    battle::Combatant deadEnemy(0);
    expect(battle::playCard(card, player, deadEnemy, energy)
           == battle::PlayCardResult::InvalidState && energy == 3,
           "cannot play against a dead enemy");
    enemy.block = -1;
    expect(battle::playCard(card, player, enemy, energy)
           == battle::PlayCardResult::InvalidState && energy == 3 && player.block == 0,
           "invalid combat state rejected");
}
} // namespace

int main()
{
    testLegacyEffects();
    testDatabase();
    testNewCardAndDamage();
    testFailureDoesNotChangeState();
    std::cout << "All card effect tests passed. Checks: " << checks << '\n';
}
