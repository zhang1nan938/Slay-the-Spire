#pragma once

#include <string>
#include <vector>

/// 单机冒险的跨战斗进度（角色、生命、金币、牌组、遗物）。
struct RunProgress {
    std::string characterId;
    int maxHealth = 70;
    int health = 70;
    int gold = 0;
    std::vector<std::string> deck;
    std::vector<bool> upgraded;
    std::vector<std::string> relics;
    std::vector<int> mapVisited;
    int mapCurrent = -1;
    int battlesFought = 0;

    void reset(const std::string& id, int hp, const std::vector<std::string>& startingDeck,
               const std::vector<std::string>& startingRelics) {
        characterId = id;
        maxHealth = hp;
        health = hp;
        gold = 0;
        deck = startingDeck;
        upgraded.assign(deck.size(), false);
        relics = startingRelics;
        mapVisited.clear();
        mapCurrent = -1;
        battlesFought = 0;
    }
};

inline RunProgress& runProgress() {
    static RunProgress progress;
    return progress;
}
