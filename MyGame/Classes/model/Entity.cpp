/****************************************************************************
 文件：Entity.cpp
 负责人：B
 说明：伤害、护甲、状态的结算实现。

 这一份是"能直接用的"，A 的战斗核心可以立刻基于它联调。
 需要改动规则时只改这里，不要在 CardEffect / Relic 里重复写公式。
****************************************************************************/

#include "model/Entity.h"

#include <algorithm>

USING_NS_CC;

void Entity::addBlock(int amount)
{
    if (amount <= 0)
    {
        return;
    }
    _block += amount;
}

int Entity::takeDamage(int rawAmount, Entity* source)
{
    if (rawAmount <= 0)
    {
        return 0;
    }

    int damage = rawAmount;

    // 第 1 步：出手方的修正（力量 +，虚弱 ×0.75）
    if (source != nullptr)
    {
        damage = source->calculateOutgoingDamage(damage);
    }

    // 第 2 步：承伤方的修正（易伤 ×1.5）
    damage = calculateIncomingDamage(damage);

    if (damage < 0)
    {
        damage = 0;
    }

    // 第 3 步：护甲优先吸收
    const int blocked = std::min(_block, damage);
    _block -= blocked;
    const int dealt = damage - blocked;

    // 第 4 步：扣血，最低为 0
    _hp -= dealt;
    if (_hp < 0)
    {
        _hp = 0;
    }

    return dealt;
}

int Entity::loseHp(int amount)
{
    if (amount <= 0)
    {
        return 0;
    }

    const int before = _hp;
    _hp = std::max(0, _hp - amount);
    return before - _hp;
}

void Entity::heal(int amount)
{
    if (amount <= 0)
    {
        return;
    }

    _hp = std::min(_maxHp, _hp + amount);
}

void Entity::addStatus(StatusType type, int stacks)
{
    if (stacks == 0)
    {
        return;
    }

    // 已有同名状态：叠层；如果叠到 0 以下就移除
    for (ssize_t i = 0; i < _statuses.size(); ++i)
    {
        StatusEffect* effect = _statuses.at(i);
        if (effect->type() != type)
        {
            continue;
        }

        effect->addStacks(stacks);
        if (effect->getStacks() <= 0)
        {
            _statuses.erase(i);   // Vector::erase 内部 release
        }
        return;
    }

    // 没有该状态时，负数没有意义
    if (stacks < 0)
    {
        return;
    }

    StatusEffect* effect = StatusEffect::create(type, stacks);
    if (effect != nullptr)
    {
        _statuses.pushBack(effect);   // Vector::pushBack 内部 retain
    }
}

int Entity::getStatusStacks(StatusType type) const
{
    for (auto* effect : _statuses)
    {
        if (effect->type() == type)
        {
            return effect->getStacks();
        }
    }
    return 0;
}

bool Entity::hasStatus(StatusType type) const
{
    return getStatusStacks(type) > 0;
}

int Entity::calculateOutgoingDamage(int baseDamage) const
{
    int damage = baseDamage;

    // 固定顺序：力量（加法）→ 虚弱（乘法）。
    // 不能依赖状态在容器里的先后顺序，否则先挂虚弱再挂力量会算出不同结果，
    // 这和文档里"力量先加、虚弱后乘"的规则不符。
    static const StatusType order[] = { StatusType::Strength, StatusType::Weak };
    for (StatusType type : order)
    {
        for (auto* effect : _statuses)
        {
            if (effect->type() == type)
            {
                damage = effect->modifyOutgoingDamage(damage, this);
            }
        }
    }
    return damage;
}

int Entity::calculateIncomingDamage(int baseDamage) const
{
    int damage = baseDamage;

    // 目前只有易伤会影响承伤
    static const StatusType order[] = { StatusType::Vulnerable };
    for (StatusType type : order)
    {
        for (auto* effect : _statuses)
        {
            if (effect->type() == type)
            {
                damage = effect->modifyIncomingDamage(damage, this);
            }
        }
    }
    return damage;
}

int Entity::calculateBlockGained(int baseBlock) const
{
    int block = baseBlock;

    // 目前只有敏捷会影响护甲
    static const StatusType order[] = { StatusType::Dexterity };
    for (StatusType type : order)
    {
        for (auto* effect : _statuses)
        {
            if (effect->type() == type)
            {
                block = effect->modifyBlockGained(block, this);
            }
        }
    }
    return block;
}

void Entity::onTurnStart()
{
    // 默认规则：护甲不跨回合
    clearBlock();
}

void Entity::onTurnEnd()
{
    // 第 1 步：先让每个状态结算（中毒在这里扣血）
    for (ssize_t i = 0; i < _statuses.size(); ++i)
    {
        _statuses.at(i)->onTurnEnd(this);
    }

    // 第 2 步：统一递减，倒序遍历以便安全删除
    for (ssize_t i = _statuses.size() - 1; i >= 0; --i)
    {
        StatusEffect* effect = _statuses.at(i);
        if (!effect->decaysOnTurnEnd())
        {
            continue;
        }

        effect->addStacks(-1);
        if (effect->getStacks() <= 0)
        {
            _statuses.erase(i);
        }
    }
}
