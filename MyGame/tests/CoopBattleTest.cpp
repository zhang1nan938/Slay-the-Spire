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
        if (player.hand[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

net::RoomState makeRoom(int host, int guest, int nodeType)
{
    net::RoomState state;
    state.players[0].hero = host;
    state.players[1].hero = guest;
    state.players[0].ready = true;
    state.players[1].ready = true;
    state.rewardNodeType = nodeType;
    return state;
}

}  // namespace

int main()
{
    // 四种角色组合都能使用各自真实的生命、牌组和初始遗物开战。
    for (int host = 0; host <= 1; ++host) {
        for (int guest = 0; guest <= 1; ++guest) {
            net::RoomState pair = makeRoom(host, guest, 0);
            net::CoopBattle match;
            check(match.start(pair, 7), "all co-op character pairings can start");
            check(pair.phase == net::Phase::Fighting, "fight phase starts");
            check(!pair.enemies.empty(), "normal encounter spawns enemies");
            const int hostHero = host;
            const int guestHero = guest;
            check(pair.players[0].maxHp == (hostHero == 0 ? 70 : 80),
                  "host uses real character max hp");
            check(pair.players[1].maxHp == (guestHero == 0 ? 70 : 80),
                  "guest uses real character max hp");
            check(!pair.players[0].hand.empty() && !pair.players[1].hand.empty(),
                  "both players draw a hand");
            std::string reason;
            check(match.endTurn(pair, 0, reason) && match.endTurn(pair, 1, reason),
                  "both players can finish the first round");
        }
    }

    net::RoomState state = makeRoom(0, 1, 4);
    state.players[1].ready = false;
    net::CoopBattle battle;
    check(!battle.start(state, 7), "both players must be ready");
    state.players[1].ready = true;
    check(battle.start(state, 7), "ready players can start the boss battle");
    check(state.phase == net::Phase::Fighting, "fight phase starts");
    check(state.active == 0 && state.round == 1, "host acts first");
    check(state.enemies.size() == 1 && state.enemies[0].id == "boss_bear",
          "milk dragon host faces the bear boss");
    check(state.enemies[0].hp == 200 && state.enemyHp == 200,
          "shared final boss starts at 200 health");
    check(state.players[0].hp == 70 && state.players[1].hp == 80,
          "real character health totals are used");

    const int firstStrike = findCard(state.players[0], "strike");
    const int secondStrike = findCard(state.players[1], "strike");
    check(firstStrike >= 0 && secondStrike >= 0, "both decks contain a strike");

    std::string error;
    const int enemyHealth = state.enemyHp;
    check(!battle.play(state, 0, firstStrike, 1, error),
          "invalid enemy target is rejected");
    check(!battle.play(state, 0, 999, 0, error), "invalid hand index is rejected");
    check(state.enemyHp == enemyHealth, "rejected actions do not change enemy health");

    // 两名玩家可以在同一回合内同时出牌，不需要等待对方结束回合。
    check(battle.play(state, 0, firstStrike, 0, error), "host can attack the boss");
    check(state.enemyHp == enemyHealth - 6, "host damage updates the shared boss");
    check(battle.play(state, 1, secondStrike, 0, error),
          "guest can play before host ends its turn");
    check(state.enemyHp == enemyHealth - 12,
          "guest damage reaches the same shared boss");
    check(battle.endTurn(state, 0, error), "host ends its own turn");
    check(state.turnEndedMask == 1, "only the host turn is marked ended");
    check(!battle.play(state, 0, 0, 0, error),
          "an ended player cannot play more cards");
    check(state.round == 1, "enemy does not act until both players end turn");
    check(battle.endTurn(state, 1, error), "guest ends its turn after host");
    check(state.turnEndedMask == 0 && state.round == 2,
          "boss resolves after both players end and the next round starts");
    check(state.players[0].hp == 58, "boss attack is applied to host");
    check(state.players[1].hp == 68, "same boss action is applied to guest");
    check(state.log.size() <= 12, "battle log stays within its cap");
    check(!state.intent.empty() && !state.enemyStatus.empty(),
          "boss intent and status are present");

    int roundsWithoutAttacking = 0;
    while (state.phase == net::Phase::Fighting && roundsWithoutAttacking < 20) {
        check(battle.endTurn(state, 0, error), "host can pass its turn");
        if (state.phase == net::Phase::Fighting) {
            check(battle.endTurn(state, 1, error), "guest can pass its turn");
        }
        ++roundsWithoutAttacking;
    }
    check(state.phase == net::Phase::Lost,
          "the encounter ends when a teammate falls");
    check(state.log.size() == 12, "old log lines are evicted after the cap");

    // 多敌人遭遇：伤害目标与共享敌人列表要同步到另一名玩家的战斗副本。
    bool foundPair = false;
    unsigned int pairSeed = 0;
    for (unsigned int seed = 1; seed < 200 && !foundPair; ++seed) {
        net::RoomState probeState = makeRoom(0, 0, 0);
        net::CoopBattle probe;
        if (probe.start(probeState, seed) && probeState.enemies.size() >= 2) {
            foundPair = true;
            pairSeed = seed;
        }
    }
    check(foundPair, "normal encounter pool can spawn multiple enemies");
    net::RoomState pairState = makeRoom(0, 0, 0);
    net::CoopBattle multi;
    check(multi.start(pairState, pairSeed), "multi-enemy encounter can start");
    check(pairState.enemies.size() >= 2, "multi-enemy encounter keeps both enemies");
    const int multiStrike = findCard(pairState.players[0], "strike");
    check(multiStrike >= 0, "multi-enemy test has a strike");
    const int secondHp = pairState.enemies[1].hp;
    const int firstHp = pairState.enemies[0].hp;
    check(multi.play(pairState, 0, multiStrike, 1, error),
          "host can target the second enemy");
    check(pairState.enemies[1].hp == secondHp - 6,
          "targeted enemy loses health");
    check(pairState.enemies[0].hp == firstHp,
          "other enemy is not damaged");

    std::cout << "Co-op battle tests passed.\n";
    return 0;
}
