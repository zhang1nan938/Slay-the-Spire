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

// 普通小怪（名字、id 暂为占位，确认后再改）：
// 45 点生命，三回合循环：
//   第 1 回合：攻击 7。
//   第 2 回合：攻击 2 点 4 次。
//   第 3 回合：不攻击，获得 2 点力量，并获得 11 点格挡。
// 力量和格挡都由现有 EnemyAction 直接支持，不需要 A 改引擎。
inline battle::EntityDefinition getBruteDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "brute";
    enemy.name = "普通小怪";
    enemy.maxHealth = 45;

    EnemyAction heavyAttack;
    heavyAttack.kind = EnemyActionKind::Attack;
    heavyAttack.amount = 7;
    heavyAttack.hits = 1;

    EnemyAction flurry;
    flurry.kind = EnemyActionKind::Attack;
    flurry.amount = 2;
    flurry.hits = 4;

    // targetPlayer = false：把力量施加给自己。
    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyAction guard;
    guard.kind = EnemyActionKind::Block;
    guard.amount = 11;

    EnemyIntentSpec first;
    first.name = "重击";
    first.description = "攻击 7 点。";
    first.actions = {heavyAttack};

    EnemyIntentSpec second;
    second.name = "连打";
    second.description = "攻击 2 点 4 次。";
    second.actions = {flurry};

    EnemyIntentSpec third;
    third.name = "蓄力";
    third.description = "获得 2 点力量，并获得 11 点格挡。";
    third.actions = {strengthen, guard};

    enemy.pattern = {first, second, third};

    return enemy;
}

// 潮湿海螺：45 点生命，三回合循环：
//   第 1 回合：攻击 7。
//   第 2 回合：获得 1 点力量，并给予玩家 1 层虚弱。
//   第 3 回合：攻击 2 点 3 次（第 2 回合力量 +1 后实际为 3 点 3 次）。
// 全部可由现有 EnemyAction 表达，不需要 A 改引擎。
inline battle::EntityDefinition getWetConchDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "wet_conch";
    enemy.name = "潮湿海螺";
    enemy.maxHealth = 45;

    EnemyAction shellStrike;
    shellStrike.kind = EnemyActionKind::Attack;
    shellStrike.amount = 7;
    shellStrike.hits = 1;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 1;
    strengthen.targetPlayer = false;

    EnemyAction weaken;
    weaken.kind = EnemyActionKind::ApplyStatus;
    weaken.status = StatusKind::Weak;
    weaken.amount = 1;
    weaken.targetPlayer = true;

    EnemyAction multiStrike;
    multiStrike.kind = EnemyActionKind::Attack;
    multiStrike.amount = 2;
    multiStrike.hits = 3;

    EnemyIntentSpec first;
    first.name = "螺壳撞击";
    first.description = "攻击 7 点。";
    first.actions = {shellStrike};

    EnemyIntentSpec second;
    second.name = "潮汐";
    second.description = "获得 1 点力量，并给予 1 层虚弱。";
    second.actions = {strengthen, weaken};

    EnemyIntentSpec third;
    third.name = "连续潮击";
    third.description = "攻击 2 点 3 次。";
    third.actions = {multiStrike};

    enemy.pattern = {first, second, third};

    return enemy;
}

// 大史莱姆（基础形态）：
// 60 点生命，两回合循环：
//   第 1 回合：攻击 6。
//   第 2 回合：攻击 3 点 3 次，然后获得 2 点力量。
// 特殊机制“分裂”：生命降到一半（默认按 50%，即 <= 30）以下时，
// 意图会立刻改为“分裂”，下个敌方回合由 Battle 的 Split 动作结算，
// 分裂成两只小史莱姆。
inline battle::EntityDefinition getBigSlimeDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "big_slime";
    enemy.name = "大史莱姆";
    enemy.maxHealth = 60;

    EnemyAction slam;
    slam.kind = EnemyActionKind::Attack;
    slam.amount = 6;
    slam.hits = 1;

    EnemyAction multiSlam;
    multiSlam.kind = EnemyActionKind::Attack;
    multiSlam.amount = 3;
    multiSlam.hits = 3;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyIntentSpec first;
    first.name = "黏液拍击";
    first.description = "攻击 6 点。";
    first.actions = {slam};

    EnemyIntentSpec second;
    second.name = "黏液连击";
    second.description = "攻击 3 点 3 次，然后获得 2 点力量。";
    second.actions = {multiSlam, strengthen};

    enemy.pattern = {first, second};

    // 生命降到 50% 以下时切换为分裂意图。
    EnemyAction split;
    split.kind = EnemyActionKind::Split;
    split.splitCount = 2;
    split.spawnEnemyId = "small_slime";

    EnemyIntentSpec splitIntent;
    splitIntent.name = "分裂";
    splitIntent.description = "分裂成两只小史莱姆。";
    splitIntent.actions = {split};

    enemy.phaseTwoHealthPercent = 50;
    enemy.phaseTwoPattern = {splitIntent};

    return enemy;
}

// 小史莱姆：大史莱姆分裂后的形态。
// 两回合循环：
//   第 1 回合：攻击 5（基础值，受继承的力量加成）。
//   第 2 回合：攻击 2 点 3 次（基础值，受继承的力量加成）。
// 小史莱姆自己不会再获得力量。
// maxHealth 只是定义上的默认值；实际分裂时引擎应把生命设为
// 大史莱姆分裂时的当前生命，并继承大史莱姆的力量和玩家施加的负面状态。
inline battle::EntityDefinition getSmallSlimeDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "small_slime";
    enemy.name = "小史莱姆";
    enemy.maxHealth = 30;

    EnemyAction poke;
    poke.kind = EnemyActionKind::Attack;
    poke.amount = 5;
    poke.hits = 1;

    EnemyAction multiPoke;
    multiPoke.kind = EnemyActionKind::Attack;
    multiPoke.amount = 2;
    multiPoke.hits = 3;

    EnemyIntentSpec first;
    first.name = "黏液冲击";
    first.description = "攻击 5 点。";
    first.actions = {poke};

    EnemyIntentSpec second;
    second.name = "黏液连打";
    second.description = "攻击 2 点 3 次。";
    second.actions = {multiPoke};

    enemy.pattern = {first, second};

    return enemy;
}

} // namespace content