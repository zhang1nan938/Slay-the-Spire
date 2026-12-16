/****************************************************************************
 模块：data
 负责人：B
 文件：RewardPool.h —— 战后奖励卡池

 说明：
   奖励随机数由外部传入 std::mt19937，而不是在内部自己造一个引擎。
   这样"同一个种子可复现"这件事只有一处来源（A 的 Battle / RunState 持有种子），
   答辩演示时可以用固定种子复现同一组奖励。

 注意：初始牌（CardRarity::Starter）不进奖励池。
****************************************************************************/

#pragma once

#include <random>
#include <vector>

#include "data/CardDef.h"

class RewardPool
{
public:
    // 普通战斗奖励：从 Common 及以上随机抽 count 张（去重）
    static std::vector<const CardDef*> roll(int count, std::mt19937& rng);

    // 按最低稀有度抽卡：精英/宝箱可以传 Uncommon 或 Rare
    static std::vector<const CardDef*> rollByRarity(int count, CardRarity minRarity, std::mt19937& rng);
};
