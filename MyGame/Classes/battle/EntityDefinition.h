#pragma once

#include "Card.h"

#include <string>
#include <vector>

namespace battle {

enum class EnemyActionKind {
    Attack,
    Block,
    ApplyStatus,
    Split
};

struct EnemyAction {
    EnemyActionKind kind = EnemyActionKind::Attack;
    int amount = 0;
    int hits = 1;

    StatusKind status = StatusKind::Strength;
    bool targetPlayer = false;

    // -1 表示不使用条件分支。
    // 若执行该动作时玩家防御达到阈值，改用 alternativeAmount。
    int playerBlockThreshold = -1;
    int alternativeAmount = 0;
    int splitCount = 2;
    std::string spawnEnemyId;
};

struct EnemyIntentSpec {
    std::string name;
    std::string description;
    std::vector<EnemyAction> actions;
};

struct EntityDefinition {
    // 保留原有前三个字段的顺序。
    std::string id;
    std::string name;
    int maxHealth = 0;

    std::vector<EnemyIntentSpec> pattern;

    // 0 表示没有二阶段；50 表示生命不超过最大生命的 50%。
    int phaseTwoHealthPercent = 0;
    std::vector<EnemyIntentSpec> phaseTwoPattern;
};

} // namespace battle