#pragma once

#include "battle/Battle.h"
#include "network/RoomState.h"

#include <array>
#include <memory>
#include <string>

namespace net {

// Host-authoritative two-player encounter. Each player owns an independent
// Battle instance and deck. The boss copy is synchronized after every card.
class CoopBattle {
public:
    bool start(RoomState& state, unsigned int seed);
    bool play(RoomState& state,
              int player,
              int handIndex,
              int target,
              std::string& error);
    bool endTurn(RoomState& state, int player, std::string& error);

private:
    void copyEnemyState(std::size_t source, std::size_t destination);
    void refresh(RoomState& state) const;
    void appendLog(RoomState& state, const std::string& line) const;
    void applyHeroPassive(std::size_t player);
    bool isRunning(const RoomState& state, int player,
                   std::string& error) const;

    std::array<std::unique_ptr<battle::Battle>, 2> battles_;
    bool started_ = false;
};

std::string heroName(int hero);
std::string heroDescription(int hero);

}  // namespace net
