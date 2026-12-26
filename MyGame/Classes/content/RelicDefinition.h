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
    Heal,
    DamageAll,
    EnterStance
};

struct RelicEffect {
    RelicEffectKind kind = RelicEffectKind::GainBlock;

    std::string cardId;
    int amount = 0;

    battle::StatusKind status = battle::StatusKind::Strength;
    battle::StanceKind stance = battle::StanceKind::None;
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
    bool requireZeroBlock = false;
    bool resetCounterAtPlayerTurnStart = false;
    std::string requiredCharacterId;

    // 是否可能出现在随机遗物池（宝箱/奖励）中。
    // 初始遗物和测试遗物设为 false。
    bool obtainable = true;
};

inline RelicDefinition getMilkEggDefinition()
{
    RelicDefinition relic;
    relic.id = "milk_egg";
    relic.name = "奶蛋";
    relic.description = "战斗开始，初始抽牌后加入一张奶蛋。";
    relic.trigger = RelicTrigger::BattleStart;
    relic.obtainable = false;

    RelicEffect effect;
    effect.kind = RelicEffectKind::AddCardToHand;
    effect.cardId = "milk_egg_card";
    effect.amount = 1;

    relic.effects.push_back(effect);
    return relic;
}

inline RelicDefinition getMilkLocketDefinition()
{
    RelicDefinition relic;
    relic.id = "milk_locket";
    relic.name = "奶龙吊坠盒";
    relic.description = "战斗开始时进入平静；仅奶龙可以装备。";
    relic.trigger = RelicTrigger::BattleStart;
    relic.requiredCharacterId = "milk_dragon";

    RelicEffect effect;
    effect.kind = RelicEffectKind::EnterStance;
    effect.stance = battle::StanceKind::Calm;
    relic.effects.push_back(effect);
    return relic;
}

inline RelicDefinition getLetterOpenerDefinition()
{
    RelicDefinition relic;
    relic.id = "letter_opener";
    relic.name = "开信刀";
    relic.description = "本回合打出第 3 张技能牌时，对所有敌人造成 6 点伤害。";
    relic.trigger = RelicTrigger::CardPlayed;
    relic.filterCardType = true;
    relic.requiredCardType = battle::CardType::Skill;
    relic.everyN = 3;
    relic.resetCounterAtPlayerTurnStart = true;

    RelicEffect effect;
    effect.kind = RelicEffectKind::DamageAll;
    effect.amount = 6;
    relic.effects.push_back(effect);
    return relic;
}

inline RelicDefinition getOrichalcumDefinition()
{
    RelicDefinition relic;
    relic.id = "orichalcum";
    relic.name = "奥利哈刚";
    relic.description = "玩家回合结束时若没有防御，获得 6 点防御。";
    relic.trigger = RelicTrigger::PlayerTurnEnd;
    relic.requireZeroBlock = true;

    RelicEffect effect;
    effect.kind = RelicEffectKind::GainBlock;
    effect.amount = 6;
    relic.effects.push_back(effect);
    return relic;
}

// 通用遗物：金刚杵。战斗开始时获得 1 点力量。
inline RelicDefinition getVajraDefinition()
{
    RelicDefinition relic;
    relic.id = "vajra";
    relic.name = "金刚杵";
    relic.description = "战斗开始时获得 1 点力量。";
    relic.trigger = RelicTrigger::BattleStart;

    RelicEffect effect;
    effect.kind = RelicEffectKind::ApplyStatus;
    effect.status = battle::StatusKind::Strength;
    effect.amount = 1;
    relic.effects.push_back(effect);
    return relic;
}

// 通用遗物：灯笼。每场战斗第一回合额外获得 1 点能量。
inline RelicDefinition getLanternDefinition()
{
    RelicDefinition relic;
    relic.id = "lantern";
    relic.name = "灯笼";
    relic.description = "每场战斗的第一回合额外获得 1 点能量。";
    relic.trigger = RelicTrigger::BattleStart;

    RelicEffect effect;
    effect.kind = RelicEffectKind::GainEnergy;
    effect.amount = 1;
    relic.effects.push_back(effect);
    return relic;
}

inline const std::vector<RelicDefinition>& getAllRelics()
{
    static const std::vector<RelicDefinition> definitions = [] {
        std::vector<RelicDefinition> result;
        result.push_back(getMilkEggDefinition());
        result.push_back(getMilkLocketDefinition());
        result.push_back(getLetterOpenerDefinition());
        result.push_back(getOrichalcumDefinition());
        result.push_back(getVajraDefinition());
        result.push_back(getLanternDefinition());

        // 测试样例，不是 B 的正式遗物设计。
        RelicDefinition attackRelic;
        attackRelic.id = "test_attack_energy";
        attackRelic.name = "测试：攻击回能";
        attackRelic.obtainable = false;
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
        emptyHandRelic.obtainable = false;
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

// 某件遗物能否出现在该角色的随机遗物池（宝箱/奖励）中：
// 排除不可获得（初始/测试）、角色专属不匹配、已经拥有的遗物。
inline bool isRelicObtainable(
    const RelicDefinition& relic,
    const std::string& characterId,
    const std::vector<std::string>& ownedRelicIds)
{
    if (!relic.obtainable) return false;

    if (!relic.requiredCharacterId.empty() &&
        relic.requiredCharacterId != characterId) {
        return false;
    }

    for (const auto& owned : ownedRelicIds) {
        if (owned == relic.id) return false;
    }

    return true;
}

// 返回该角色当前可从随机池获得的遗物（用于宝箱等）。
// 顺序与 getAllRelics() 一致；随机抽取由调用方（C）负责。
inline std::vector<const RelicDefinition*> getObtainableRelics(
    const std::string& characterId,
    const std::vector<std::string>& ownedRelicIds)
{
    std::vector<const RelicDefinition*> pool;
    for (const auto& relic : getAllRelics()) {
        if (isRelicObtainable(relic, characterId, ownedRelicIds)) {
            pool.push_back(&relic);
        }
    }
    return pool;
}

} // namespace content
