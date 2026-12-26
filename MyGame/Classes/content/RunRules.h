#pragma once

namespace content {

// 休息处“休息”：回复最大生命值的 30%（向下取整）。
inline int restHealAmount(int maxHealth)
{
    if (maxHealth <= 0) return 0;
    return maxHealth * 30 / 100;
}

// 休息处“休息”后的生命值，不超过最大生命。
inline int healthAfterRest(int health, int maxHealth)
{
    const int healed = health + restHealAmount(maxHealth);
    return healed > maxHealth ? maxHealth : healed;
}

// 说明：
// - 休息处“锻造”用 CardDatabase.h 的 content::isCardUpgradable() 过滤可升级牌；
// - 宝箱随机遗物池用 RelicDefinition.h 的 content::getObtainableRelics()。

} // namespace content
