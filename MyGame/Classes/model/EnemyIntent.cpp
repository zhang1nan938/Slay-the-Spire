/****************************************************************************
 文件：EnemyIntent.cpp
 负责人：B
 说明：意图的工厂、描述文本与伤害预览。

 已实现：describe / previewDamage / 条件判断。
 TODO(B)：execute 系列需要 A 的 Battle 接口（getPlayer / dealDamage），
          四个子类的 execute 目前是空的，等接口落地后统一打开。
****************************************************************************/

#include "model/EnemyIntent.h"
#include "model/Entity.h"

#include <new>

USING_NS_CC;

EnemyIntent* EnemyIntent::create(const IntentSpec& spec, const Entity* self)
{
    EnemyIntent* intent = nullptr;

    switch (spec.kind)
    {
        case IntentKind::Attack:
            intent = new (std::nothrow) AttackIntent(spec.amount, spec.hits, self);
            break;
        case IntentKind::Defend:
            intent = new (std::nothrow) DefendIntent(spec.amount, self);
            break;
        case IntentKind::Buff:
            intent = new (std::nothrow) BuffIntent(spec.status, spec.statusStacks);
            break;
        case IntentKind::Conditional:
            intent = new (std::nothrow) ConditionalIntent(
                spec.conditionBlock, spec.amount, spec.conditionAmount, spec.hits, self);
            break;
        default:
            break;
    }

    if (intent != nullptr)
    {
        intent->autorelease();
    }
    return intent;
}

// ---------------------------------------------------------------------------
// 攻击意图
// ---------------------------------------------------------------------------

int AttackIntent::previewDamage(const Entity* target) const
{
    // 先算出手方的力量/虚弱，再算承伤方的易伤
    int damage = (_self != nullptr) ? _self->calculateOutgoingDamage(_damage) : _damage;
    if (target != nullptr)
    {
        damage = target->calculateIncomingDamage(damage);
    }
    return damage;
}

std::string AttackIntent::describe(const Entity* target) const
{
    const int damage = previewDamage(target);
    if (_hits > 1)
    {
        return StringUtils::format("攻击 %d×%d", damage, _hits);
    }
    return StringUtils::format("攻击 %d", damage);
}

void AttackIntent::execute(Battle& battle, Enemy& self)
{
    // TODO(B)：等 A 的 Battle 落地后实现，参考写法：
    //   Player* player = battle.getPlayer();
    //   if (player == nullptr) { return; }
    //   for (int i = 0; i < _hits && player->isAlive(); ++i)
    //   {
    //       battle.dealDamage(&self, player, _damage);
    //   }
    // 注意：这里传基础伤害，力量/虚弱由 Entity::takeDamage 内部结算，
    //       不要在这里重复乘一次。
    (void)battle;
    (void)self;
}

// ---------------------------------------------------------------------------
// 防御意图
// ---------------------------------------------------------------------------

std::string DefendIntent::describe(const Entity* target) const
{
    (void)target;
    const int block = (_self != nullptr) ? _self->calculateBlockGained(_block) : _block;
    return StringUtils::format("防御 %d", block);
}

void DefendIntent::execute(Battle& battle, Enemy& self)
{
    // TODO(B)：battle.gainBlock(&self, _block);  —— 由 Battle 统一处理敏捷与事件
    (void)battle;
    (void)self;
}

// ---------------------------------------------------------------------------
// 增益意图
// ---------------------------------------------------------------------------

std::string BuffIntent::describe(const Entity* target) const
{
    (void)target;
    return StringUtils::format("%s +%d", StatusEffect::nameOf(_status), _stacks);
}

void BuffIntent::execute(Battle& battle, Enemy& self)
{
    // TODO(B)：battle.applyStatus(&self, _status, _stacks);
    (void)battle;
    (void)self;
}

// ---------------------------------------------------------------------------
// 条件意图
// ---------------------------------------------------------------------------

bool ConditionalIntent::targetIsGuarded(const Entity* target) const
{
    return target != nullptr && target->getBlock() >= _threshold;
}

int ConditionalIntent::previewDamage(const Entity* target) const
{
    const int base = targetIsGuarded(target) ? _altDamage : _baseDamage;
    int damage = (_self != nullptr) ? _self->calculateOutgoingDamage(base) : base;
    if (target != nullptr)
    {
        damage = target->calculateIncomingDamage(damage);
    }
    return damage;
}

std::string ConditionalIntent::describe(const Entity* target) const
{
    const int damage = previewDamage(target);
    if (targetIsGuarded(target))
    {
        // 玩家护甲很高时，敌人改成"破防"，界面要在执行前就显示出来
        return StringUtils::format("破防 %d", damage);
    }
    return StringUtils::format("攻击 %d", damage);
}

void ConditionalIntent::execute(Battle& battle, Enemy& self)
{
    // TODO(B)：与 AttackIntent 相同，按段数调用 battle.dealDamage。
    // 具体伤害值（_baseDamage / _altDamage）同样传基础值即可。
    (void)battle;
    (void)self;
}
