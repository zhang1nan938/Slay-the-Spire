#pragma once

#include "battle/EntityDefinition.h"

namespace content {

inline battle::EntityDefinition getTestEnemyDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "test_guard";
    enemy.name = "测试守卫";
    enemy.maxHealth = 40;

    EnemyAction attack;
    attack.kind = EnemyActionKind::Attack;
    attack.amount = 3;
    attack.hits = 2;

    EnemyAction block;
    block.kind = EnemyActionKind::Block;
    block.amount = 6;

    EnemyIntentSpec first;
    first.name = "连击";
    first.description = "攻击两次，每次基础伤害三点。";
    first.actions = {attack};

    EnemyIntentSpec second;
    second.name = "防守";
    second.description = "获得六点防御。";
    second.actions = {block};

    enemy.pattern = {first, second};

    enemy.phaseTwoHealthPercent = 50;

    attack.amount = 5;
    attack.hits = 2;

    EnemyIntentSpec enraged;
    enraged.name = "强化连击";
    enraged.description = "攻击两次，每次基础伤害五点，然后获得六点防御。";
    enraged.actions = {attack, block};

    enemy.phaseTwoPattern = {enraged};

    return enemy;
}

} // namespace content