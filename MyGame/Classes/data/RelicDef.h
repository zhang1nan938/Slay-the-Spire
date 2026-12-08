/****************************************************************************
 模块：data
 负责人：B
 文件：RelicDef.h —— 遗物配置

 作业要求三件遗物分别覆盖三个触发时机：
   战斗开始（BattleStart）→ 燃烧之血：回复 6 点生命
   出牌时（CardPlayed）  → 手里剑：每第 3 张攻击牌 +1 力量
   回合结束（TurnEnd）   → 学者的笔记：手牌为空时抽 1 张

 value 的含义由具体遗物决定（回复量 / 计数阈值 / 抽牌数），
 在 Relic 子类里解释。
****************************************************************************/

#pragma once

#include <string>

#include "cocos2d.h"

enum class RelicTrigger
{
    BattleStart,
    CardPlayed,
    TurnEnd,
};

// 具体遗物的种类。加新遗物时这里加一项，并在 Relic::create 里加一个 case。
enum class RelicKind
{
    BurningBlood,    // 燃烧之血
    Shuriken,        // 手里剑
    ScholarsNotes,   // 学者的笔记
};

struct RelicDef
{
    std::string id;
    std::string name;
    std::string description;
    RelicKind kind = RelicKind::BurningBlood;
    RelicTrigger trigger = RelicTrigger::BattleStart;
    int value = 0;
    cocos2d::Color3B color = cocos2d::Color3B(220, 200, 120);
};
