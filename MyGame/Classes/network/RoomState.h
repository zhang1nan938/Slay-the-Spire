#pragma once

#include <array>
#include <string>
#include <vector>

namespace net {

enum class Phase { Lobby, Fighting, Won, Lost };

struct HandCard {
    std::string id, name, effect;
    int cost = 0;
};

struct PlayerView {
    int hero = 0;
    bool ready = false;
    int hp = 0, maxHp = 0, block = 0, energy = 0, draw = 0, discard = 0;
    std::string status;  // 供界面显示的姿态、遗物与状态
    std::vector<HandCard> hand;
};

struct RoomState {
    Phase phase = Phase::Lobby;
    int revision = 0;
    std::array<PlayerView, 2> players;
    int round = 0, active = 0;
    std::string enemy, intent, enemyStatus;
    int enemyHp = 0, enemyMaxHp = 0, enemyBlock = 0;
    std::vector<std::string> log;  // 从旧到新，保留最近 12 条
};

// 角色编号 0、1，由 CoopBattle.cpp 提供展示文本。
std::string heroName(int hero);
std::string heroDescription(int hero);
}  // namespace net
