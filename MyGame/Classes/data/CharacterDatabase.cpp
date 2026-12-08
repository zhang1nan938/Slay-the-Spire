/****************************************************************************
 文件：CharacterDatabase.cpp
 负责人：B
 说明：两个可玩角色的初始配置。

 初始牌组用"重复 id"表示数量，例如 5 张 strike 就写 5 次，
 这样在代码里不用再维护一个 {id, count} 结构，展开也简单。

 专属机制：
   铁甲战士 —— 回合开始保留一半护甲（Player::onTurnStart 的实现）
   静默猎手 —— 初始牌组带"毒刃"与"引爆"，靠中毒叠层打爆发
****************************************************************************/

#include "data/CharacterDatabase.h"
#include "model/Player.h"

USING_NS_CC;

const std::vector<CharacterDef>& CharacterDatabase::all()
{
    static const std::vector<CharacterDef> table = {
        {
            "ironclad", "铁甲战士",
            "攻守兼备的近战角色。回合开始时保留一半护甲，适合打消耗战。",
            CharacterKind::Ironclad,
            80,
            {
                // 初始 10 张：5 打击 / 4 防御 / 1 痛击
                "strike", "strike", "strike", "strike", "strike",
                "defend", "defend", "defend", "defend",
                "bash"
            },
            "burning_blood",
            Color3B(190, 80, 60)
        },
        {
            "silent", "静默猎手",
            "以中毒消耗敌人的敏捷角色。用毒刃叠毒，再用引爆炸出伤害。",
            CharacterKind::Silent,
            70,
            {
                // 初始 10 张：5 打击 / 3 防御 / 1 毒刃 / 1 引爆
                "strike", "strike", "strike", "strike", "strike",
                "defend", "defend", "defend",
                "poison_stab",
                "detonate"
            },
            "scholars_notes",
            Color3B(80, 150, 100)
        },
    };

    return table;
}

const CharacterDef* CharacterDatabase::find(const std::string& id)
{
    for (const CharacterDef& def : all())
    {
        if (def.id == id)
        {
            return &def;
        }
    }
    return nullptr;
}

Player* CharacterDatabase::createPlayer(const std::string& id)
{
    const CharacterDef* def = find(id);
    if (def == nullptr)
    {
        CCLOG("[CharacterDatabase] 找不到角色 id: %s", id.c_str());
        return nullptr;
    }
    return Player::create(*def);
}
