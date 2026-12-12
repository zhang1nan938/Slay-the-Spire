//一个可选角色需要提供哪些初始数据
#pragma once

#include "battle/EntityDefinition.h"

#include <string>
#include <vector>

namespace content {

struct CharacterDefinition {
    battle::EntityDefinition entity;

    // 重复 ID 表示牌组中有多张相同牌。
    std::vector<std::string> startingDeck;

    std::vector<std::string> startingRelics;
};

inline CharacterDefinition getMilkDragonDefinition()
{
    CharacterDefinition character;

    character.entity.id = "milk_dragon";
    character.entity.name = "奶龙";
    character.entity.maxHealth = 70;

    character.startingDeck = {
        "strike", "strike", "strike", "strike", "strike",
        "defend", "defend", "defend", "defend", "defend",
        "calm", "wrath"
    };

    character.startingRelics = {
        "milk_egg"
    };

    return character;
}

} // namespace content