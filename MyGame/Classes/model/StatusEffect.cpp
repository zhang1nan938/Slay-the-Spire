/****************************************************************************
 文件：StatusEffect.cpp
 负责人：B
 说明：状态的工厂与各状态的数值修正。

 数值全部用整数运算，避免浮点误差：
   易伤 ×1.5  → (damage * 3) / 2
   虚弱 ×0.75 → (damage * 3) / 4
 正数除法本身就是向下取整，和《杀戮尖塔》的取整方式一致。
****************************************************************************/

#include "model/StatusEffect.h"
#include "model/Entity.h"

#include <new>

USING_NS_CC;

StatusEffect* StatusEffect::create(StatusType type, int stacks)
{
    StatusEffect* effect = nullptr;

    // 用 switch 而不是反射：新增状态时在这里加一个 case，
    // 漏加会被编译器提示 enum 未覆盖（如果开启了 -Wswitch）。
    switch (type)
    {
        case StatusType::Strength:
            effect = new (std::nothrow) StrengthEffect();
            break;
        case StatusType::Dexterity:
            effect = new (std::nothrow) DexterityEffect();
            break;
        case StatusType::Vulnerable:
            effect = new (std::nothrow) VulnerableEffect();
            break;
        case StatusType::Weak:
            effect = new (std::nothrow) WeakEffect();
            break;
        case StatusType::Poison:
            effect = new (std::nothrow) PoisonEffect();
            break;
        default:
            break;
    }

    if (effect != nullptr)
    {
        effect->setStacks(stacks);
        effect->autorelease();   // 统一交给自动释放池，调用方无需 release
    }
    return effect;
}

const char* StatusEffect::nameOf(StatusType type)
{
    switch (type)
    {
        case StatusType::Strength:   return "力量";
        case StatusType::Dexterity:  return "敏捷";
        case StatusType::Vulnerable: return "易伤";
        case StatusType::Weak:       return "虚弱";
        case StatusType::Poison:     return "中毒";
        default:                     return "未知";
    }
}

void StatusEffect::setStacks(int value)
{
    // 层数不允许为负；为 0 时由 Entity 负责把状态移除
    _stacks = value < 0 ? 0 : value;
}

void StatusEffect::addStacks(int delta)
{
    setStacks(_stacks + delta);
}

// ---------------------------------------------------------------------------
// 具体状态的数值修正
// ---------------------------------------------------------------------------

int StrengthEffect::modifyOutgoingDamage(int damage, const Entity* owner) const
{
    (void)owner;                // 力量只看自己，不需要 owner
    return damage + _stacks;    // 加法，先于虚弱结算
}

int DexterityEffect::modifyBlockGained(int block, const Entity* owner) const
{
    (void)owner;
    return block + _stacks;
}

int VulnerableEffect::modifyIncomingDamage(int damage, const Entity* owner) const
{
    (void)owner;
    return (damage * 3) / 2;    // floor(damage * 1.5)
}

int WeakEffect::modifyOutgoingDamage(int damage, const Entity* owner) const
{
    (void)owner;
    return (damage * 3) / 4;    // floor(damage * 0.75)
}

void PoisonEffect::onTurnEnd(Entity* owner)
{
    if (owner == nullptr || _stacks <= 0)
    {
        return;
    }

    // TODO(B): 现在直接扣血，绕过了护甲（符合规则）。
    // 等 A 的 Battle 提供"无视护甲伤害"的结算入口后，改为：
    //   battle.dealDamage(/*source*/ nullptr, owner, _stacks, /*ignoreBlock*/ true);
    // 这样可以发出事件、写战斗日志，UI 也能播中毒动画。
    owner->loseHp(_stacks);
}
