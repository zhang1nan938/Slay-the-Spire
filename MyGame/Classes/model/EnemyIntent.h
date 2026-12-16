/****************************************************************************
 模块：model
 负责人：B
 文件：EnemyIntent.h —— 敌人意图（策略模式）

 说明：
   把"敌人下一步做什么"做成对象，好处是：
     - UI 只要调 describe(target) 就能显示"攻击 11"或"力量 +3"，
       不需要知道具体是哪种意图；
     - 加新意图（比如"攻击并中毒"）只加一个子类 + 工厂里一个 case；
     - ConditionalIntent 可以读取目标当前状态，实现"随战况改变意图"。

   describe 的参数是"承受方"（通常是玩家）。攻击意图需要它才能把
   易伤算进预览值 —— 否则 UI 显示 11，实际打出 16，玩家会觉得是 bug。
****************************************************************************/

#pragma once

#include <string>

#include "cocos2d.h"
#include "data/EnemyDef.h"

class Battle;
class Enemy;
class Entity;

class EnemyIntent : public cocos2d::Ref
{
public:
    // 工厂：按 IntentSpec.kind 造具体意图。self 用于计算力量/虚弱修正。
    static EnemyIntent* create(const IntentSpec& spec, const Entity* self);

    virtual IntentKind kind() const = 0;

    // 给 UI 的文本，如 "攻击 11"、"防御 5"、"力量 +3"
    virtual std::string describe(const Entity* target) const = 0;

    // 伤害预览（非攻击意图返回 0），UI 也可以用它决定要不要标红
    virtual int previewDamage(const Entity* target) const
    {
        (void)target;
        return 0;
    }

    // 实际执行。由 Enemy::executeIntent 调用，内部走 Battle::dealDamage。
    virtual void execute(Battle& battle, Enemy& self) = 0;
};

// 攻击：单段或多段
class AttackIntent : public EnemyIntent
{
public:
    AttackIntent(int damage, int hits, const Entity* self)
        : _damage(damage), _hits(hits > 0 ? hits : 1), _self(self) {}

    virtual IntentKind kind() const override { return IntentKind::Attack; }
    virtual std::string describe(const Entity* target) const override;
    virtual int previewDamage(const Entity* target) const override;
    virtual void execute(Battle& battle, Enemy& self) override;

private:
    int _damage;
    int _hits;
    const Entity* _self;   // 非拥有，用于力量/虚弱修正
};

// 防御：给自己加护甲
class DefendIntent : public EnemyIntent
{
public:
    DefendIntent(int block, const Entity* self)
        : _block(block), _self(self) {}

    virtual IntentKind kind() const override { return IntentKind::Defend; }
    virtual std::string describe(const Entity* target) const override;
    virtual void execute(Battle& battle, Enemy& self) override;

private:
    int _block;
    const Entity* _self;
};

// 增益：给自己施加状态（目前用于"力量 +N"）
class BuffIntent : public EnemyIntent
{
public:
    BuffIntent(StatusType status, int stacks)
        : _status(status), _stacks(stacks) {}

    virtual IntentKind kind() const override { return IntentKind::Buff; }
    virtual std::string describe(const Entity* target) const override;
    virtual void execute(Battle& battle, Enemy& self) override;

private:
    StatusType _status;
    int _stacks;
};

// 条件意图：目标护甲达到阈值就改用更高的伤害（"破防"）
class ConditionalIntent : public EnemyIntent
{
public:
    ConditionalIntent(int blockThreshold, int baseDamage, int altDamage, int hits, const Entity* self)
        : _threshold(blockThreshold)
        , _baseDamage(baseDamage)
        , _altDamage(altDamage)
        , _hits(hits > 0 ? hits : 1)
        , _self(self) {}

    virtual IntentKind kind() const override { return IntentKind::Conditional; }
    virtual std::string describe(const Entity* target) const override;
    virtual int previewDamage(const Entity* target) const override;
    virtual void execute(Battle& battle, Enemy& self) override;

private:
    bool targetIsGuarded(const Entity* target) const;

    int _threshold;
    int _baseDamage;
    int _altDamage;
    int _hits;
    const Entity* _self;
};
