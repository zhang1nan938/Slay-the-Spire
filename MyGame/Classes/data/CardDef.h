/****************************************************************************
 模块：data
 负责人：B
 文件：CardDef.h —— 卡牌的静态数据

 设计要点（也是答辩要讲的取舍）：
   一张卡不是"一个类"，而是"一条数据 + 一组效果"。
   加一张新卡 = 往 CardDatabase 里加一条 CardDef，不改任何逻辑代码。
   卡牌的类型规则（攻击牌必须选目标、能力牌不进弃牌堆）由 A 的
   Card 子类负责，这里只描述数值与效果。

 效果类型：
   EffectKind 是数据层和目标之间的契约。新增一种效果时：
     1. 这里加一个枚举值；
     2. A 在 CardEffect 工厂里加一个 case 和对应的效果类；
     3. CardDatabase 里就能用新效果配卡了。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "cocos2d.h"
#include "model/StatusEffect.h"   // StatusType

// 卡牌类型：决定出牌时的目标规则与打出后的去向
enum class CardType
{
    Attack,   // 攻击牌：必须选择敌人
    Skill,    // 技能牌：默认无目标
    Power,    // 能力牌：打出后本场不再回到牌堆
};

// 目标规则
enum class CardTarget
{
    None,
    SingleEnemy,
};

// 稀有度：奖励池按稀有度筛选
enum class CardRarity
{
    Starter,    // 初始牌组，不进奖励池
    Common,
    Uncommon,
    Rare,
};

// 单条效果的类型
enum class EffectKind
{
    Damage,             // 对目标造成伤害（数量 = amount）
    DamageAll,          // 对全体敌人造成伤害
    Block,              // 给自己加护甲
    Draw,               // 抽牌
    GainEnergy,         // 获得能量
    ApplyStatusSelf,    // 给自己施加状态
    ApplyStatusTarget,  // 给目标施加状态
    DetonatePoison,     // 引爆：造成等同目标中毒层数的伤害并清空中毒（静默猎手专属）
};

struct EffectSpec
{
    EffectKind kind = EffectKind::Damage;
    int amount = 0;                         // 伤害 / 护甲 / 抽牌数 / 能量
    StatusType status = StatusType::Strength;   // 施加状态时使用
    int statusStacks = 0;                   // 状态层数
};

struct CardDef
{
    std::string id;             // 唯一标识，如 "strike"
    std::string name;           // 显示名
    std::string description;    // 描述文本（M4 之后可做数值占位符替换）
    CardType type = CardType::Attack;
    CardTarget target = CardTarget::None;
    CardRarity rarity = CardRarity::Common;
    int cost = 1;
    bool exhaust = false;       // 打出后消耗（移出本场战斗）
    std::vector<EffectSpec> effects;
    cocos2d::Color3B frameColor = cocos2d::Color3B(120, 120, 120);  // 占位卡面主色
};
