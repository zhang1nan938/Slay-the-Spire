/****************************************************************************
 文件：RewardPool.cpp
 负责人：B
 说明：奖励抽取实现。

 实现很直接：筛选候选 → 洗牌 → 取前 count 张。
 目前不排除"已经拥有的卡"，因为《杀戮尖塔》允许重复拿同名卡。
****************************************************************************/

#include "data/RewardPool.h"
#include "data/CardDatabase.h"

#include <algorithm>

USING_NS_CC;

std::vector<const CardDef*> RewardPool::roll(int count, std::mt19937& rng)
{
    return rollByRarity(count, CardRarity::Common, rng);
}

std::vector<const CardDef*> RewardPool::rollByRarity(int count, CardRarity minRarity, std::mt19937& rng)
{
    std::vector<const CardDef*> candidates;

    // 稀有度枚举按 Starter < Common < Uncommon < Rare 排列，
    // 直接比较即可筛出"不低于 minRarity"的卡
    for (const CardDef& def : CardDatabase::all())
    {
        if (def.rarity == CardRarity::Starter)
        {
            continue;
        }
        if (static_cast<int>(def.rarity) < static_cast<int>(minRarity))
        {
            continue;
        }
        candidates.push_back(&def);
    }

    std::shuffle(candidates.begin(), candidates.end(), rng);

    if (count < 0)
    {
        count = 0;
    }
    if (static_cast<size_t>(count) < candidates.size())
    {
        candidates.resize(static_cast<size_t>(count));
    }

    return candidates;
}
