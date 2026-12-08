/****************************************************************************
 文件：EnemyDatabase.cpp
 负责人：B
 说明：2 个普通敌人 + 1 个首领的数据。

 首领"六火守卫"有第二阶段：血量降到 50% 以下切换循环。
 邪教徒的意图会随玩家护甲变化（Conditional）：玩家护甲 >= 10 时破防。

 TODO(B)：加入第二个首领或精英敌人；给意图加复合效果（攻击 + 护甲）。
****************************************************************************/

#include "data/EnemyDatabase.h"
#include "model/Enemy.h"

USING_NS_CC;

namespace
{
    // 构造意图的小工具，避免在表里写一长串位置参数
    IntentSpec makeAttack(int damage, int hits = 1)
    {
        IntentSpec spec;
        spec.kind = IntentKind::Attack;
        spec.amount = damage;
        spec.hits = hits;
        return spec;
    }

    IntentSpec makeDefend(int block)
    {
        IntentSpec spec;
        spec.kind = IntentKind::Defend;
        spec.amount = block;
        return spec;
    }

    IntentSpec makeBuff(StatusType status, int stacks)
    {
        IntentSpec spec;
        spec.kind = IntentKind::Buff;
        spec.status = status;
        spec.statusStacks = stacks;
        return spec;
    }

    // 目标护甲 >= threshold 时改用 altDamage
    IntentSpec makeConditional(int threshold, int baseDamage, int altDamage)
    {
        IntentSpec spec;
        spec.kind = IntentKind::Conditional;
        spec.amount = baseDamage;
        spec.conditionBlock = threshold;
        spec.conditionAmount = altDamage;
        return spec;
    }
}

const std::vector<EnemyDef>& EnemyDatabase::all()
{
    static const std::vector<EnemyDef> table = {
        // ---------------- 普通敌人 ----------------
        {
            "jaw_worm", "颚虫", 42,
            {
                makeAttack(11),     // 猛咬
                makeAttack(7),      // 拍击
                makeBuff(StatusType::Strength, 3)   // 蓄力
            },
            0.f, {}, Color3B(150, 110, 90)
        },
        {
            "cultist", "邪教徒", 48,
            {
                makeBuff(StatusType::Strength, 3),      // 仪式
                makeAttack(6),                          // 猛击
                makeConditional(10, 6, 9)               // 玩家护甲 >= 10 → 破防 9
            },
            0.f, {}, Color3B(120, 90, 140)
        },

        // ---------------- 首领 ----------------
        {
            "hexaghost", "六火守卫", 140,
            {
                makeAttack(8),
                makeDefend(12)
            },
            0.5f,                                       // 50% 血以下进入第二阶段
            {
                makeAttack(6, 3),                       // 三段连击
                makeAttack(12)                          // 重击
            },
            Color3B(200, 120, 60)
        },
    };

    return table;
}

const EnemyDef* EnemyDatabase::find(const std::string& id)
{
    for (const EnemyDef& def : all())
    {
        if (def.id == id)
        {
            return &def;
        }
    }
    return nullptr;
}

Enemy* EnemyDatabase::createEnemy(const std::string& id)
{
    const EnemyDef* def = find(id);
    if (def == nullptr)
    {
        CCLOG("[EnemyDatabase] 找不到敌人 id: %s", id.c_str());
        return nullptr;
    }
    return Enemy::create(*def);
}
