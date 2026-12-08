/****************************************************************************
 文件：CardDatabase.cpp
 负责人：B
 说明：卡牌表。

 现状：先放 8 张（3 张初始牌 + 5 张奖励牌），足够 A 联调战斗流程。
 TODO(B)：补齐到 25–30 张（15 张通用 + 每个角色 5 张专属），
          并补充稀有度分布，让 RewardPool 三选一有内容。

 加卡的写法：照抄下面任意一行，改 id / 名字 / 描述 / 数值即可。
 数值约定：描述里写的是"基础值"，不含力量、易伤等修正。
****************************************************************************/

#include "data/CardDatabase.h"

USING_NS_CC;

const std::vector<CardDef>& CardDatabase::all()
{
    // 函数内静态变量：第一次调用时构造，之后一直复用
    static const std::vector<CardDef> table = {
        // ---------------- 初始牌 ----------------
        {
            "strike", "打击", "造成 6 点伤害。",
            CardType::Attack, CardTarget::SingleEnemy, CardRarity::Starter,
            1, false,
            { EffectSpec{ EffectKind::Damage, 6 } },
            Color3B(150, 60, 60)
        },
        {
            "defend", "防御", "获得 5 点护甲。",
            CardType::Skill, CardTarget::None, CardRarity::Starter,
            1, false,
            { EffectSpec{ EffectKind::Block, 5 } },
            Color3B(60, 90, 140)
        },
        {
            "bash", "痛击", "造成 8 点伤害，施加 2 层易伤。",
            CardType::Attack, CardTarget::SingleEnemy, CardRarity::Starter,
            2, false,
            {
                EffectSpec{ EffectKind::Damage, 8 },
                EffectSpec{ EffectKind::ApplyStatusTarget, 0, StatusType::Vulnerable, 2 }
            },
            Color3B(170, 90, 50)
        },

        // ---------------- 静默猎手专属 ----------------
        {
            "poison_stab", "毒刃", "造成 4 点伤害，施加 3 层中毒。",
            CardType::Attack, CardTarget::SingleEnemy, CardRarity::Starter,
            1, false,
            {
                EffectSpec{ EffectKind::Damage, 4 },
                EffectSpec{ EffectKind::ApplyStatusTarget, 0, StatusType::Poison, 3 }
            },
            Color3B(90, 140, 80)
        },
        {
            "detonate", "引爆", "消耗目标所有中毒层数，造成等量伤害。",
            CardType::Skill, CardTarget::SingleEnemy, CardRarity::Starter,
            1, false,
            { EffectSpec{ EffectKind::DetonatePoison, 0 } },
            Color3B(70, 120, 70)
        },

        // ---------------- 通用奖励牌 ----------------
        {
            "iron_wave", "铁斩波", "造成 5 点伤害，获得 5 点护甲。",
            CardType::Attack, CardTarget::SingleEnemy, CardRarity::Common,
            1, false,
            {
                EffectSpec{ EffectKind::Damage, 5 },
                EffectSpec{ EffectKind::Block, 5 }
            },
            Color3B(140, 80, 60)
        },
        {
            "cleave", "顺劈斩", "对所有敌人造成 8 点伤害。",
            CardType::Attack, CardTarget::None, CardRarity::Common,
            1, false,
            { EffectSpec{ EffectKind::DamageAll, 8 } },
            Color3B(160, 70, 60)
        },
        {
            "shrug_it_off", "无视痛苦", "获得 8 点护甲，抽 1 张牌。",
            CardType::Skill, CardTarget::None, CardRarity::Common,
            1, false,
            {
                EffectSpec{ EffectKind::Block, 8 },
                EffectSpec{ EffectKind::Draw, 1 }
            },
            Color3B(60, 100, 130)
        },

        // TODO(B)：继续加卡，建议补齐到 25–30 张
    };

    return table;
}

const CardDef* CardDatabase::find(const std::string& id)
{
    const std::vector<CardDef>& table = all();
    for (const CardDef& def : table)
    {
        if (def.id == id)
        {
            return &def;
        }
    }
    return nullptr;
}

std::vector<const CardDef*> CardDatabase::findMany(const std::vector<std::string>& ids)
{
    std::vector<const CardDef*> result;
    result.reserve(ids.size());

    for (const std::string& id : ids)
    {
        const CardDef* def = find(id);
        if (def == nullptr)
        {
            // 数据表写错 id 是很常见的错误，这里明确报出来
            CCLOG("[CardDatabase] 找不到卡牌 id: %s", id.c_str());
            continue;
        }
        result.push_back(def);
    }
    return result;
}
