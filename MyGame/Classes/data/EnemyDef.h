/****************************************************************************
 模块：data
 负责人：B
 文件：EnemyDef.h —— 敌人在数据层能表达的全部内容

 说明：
   敌人 = 血量 + 一条意图循环。首领额外配一条"第二阶段"循环，
   血量比例低于 phaseThreshold 时切换（例如 50%）。

   IntentSpec 目前只支持"一个意图一个效果"。像"攻击 7 并获得 5 护甲"
   这种复合意图，后续可以给 IntentSpec 加 effects 列表，或者新增
   IntentKind::AttackAndBlock。骨架阶段先保持简单。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "cocos2d.h"
#include "model/StatusEffect.h"   // StatusType

enum class IntentKind
{
    Attack,       // 攻击
    Defend,       // 加护甲
    Buff,         // 给自身施加增益（力量等）
    Conditional,  // 根据目标状态改变：见 conditionBlock / conditionAmount
};

struct IntentSpec
{
    IntentKind kind = IntentKind::Attack;

    int amount = 0;             // Attack：单次伤害；Defend：护甲值
    int hits = 1;               // Attack：攻击段数，1 表示单段

    StatusType status = StatusType::Strength;   // Buff：施加的状态
    int statusStacks = 0;                        // Buff：层数

    // ---- 仅 IntentKind::Conditional 使用 ----
    // 目标护甲 >= conditionBlock 时，改用 conditionAmount 点伤害（"破防"）
    int conditionBlock = 0;
    int conditionAmount = 0;
};

struct EnemyDef
{
    std::string id;
    std::string name;
    int maxHp = 40;

    std::vector<IntentSpec> pattern;    // 循环执行

    // 第二阶段：phaseThreshold > 0 时生效，血量比例 <= 阈值就切过去
    float phaseThreshold = 0.f;
    std::vector<IntentSpec> phaseTwoPattern;

    cocos2d::Color3B bodyColor = cocos2d::Color3B(150, 150, 150);
};
