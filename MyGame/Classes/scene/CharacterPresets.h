#pragma once

#include <string>
#include <vector>

#include "cocos2d.h"

/// C 侧的演示用角色/敌人配置。等 B 的 CharacterDatabase 定稿后，这里只做适配。
struct CharacterPreset {
    std::string id;
    std::string name;
    std::string title;
    std::string mechanic;
    std::string portrait;
    int maxHealth = 70;
    std::vector<std::string> deck;
    std::vector<std::string> relics;
    cocos2d::Color4F accent;
};

struct EnemyPreset {
    std::string id;
    std::string portrait;
};

inline const std::vector<CharacterPreset>& characterPresets() {
    static const std::vector<CharacterPreset> presets = {
        {
            "milk_dragon",
            "奶龙",
            "平静与愤怒的行者",
            "在平静中积蓄能量，在愤怒中打出双倍伤害。",
            "art/characters/milk_dragon.png",
            70,
            {"strike", "strike", "strike", "strike", "strike",
             "defend", "defend", "defend", "defend", "defend",
             "calm", "wrath"},
            {"milk_egg"},
            cocos2d::Color4F(0.95f, 0.80f, 0.42f, 1.0f)
        },
        {
            "frost_dragon",
            "霜龙",
            "连击与护甲的猎手",
            "用连击压制敌人，用护甲拖到对手露出破绽。",
            "art/characters/frost_dragon.png",
            64,
            {"strike", "strike", "strike", "strike",
             "defend", "defend", "defend",
             "milk_combo", "glance", "prostration", "crescendo"},
            {},
            cocos2d::Color4F(0.52f, 0.78f, 1.0f, 1.0f)
        }
    };
    return presets;
}

inline const CharacterPreset* findCharacterPreset(const std::string& id) {
    for (const auto& preset : characterPresets()) {
        if (preset.id == id) return &preset;
    }
    return nullptr;
}

inline const std::vector<EnemyPreset>& demoEncounter() {
    static const std::vector<EnemyPreset> enemies = {
        {"brute", "art/enemies/diver.png"},
        {"big_slime", "art/enemies/big_slime.png"}
    };
    return enemies;
}

inline const std::vector<EnemyPreset>& encounterForBattle(int battleIndex) {
    static const std::vector<std::vector<EnemyPreset>> encounters = {
        {{"brute", "art/enemies/diver.png"},
         {"big_slime", "art/enemies/big_slime.png"}},
        {{"wet_conch", "art/enemies/crab.png"},
         {"brute", "art/enemies/diver.png"}},
        {{"big_slime", "art/enemies/big_slime.png"},
         {"wet_conch", "art/enemies/crab.png"}}
    };
    const size_t index = static_cast<size_t>((battleIndex < 0 ? 0 : battleIndex) % encounters.size());
    return encounters[index];
}

inline std::string enemyPortrait(const std::string& id) {
    static const std::vector<EnemyPreset> portraits = {
        {"brute", "art/enemies/diver.png"},
        {"big_slime", "art/enemies/big_slime.png"},
        {"small_slime", "art/enemies/small_slime.png"},
        {"wet_conch", "art/enemies/crab.png"},
        {"diver", "art/enemies/diver.png"},
        {"squid", "art/enemies/squid.png"},
        {"whale", "art/enemies/whale.png"},
        {"angler", "art/enemies/angler.png"},
        {"cultist", "art/enemies/cultist.png"},
        {"jelly", "art/enemies/jelly.png"},
        {"plant", "art/enemies/plant.png"},
        {"crab", "art/enemies/crab.png"}
    };
    for (const auto& entry : portraits) {
        if (entry.id == id) return entry.portrait;
    }
    return "art/enemies/diver.png";
}
