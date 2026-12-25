#pragma once

#include <string>
#include <vector>

namespace battle {

enum class CardType {
    Attack,
    Skill,
    Power
};

enum class CardTarget {
    None,
    Self,
    SingleEnemy,
    AllEnemies,
    RandomEnemy
};

enum class CardRarity {
    Starter,
    Common,
    Uncommon,
    Rare
};

enum class StanceKind {
    None,
    Calm,
    Wrath,
    Divinity
};

enum class StatusKind {
    Vulnerable,
    Weak,
    Strength,
    Dexterity,
    Poison
};

enum class EffectKind {
    Damage,
    DamageAll,
    Block,
    Draw,
    GainEnergy,
    ApplyStatus,
    EnterStance,
    ExitStance,
    GainMantra,
    DamageThenBlockEqual,
    DamageWithMantra,
    ExtraTurn,
    QueueDeath,
    AddPower
};

enum class EffectCondition {
    None,
    TargetIntentAttack,
    TargetIntentNotAttack,
    InStanceCalm,
    InStanceWrath,
    NotInStanceWrath
};

enum class RepeatMode {
    Once,
    Times,
    PerEnemy
};

struct EffectSpec {
    EffectKind kind = EffectKind::Damage;

    int amount = 0;

    // Times 时使用，必须大于 0。
    int times = 1;

    StatusKind status = StatusKind::Vulnerable;
    int statusStacks = 0;

    StanceKind stance = StanceKind::None;
    EffectCondition condition = EffectCondition::None;
    RepeatMode repeat = RepeatMode::Once;

    // None 表示沿用整张牌的默认目标。
    CardTarget target = CardTarget::None;
};

struct Card {
    // 前五个字段保持原顺序，兼容原来的：
    // {"strike", "Card A", 1, 6, 0}
    std::string id;
    std::string name;
    int cost = 0;
    int damage = 0;
    int block = 0;

    std::string description;

    CardType type = CardType::Attack;
    CardTarget target = CardTarget::None;
    CardRarity rarity = CardRarity::Common;

    bool retain = false;
    bool exhaust = false;
    bool ethereal = false;
    bool upgradedEthereal = false;

    // 非空时，只执行 effects，不再额外执行 damage/block。
    std::vector<EffectSpec> effects;

    // 费用 -1 和空效果列表表示沿用基础值。
    int upgradedCost = -1;
    bool upgradedRetain = false;
    std::vector<EffectSpec> upgradedEffects;
    bool losesEtherealOnUpgrade = false;
    int costReductionOnRetain = 0;
};

} // namespace battle
