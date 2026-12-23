#include "network/CoopBattle.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void check(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int findCard(const net::PlayerView& player, const std::string& id)
{
    for (std::size_t i = 0; i < player.hand.size(); ++i) {
        if (player.hand[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

}  // namespace

int main()
{
    net::RoomState state;
    state.players[0].hero = 0;
    state.players[1].hero = 1;
    state.players[0].ready = true;
    state.players[1].ready = false;

    net::CoopBattle battle;
    check(!battle.start(state, 7), "both players must be ready");
    state.players[1].ready = true;
    check(battle.start(state, 7), "ready players can start");
    check(state.phase == net::Phase::Fighting, "fight phase starts");
    check(state.active == 0 && state.round == 1, "host acts first");
    check(state.enemyHp == 124, "shared boss starts at full health");
    check(state.players[0].hp == 76 && state.players[1].hp == 68,
          "heroes have separate health totals");
    check(state.players[0].block == 2, "guard passive applies at start");
    check(state.players[1].energy == 4, "spark passive applies at start");
    check(!state.players[0].hand.empty() &&
          !state.players[1].hand.empty(), "both players draw a hand");

    std::string error;
    const int firstStrike = findCard(state.players[0], "strike");
    const int secondStrike = findCard(state.players[1], "strike");
    check(firstStrike >= 0 && secondStrike >= 0,
          "both decks contain a strike");

    const int enemyHealth = state.enemyHp;
    const std::size_t firstHandSize = state.players[0].hand.size();
    check(!battle.play(state, 1, secondStrike, 0, error),
          "guest cannot act before the host");
    check(!error.empty() && state.enemyHp == enemyHealth,
          "rejected action reports an error and changes nothing");
    check(!battle.play(state, 0, firstStrike, 1, error),
          "only the shared boss target is accepted");
    check(!battle.play(state, 0, 999, 0, error),
          "invalid hand index is rejected");
    check(state.players[0].hand.size() == firstHandSize,
          "invalid action does not remove a card");

    check(battle.play(state, 0, firstStrike, 0, error),
          "host can damage the boss");
    check(state.enemyHp == enemyHealth - 6,
          "host damage updates the shared boss");
    check(state.active == 0, "playing a card does not skip the turn");
    check(!battle.endTurn(state, 1, error),
          "the guest cannot end the host turn");
    check(state.active == 0, "invalid turn end leaves the active player");
    check(battle.endTurn(state, 0, error), "host ends its turn");
    check(state.active == 1, "guest acts after host ends");
    check(state.players[1].hand.size() > 0,
          "guest keeps an independent hand");

    const int nextGuestStrike = findCard(state.players[1], "strike");
    check(nextGuestStrike >= 0, "guest still has a strike");
    check(battle.play(state, 1, nextGuestStrike, 0, error),
          "guest can damage the boss");
    check(state.enemyHp == enemyHealth - 12,
          "guest damage reaches the same shared boss");
    check(battle.endTurn(state, 1, error),
          "guest ends the round after acting");
    check(state.active == 0 && state.round == 2,
          "boss resolves once and the next round returns to host");
    check(state.players[0].hp == 70,
          "boss attack is applied to host with its block");
    check(state.players[1].hp == 60,
          "same boss action is applied to guest");
    check(state.players[0].block == 2,
          "guard passive returns at the next round");
    check(state.players[1].energy == 4,
          "spark passive returns at the next round");
    check(state.log.size() <= 12, "battle log stays within its cap");
    check(!state.intent.empty() && !state.enemyStatus.empty(),
          "boss intent and status are present");

    int roundsWithoutAttacking = 0;
    while (state.phase == net::Phase::Fighting &&
           roundsWithoutAttacking < 20) {
        const int current = state.active;
        check(battle.endTurn(state, current, error),
              "an active player can pass its turn");
        if (current == 1) ++roundsWithoutAttacking;
    }
    check(state.phase == net::Phase::Lost,
          "the shared encounter ends when a teammate falls");
    check(state.log.size() == 12,
          "old log lines are evicted after the cap is reached");

    std::cout << "Co-op battle tests passed.\n";
    return 0;
}
