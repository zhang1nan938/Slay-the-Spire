/****************************************************************************
 模块：model（领域模型）
 负责人：B —— 角色 / 敌人 / 遗物 / 状态
 文件：StatusEffect.h —— 状态（buff / debuff）抽象与五种具体状态

 设计说明：
   状态不是"名字 + 数字"的简单记录，它会改变伤害与护甲的计算，
   并在回合末触发（中毒）。所以做成策略对象：Entity 遍历状态，
   把数值交给每个状态依次修正。

   五种状态：
     力量 Strength   —— 造成伤害 + 层数（永久）
     敏捷 Dexterity  —— 获得护甲 + 层数（永久）
     易伤 Vulnerable —— 受到伤害 ×1.5（回合末 -1 层）
     虚弱 Weak       —— 造成伤害 ×0.75（回合末 -1 层）
     中毒 Poison     —— 回合末失去等同层数的生命，然后 -1 层

 注意：
   - 具体状态类只负责"单条修正"，多个状态的叠加顺序由 Entity 统一控制
     （见 Entity::calculateOutgoingDamage 里写死的顺序）。
   - 本文件不 include Entity.h，只在函数参数里用 Entity 的前向声明，
     避免和 Entity.h 形成头文件循环依赖。
****************************************************************************/

#pragma once

#include "cocos2d.h"

class Entity;

// 状态的类型标签。UI 用它上色，Entity 用它查层数，工厂用它造对象。
enum class StatusType
{
    Strength,    // 力量
    Dexterity,   // 敏捷
    Vulnerable,  // 易伤
    Weak,        // 虚弱
    Poison,      // 中毒
};

class StatusEffect : public cocos2d::Ref
{
public:
    // 工厂：按类型创建具体状态，并设置初始层数。
    // 返回的对象已经 autorelease，和 create() 语义一致。
    static StatusEffect* create(StatusType type, int stacks);

    // 状态的中文名（"力量""中毒"），BuffIntent 的描述也会用到
    static const char* nameOf(StatusType type);

    virtual StatusType type() const = 0;
    virtual const char* name() const = 0;
    virtual bool isDebuff() const = 0;

    // ---- 数值修正钩子：默认原样返回，子类按需覆盖 ----
    virtual int modifyOutgoingDamage(int damage, const Entity* owner) const
    {
        (void)owner;
        return damage;
    }

    virtual int modifyIncomingDamage(int damage, const Entity* owner) const
    {
        (void)owner;
        return damage;
    }

    virtual int modifyBlockGained(int block, const Entity* owner) const
    {
        (void)owner;
        return block;
    }

    // ---- 回合末钩子：中毒在这里扣血 ----
    virtual void onTurnEnd(Entity* owner) { (void)owner; }

    // 回合末是否 -1 层。力量/敏捷永久，返回 false
    virtual bool decaysOnTurnEnd() const { return true; }

    int getStacks() const { return _stacks; }
    void setStacks(int value);
    void addStacks(int delta);

protected:
    int _stacks = 0;
};

// ---------------------------------------------------------------------------
// 具体状态
// 实现都放在 StatusEffect.cpp，这里只声明行为差异
// ---------------------------------------------------------------------------

class StrengthEffect : public StatusEffect
{
public:
    virtual StatusType type() const override { return StatusType::Strength; }
    virtual const char* name() const override { return "力量"; }
    virtual bool isDebuff() const override { return false; }
    virtual int modifyOutgoingDamage(int damage, const Entity* owner) const override;
    virtual bool decaysOnTurnEnd() const override { return false; }
};

class DexterityEffect : public StatusEffect
{
public:
    virtual StatusType type() const override { return StatusType::Dexterity; }
    virtual const char* name() const override { return "敏捷"; }
    virtual bool isDebuff() const override { return false; }
    virtual int modifyBlockGained(int block, const Entity* owner) const override;
    virtual bool decaysOnTurnEnd() const override { return false; }
};

class VulnerableEffect : public StatusEffect
{
public:
    virtual StatusType type() const override { return StatusType::Vulnerable; }
    virtual const char* name() const override { return "易伤"; }
    virtual bool isDebuff() const override { return true; }
    virtual int modifyIncomingDamage(int damage, const Entity* owner) const override;
};

class WeakEffect : public StatusEffect
{
public:
    virtual StatusType type() const override { return StatusType::Weak; }
    virtual const char* name() const override { return "虚弱"; }
    virtual bool isDebuff() const override { return true; }
    virtual int modifyOutgoingDamage(int damage, const Entity* owner) const override;
};

class PoisonEffect : public StatusEffect
{
public:
    virtual StatusType type() const override { return StatusType::Poison; }
    virtual const char* name() const override { return "中毒"; }
    virtual bool isDebuff() const override { return true; }
    // 回合末：失去等同层数的生命（无视护甲），之后由 Entity 统一 -1 层
    virtual void onTurnEnd(Entity* owner) override;
};
