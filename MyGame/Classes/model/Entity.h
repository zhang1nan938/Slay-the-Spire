/****************************************************************************
 模块：model（领域模型）
 负责人：B
 文件：Entity.h —— 生命 / 护甲 / 状态 的公共基类

 说明：
   Player 与 Enemy 都继承 Entity。这里只放"双方都有的东西"：
   血量、护甲、状态集合，以及由此推导出的伤害计算。

 规则（与 Docs/Architecture.md §11.4 一致）：
   1. 基础伤害先加力量，再乘虚弱（0.75），再乘易伤（1.5）；
   2. 护甲优先吸收，剩余扣血；
   3. 护甲在拥有者回合开始时清零（铁甲战士的专属机制会改写这一步）；
   4. 中毒无视护甲，由 Entity::onTurnEnd 结算。

 内存管理：
   _statuses 是 cocos2d::Vector，pushBack 会 retain、erase 会 release，
   所以 Entity 不需要手动管理 StatusEffect 的生命周期。
****************************************************************************/

#pragma once

#include <string>

#include "cocos2d.h"
#include "model/StatusEffect.h"

class Entity : public cocos2d::Ref
{
public:
    // ---- 基础查询 ----
    bool isAlive() const { return _hp > 0; }
    int getHp() const { return _hp; }
    int getMaxHp() const { return _maxHp; }
    int getBlock() const { return _block; }

    // ---- 护甲 ----
    // 只加数值，不处理敏捷；需要吃敏捷的场合走 Battle::gainBlock。
    void addBlock(int amount);
    void clearBlock() { _block = 0; }

    // ---- 生命 ----
    // 完整伤害结算：出手方修正 → 承伤方修正 → 护甲吸收 → 扣血。
    // 返回实际扣除的生命值。只允许 Battle::dealDamage 调用。
    int takeDamage(int rawAmount, Entity* source);

    // 无视护甲直接扣血（中毒用）。返回实际扣除值。
    int loseHp(int amount);

    // 治疗，不会超过最大生命
    void heal(int amount);

    // ---- 状态 ----
    // 同名状态叠层，层数归零时自动移除
    void addStatus(StatusType type, int stacks);
    int getStatusStacks(StatusType type) const;
    bool hasStatus(StatusType type) const;
    const cocos2d::Vector<StatusEffect*>& getStatuses() const { return _statuses; }

    // ---- 数值修正（把状态钩子按固定顺序串起来）----
    int calculateOutgoingDamage(int baseDamage) const;
    int calculateIncomingDamage(int baseDamage) const;
    int calculateBlockGained(int baseBlock) const;

    // ---- 回合钩子：由 Battle / TurnState 在固定时机调用 ----
    virtual void onTurnStart();   // 默认：清空护甲
    virtual void onTurnEnd();     // 默认：状态结算，然后递减层数

    virtual std::string getName() const = 0;

protected:
    Entity() = default;

    int _hp = 0;
    int _maxHp = 0;
    int _block = 0;
    cocos2d::Vector<StatusEffect*> _statuses;

public:
    virtual ~Entity() = default;
};
