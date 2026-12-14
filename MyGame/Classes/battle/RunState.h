#pragma once
#include <string>
#include <vector>
namespace battle {
// Persists between encounters. Block, poison, energy and active piles belong to Battle and reset.
struct RunState {
    std::string characterId;
    std::vector<std::string> relicIds;
    int playerHealth = 30;
    int maxHealth = 30;
    int gold = 0;
    std::vector<std::string> deckCardIds;
};
} // namespace battle
