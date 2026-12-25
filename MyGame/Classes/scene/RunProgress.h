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
    std::vector<std::string> relics;

    void reset(const std::string& id, int hp, const std::vector<std::string>& startingDeck,
               const std::vector<std::string>& startingRelics) {
        characterId = id;
        maxHealth = hp;
        health = hp;
        gold = 0;
        deck = startingDeck;
        relics = startingRelics;
    }
};

inline RunProgress& runProgress() {
    static RunProgress progress;
    return progress;
}
