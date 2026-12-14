//遗物不能只在角色数据里放一个名字，还要有触发时机和效果参数。
#pragma once

#include <string>
#include <vector>

namespace content {

enum class RelicTrigger {
    BattleStart,
    CardPlayed,
    PlayerTurnEnd
};

enum class RelicEffectKind {
    AddCardToHand,
    GainEnergy,
    GainBlock
};

struct RelicEffect {
    RelicEffectKind kind = RelicEffectKind::AddCardToHand;

    std::string cardId;
    int amount = 1;
};

struct RelicDefinition {
    std::string id;
    std::string name;

    RelicTrigger trigger = RelicTrigger::BattleStart;

    std::vector<RelicEffect> effects;
};

inline RelicDefinition getMilkEggDefinition()
{
    RelicDefinition relic;

    relic.id = "milk_egg";
    relic.name = "奶蛋";
    relic.trigger = RelicTrigger::BattleStart;

    RelicEffect effect;
    effect.kind = RelicEffectKind::AddCardToHand;
    effect.cardId = "milk_egg_card";
    effect.amount = 1;

    relic.effects.push_back(effect);

    return relic;
}

} // namespace content