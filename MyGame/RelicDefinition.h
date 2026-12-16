//遗物不能只在角色数据里放一个名字，还要有触发时机和效果参数。
#pragma once

#include "battle/Card.h"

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
    GainBlock,
    Draw,
    ApplyStatus,
    Heal
};

struct RelicEffect {
    RelicEffectKind kind = RelicEffectKind::GainBlock;

    std::string cardId;
    int amount = 0;

    battle::StatusKind status = battle::StatusKind::Strength;
};

// 条件和计数属于整件遗物，一次触发可以执行多个效果。
struct RelicDefinition {
    std::string id;
    std::string name;
    RelicTrigger trigger = RelicTrigger::BattleStart;
    std::vector<RelicEffect> effects;

    std::string description;

    bool filterCardType = false;
    battle::CardType requiredCardType = battle::CardType::Attack;

    int everyN = 1;
    bool requireEmptyHand = false;
};

inline RelicDefinition getMilkEggDefinition()
{
    RelicDefinition relic;
    relic.id = "milk_egg";
    relic.name = "奶蛋";
    relic.description = "战斗开始，初始抽牌后加入一张奶蛋。";
    relic.trigger = RelicTrigger::BattleStart;

    RelicEffect effect;
    effect.kind = RelicEffectKind::AddCardToHand;
    effect.cardId = "milk_egg_card";
    effect.amount = 1;

    relic.effects.push_back(effect);
    return relic;
}

inline const std::vector<RelicDefinition>& getAllRelics()
{
    static const std::vector<RelicDefinition> definitions = [] {
        std::vector<RelicDefinition> result;
        result.push_back(getMilkEggDefinition());

        // 测试样例，不是 B 的正式遗物设计。
        RelicDefinition attackRelic;
        attackRelic.id = "test_attack_energy";
        attackRelic.name = "测试：攻击回能";
        attackRelic.description = "每打出三张攻击牌，获得一点能量。";
        attackRelic.trigger = RelicTrigger::CardPlayed;
        attackRelic.filterCardType = true;
        attackRelic.requiredCardType = battle::CardType::Attack;
        attackRelic.everyN = 3;

        RelicEffect energy;
        energy.kind = RelicEffectKind::GainEnergy;
        energy.amount = 1;
        attackRelic.effects.push_back(energy);
        result.push_back(attackRelic);

        RelicDefinition emptyHandRelic;
        emptyHandRelic.id = "test_empty_hand_block";
        emptyHandRelic.name = "测试：空手防御";
        emptyHandRelic.description =
            "玩家回合结束，弃牌前若手牌为空，获得四点防御。";
        emptyHandRelic.trigger = RelicTrigger::PlayerTurnEnd;
        emptyHandRelic.requireEmptyHand = true;

        RelicEffect block;
        block.kind = RelicEffectKind::GainBlock;
        block.amount = 4;
        emptyHandRelic.effects.push_back(block);
        result.push_back(emptyHandRelic);

        return result;
    }();

    return definitions;
}

inline const RelicDefinition* findRelic(const std::string& id)
{
    for (const auto& relic : getAllRelics()) {
        if (relic.id == id) return &relic;
    }
    return nullptr;
}

} // namespace content