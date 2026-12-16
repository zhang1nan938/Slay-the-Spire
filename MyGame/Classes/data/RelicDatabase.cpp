/****************************************************************************
 文件：RelicDatabase.cpp
 负责人：B
 说明：三件遗物的数据，正好覆盖三个触发时机。

 value 的含义：
   燃烧之血 —— 回复生命值
   手里剑   —— 每几张攻击牌触发一次（3 表示每 3 张）
   学者的笔记 —— 抽牌数
****************************************************************************/

#include "data/RelicDatabase.h"
#include "model/Relic.h"

USING_NS_CC;

const std::vector<RelicDef>& RelicDatabase::all()
{
    static const std::vector<RelicDef> table = {
        {
            "burning_blood", "燃烧之血",
            "战斗开始时，回复 6 点生命。",
            RelicKind::BurningBlood, RelicTrigger::BattleStart, 6,
            Color3B(190, 70, 60)
        },
        {
            "shuriken", "手里剑",
            "每打出 3 张攻击牌，获得 1 点力量。",
            RelicKind::Shuriken, RelicTrigger::CardPlayed, 3,
            Color3B(170, 170, 190)
        },
        {
            "scholars_notes", "学者的笔记",
            "回合结束时若手牌为空，抽 1 张牌。",
            RelicKind::ScholarsNotes, RelicTrigger::TurnEnd, 1,
            Color3B(200, 180, 120)
        },
    };

    return table;
}

const RelicDef* RelicDatabase::find(const std::string& id)
{
    for (const RelicDef& def : all())
    {
        if (def.id == id)
        {
            return &def;
        }
    }
    return nullptr;
}

Relic* RelicDatabase::createRelic(const std::string& id)
{
    const RelicDef* def = find(id);
    if (def == nullptr)
    {
        CCLOG("[RelicDatabase] 找不到遗物 id: %s", id.c_str());
        return nullptr;
    }
    return Relic::create(*def);
}
