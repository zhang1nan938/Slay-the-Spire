#pragma once

#include "battle/EntityDefinition.h"

namespace content {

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

// 异鸟（精英怪，id 暂定 strange_bird）：
// 90 点生命，三回合循环：
//   第 1 回合：攻击 14。
//   第 2 回合：攻击 3 点 3 次，然后获得 2 点力量。
//   第 3 回合：攻击 8，然后给予玩家 2 层易伤。
// 全部可由现有 EnemyAction 表达，不需要 A 改引擎。
inline battle::EntityDefinition getStrangeBirdDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "strange_bird";
    enemy.name = "异鸟";
    enemy.maxHealth = 90;

    EnemyAction peck;
    peck.kind = EnemyActionKind::Attack;
    peck.amount = 14;
    peck.hits = 1;

    EnemyAction talons;
    talons.kind = EnemyActionKind::Attack;
    talons.amount = 3;
    talons.hits = 3;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyAction strikeAndCurse;
    strikeAndCurse.kind = EnemyActionKind::Attack;
    strikeAndCurse.amount = 8;
    strikeAndCurse.hits = 1;

    EnemyAction expose;
    expose.kind = EnemyActionKind::ApplyStatus;
    expose.status = StatusKind::Vulnerable;
    expose.amount = 2;
    expose.targetPlayer = true;

    EnemyIntentSpec first;
    first.name = "俯冲";
    first.description = "攻击 14 点。";
    first.actions = {peck};

    EnemyIntentSpec second;
    second.name = "碎羽爪击";
    second.description = "攻击 3 点 3 次，然后获得 2 点力量。";
    second.actions = {talons, strengthen};

    EnemyIntentSpec third;
    third.name = "诅咒啄击";
    third.description = "攻击 8 点，并给予 2 层易伤。";
    third.actions = {strikeAndCurse, expose};

    enemy.pattern = {first, second, third};
    enemy.rank = battle::EnemyRank::Elite;
    return enemy;
}

// 下水道蚌（id 暂定 sewer_clam）：
// 45 点生命，初始拥有 9 层覆甲，三回合循环：
//   第 1 回合：攻击 5。
//   第 2 回合：攻击 7。
//   第 3 回合：攻击 3 点 2 次，然后获得 2 点力量。
// 覆甲机制：每个敌方回合开始时获得等同层数的护甲，每个回合结束后层数 -1。
inline battle::EntityDefinition getSewerClamDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "sewer_clam";
    enemy.name = "下水道蚌";
    enemy.maxHealth = 45;

    EnemyAction bite;
    bite.kind = EnemyActionKind::Attack;
    bite.amount = 5;
    bite.hits = 1;

    EnemyAction clamp;
    clamp.kind = EnemyActionKind::Attack;
    clamp.amount = 7;
    clamp.hits = 1;

    EnemyAction multiBite;
    multiBite.kind = EnemyActionKind::Attack;
    multiBite.amount = 3;
    multiBite.hits = 2;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyIntentSpec first;
    first.name = "蚌击";
    first.description = "攻击 5 点。";
    first.actions = {bite};

    EnemyIntentSpec second;
    second.name = "夹击";
    second.description = "攻击 7 点。";
    second.actions = {clamp};

    EnemyIntentSpec third;
    third.name = "多重咬合";
    third.description = "攻击 3 点 2 次，然后获得 2 点力量。";
    third.actions = {multiBite, strengthen};

    enemy.pattern = {first, second, third};

    enemy.initialPlatedArmor = 9;
    return enemy;
}

inline battle::EntityDefinition getBiterFirstDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "biter_first";
    enemy.name = "小啃兽";
    enemy.maxHealth = 30;

    EnemyAction bite;
    bite.kind = EnemyActionKind::Attack;
    bite.amount = 5;

    EnemyAction encourage;
    encourage.kind = EnemyActionKind::ApplyStatus;
    encourage.status = StatusKind::Strength;
    encourage.amount = 3;
    encourage.targetEnemyId = "biter_second";

    EnemyAction tear;
    tear.kind = EnemyActionKind::Attack;
    tear.amount = 10;

    EnemyIntentSpec first;
    first.name = "啃咬";
    first.description = "攻击 5 点。";
    first.actions = {bite};

    EnemyIntentSpec second;
    second.name = "鼓舞";
    second.description = "使另一只小啃兽获得 3 点力量。";
    second.actions = {encourage};

    EnemyIntentSpec third;
    third.name = "撕咬";
    third.description = "攻击 10 点。";
    third.actions = {tear};

    enemy.pattern = {first, second, third};
    return enemy;
}

inline battle::EntityDefinition getBiterSecondDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "biter_second";
    enemy.name = "小啃兽";
    enemy.maxHealth = 35;
    enemy.switchPatternWhenEnemyDead = "biter_first";

    EnemyAction passiveBlock;
    passiveBlock.kind = EnemyActionKind::Block;
    passiveBlock.amount = 11;

    EnemyIntentSpec passive;
    passive.hidden = true;
    passive.actions = {passiveBlock};

    EnemyAction attackFive;
    attackFive.kind = EnemyActionKind::Attack;
    attackFive.amount = 5;

    EnemyAction attackThreeTimes;
    attackThreeTimes.kind = EnemyActionKind::Attack;
    attackThreeTimes.amount = 3;
    attackThreeTimes.hits = 3;

    EnemyIntentSpec firstAttack;
    firstAttack.name = "啃咬";
    firstAttack.description = "攻击 5 点。";
    firstAttack.actions = {attackFive};

    EnemyIntentSpec secondAttack;
    secondAttack.name = "连续啃咬";
    secondAttack.description = "攻击 3 点 3 次。";
    secondAttack.actions = {attackThreeTimes};

    enemy.pattern = {passive};
    enemy.phaseTwoPattern = {firstAttack, secondAttack};
    return enemy;
}

// 戒律钟僧（精英，id 暂定 bell_monk）：
// 80 点生命。
// 被动：每个玩家回合内，玩家每打出第 3 张牌（第 6、9…张同理），
//   对玩家造成 3 点可被格挡的伤害；回合结束重新计数。
// 意图三回合循环：
//   第 1 回合：攻击 8。
//   第 2 回合：获得 10 点格挡，获得 1 点力量。
//   第 3 回合：攻击 2 点 3 次（获得 1 点力量后实际为 3 点 3 次）。
inline battle::EntityDefinition getBellMonkDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "bell_monk";
    enemy.name = "戒律钟僧";
    enemy.maxHealth = 80;
    enemy.rank = EnemyRank::Elite;
    enemy.punishEveryNCards = 3;
    enemy.punishCardsDamage = 3;

    EnemyAction strike;
    strike.kind = EnemyActionKind::Attack;
    strike.amount = 8;
    strike.hits = 1;

    EnemyAction guard;
    guard.kind = EnemyActionKind::Block;
    guard.amount = 10;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 1;
    strengthen.targetPlayer = false;

    EnemyAction toll;
    toll.kind = EnemyActionKind::Attack;
    toll.amount = 2;
    toll.hits = 3;

    EnemyIntentSpec first;
    first.name = "钟击";
    first.description = "攻击 8 点。";
    first.actions = {strike};

    EnemyIntentSpec second;
    second.name = "入定";
    second.description = "获得 10 点格挡，并获得 1 点力量。";
    second.actions = {guard, strengthen};

    EnemyIntentSpec third;
    third.name = "连钟";
    third.description = "攻击 2 点 3 次。";
    third.actions = {toll};

    enemy.pattern = {first, second, third};

    return enemy;
}

// 鬼祟珊瑚群（精英，id 暂定 eerie_coral）：
// 75 点生命。
// 被动：每个回合内最多受到 20 点伤害。
// 意图四回合循环：
//   第 1 回合：不攻击，下回合开始时获得 10 点防御。
//   第 2 回合：攻击 10。
//   第 3 回合：攻击 8，并获得 3 点力量。
//   第 4 回合：攻击 5 点 2 次（获得 3 点力量后实际为 8 点 2 次）。
inline battle::EntityDefinition getEerieCoralDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "eerie_coral";
    enemy.name = "鬼祟珊瑚群";
    enemy.maxHealth = 75;
    enemy.rank = EnemyRank::Elite;
    enemy.maxDamagePerPlayerTurn = 20;

    EnemyAction strikeTen;
    strikeTen.kind = EnemyActionKind::Attack;
    strikeTen.amount = 10;
    strikeTen.hits = 1;

    EnemyAction strikeEight;
    strikeEight.kind = EnemyActionKind::Attack;
    strikeEight.amount = 8;
    strikeEight.hits = 1;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 3;
    strengthen.targetPlayer = false;

    EnemyAction doubleStrike;
    doubleStrike.kind = EnemyActionKind::Attack;
    doubleStrike.amount = 5;
    doubleStrike.hits = 2;

    // 第 1 回合本身不行动；下回合开始时获得 10 点格挡。
    EnemyAction waitPlaceholder;
    waitPlaceholder.kind = EnemyActionKind::DelayBlock;
    waitPlaceholder.amount = 10;

    EnemyIntentSpec first;
    first.name = "珊瑚蓄势";
    first.description = "不攻击；下回合开始时获得 10 点防御。";
    first.actions = {waitPlaceholder};

    EnemyIntentSpec second;
    second.name = "尖刺穿刺";
    second.description = "攻击 10 点。";
    second.actions = {strikeTen};

    EnemyIntentSpec third;
    third.name = "珊瑚生长";
    third.description = "攻击 8 点，并获得 3 点力量。";
    third.actions = {strikeEight, strengthen};

    EnemyIntentSpec fourth;
    fourth.name = "群刺";
    fourth.description = "攻击 5 点 2 次。";
    fourth.actions = {doubleStrike};

    enemy.pattern = {first, second, third, fourth};

    return enemy;
}

inline battle::EntityDefinition getFaultRobotDefinition()
{
    using namespace battle;
    EntityDefinition enemy;
    enemy.id = "fault_robot";
    enemy.name = "故障机器人";
    enemy.maxHealth = 60;
    enemy.initialArtifact = 1;

    EnemyAction attackEight;
    attackEight.kind = EnemyActionKind::Attack;
    attackEight.amount = 8;

    EnemyAction charge;
    charge.kind = EnemyActionKind::Block;
    charge.amount = 0;

    EnemyAction attackThreeTimes;
    attackThreeTimes.kind = EnemyActionKind::Attack;
    attackThreeTimes.amount = 2;
    attackThreeTimes.hits = 3;

    EnemyAction delayedBlock;
    delayedBlock.kind = EnemyActionKind::DelayBlock;
    delayedBlock.amount = 11;

    EnemyAction delayedStrength;
    delayedStrength.kind = EnemyActionKind::DelayApplyStatus;
    delayedStrength.status = StatusKind::Strength;
    delayedStrength.amount = 3;

    EnemyIntentSpec first;
    first.name = "攻击";
    first.description = "攻击 8 点。";
    first.actions = {attackEight};

    EnemyIntentSpec second;
    second.name = "充能";
    second.description = "本回合不行动。";
    second.actions = {charge};

    EnemyIntentSpec third;
    third.name = "强化连击";
    third.description = "下回合开始获得 11 点格挡和 3 点力量，然后攻击 2 点 3 次。";
    third.actions = {delayedBlock, delayedStrength, attackThreeTimes};

    enemy.pattern = {first, second, third};
    return enemy;
}

// 最终首领（两个角色机制完全相同，只有 id / 名称 / 贴图不同）：
//   奶龙 → boss_bear（熊大）；宿傩 → boss_gojo（五条悟）。
// 200 点生命，四回合循环：
//   第 1 回合：攻击 12。
//   第 2 回合：攻击 7 点 2 次。
//   第 3 回合：蓄力，不行动；下个玩家回合开始时获得 1 层无实体和 2 点力量。
//   第 4 回合：攻击 10（+2 力量后实际为 12）；
//             该玩家回合内首领有 1 层无实体，每次受到的伤害降为 1。
// 延迟效果放在第 4 回合的意图里，由引擎在下个玩家回合开始、玩家出牌前结算。
inline battle::EntityDefinition getFinalBossDefinition(const std::string& characterId)
{
    using namespace battle;

    EntityDefinition enemy;
    if (characterId == "sukuna") {
        enemy.id = "boss_gojo";
        enemy.name = "五条悟";
    } else {
        enemy.id = "boss_bear";
        enemy.name = "熊大";
    }
    enemy.maxHealth = 200;
    enemy.rank = EnemyRank::Boss;

    EnemyAction strikeTwelve;
    strikeTwelve.kind = EnemyActionKind::Attack;
    strikeTwelve.amount = 12;
    strikeTwelve.hits = 1;

    EnemyAction doubleStrike;
    doubleStrike.kind = EnemyActionKind::Attack;
    doubleStrike.amount = 7;
    doubleStrike.hits = 2;

    EnemyAction charge;
    charge.kind = EnemyActionKind::Block;
    charge.amount = 0;

    EnemyAction delayedIntangible;
    delayedIntangible.kind = EnemyActionKind::DelayApplyStatus;
    delayedIntangible.status = StatusKind::Intangible;
    delayedIntangible.amount = 1;

    EnemyAction delayedStrength;
    delayedStrength.kind = EnemyActionKind::DelayApplyStatus;
    delayedStrength.status = StatusKind::Strength;
    delayedStrength.amount = 2;

    EnemyAction finalStrike;
    finalStrike.kind = EnemyActionKind::Attack;
    finalStrike.amount = 10;
    finalStrike.hits = 1;

    EnemyIntentSpec first;
    first.name = "重击";
    first.description = "攻击 12 点。";
    first.actions = {strikeTwelve};

    EnemyIntentSpec second;
    second.name = "连击";
    second.description = "攻击 7 点 2 次。";
    second.actions = {doubleStrike};

    EnemyIntentSpec third;
    third.name = "蓄力";
    third.description = "本回合不行动；下回合获得 1 层无实体和 2 点力量。";
    third.actions = {charge};

    EnemyIntentSpec fourth;
    fourth.name = "终结打击";
    fourth.description = "攻击 10 点。本回合获得 1 层无实体和 2 点力量（实际伤害 12）。";
    fourth.actions = {delayedIntangible, delayedStrength, finalStrike};

    enemy.pattern = {first, second, third, fourth};
    return enemy;
}

// 按 id 取单机战斗和联机战斗共用的敌人定义。
inline battle::EntityDefinition getEnemyDefinitionById(const std::string& id)
{
    if (id == "brute") return getBruteDefinition();
    if (id == "wet_conch") return getWetConchDefinition();
    if (id == "big_slime") return getBigSlimeDefinition();
    if (id == "small_slime") return getSmallSlimeDefinition();
    if (id == "sewer_clam") return getSewerClamDefinition();
    if (id == "strange_bird") return getStrangeBirdDefinition();
    if (id == "biter_first") return getBiterFirstDefinition();
    if (id == "biter_second") return getBiterSecondDefinition();
    if (id == "bell_monk") return getBellMonkDefinition();
    if (id == "eerie_coral") return getEerieCoralDefinition();
    if (id == "fault_robot") return getFaultRobotDefinition();
    if (id == "boss_bear") return getFinalBossDefinition("milk_dragon");
    if (id == "boss_gojo") return getFinalBossDefinition("sukuna");

    battle::EntityDefinition fallback;
    fallback.id = id;
    fallback.name = id;
    fallback.maxHealth = 30;
    return fallback;
}
} // namespace content
