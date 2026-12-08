/****************************************************************************
 文件：Enemy.cpp
 负责人：B
 说明：敌人创建、意图循环、阶段切换。

 TODO(B)：executeIntent 里的实际伤害结算要等 A 的 Battle 接口
          （getPlayer / dealDamage）落地后打开。
****************************************************************************/

#include "model/Enemy.h"
#include "model/EnemyIntent.h"

#include <new>

USING_NS_CC;

Enemy* Enemy::create(const EnemyDef& def)
{
    Enemy* enemy = new (std::nothrow) Enemy();
    if (enemy != nullptr && enemy->init(def))
    {
        enemy->autorelease();
        return enemy;
    }

    CC_SAFE_DELETE(enemy);
    return nullptr;
}

bool Enemy::init(const EnemyDef& def)
{
    _def = def;

    _maxHp = def.maxHp;
    _hp = _maxHp;
    _block = 0;

    _patternIndex = 0;
    _phaseTwo = false;

    // 进场先规划第一个意图，玩家第一回合就能看到
    planNextIntent(nullptr);

    return true;
}

Enemy::~Enemy()
{
    CC_SAFE_RELEASE_NULL(_intent);
}

std::string Enemy::getName() const
{
    return _def.name;
}

const std::vector<IntentSpec>* Enemy::currentPattern() const
{
    if (_phaseTwo && !_def.phaseTwoPattern.empty())
    {
        return &_def.phaseTwoPattern;
    }
    return &_def.pattern;
}

void Enemy::updatePhase()
{
    if (_phaseTwo)
    {
        return;
    }

    if (_def.phaseThreshold <= 0.f || _def.phaseTwoPattern.empty())
    {
        return;
    }

    if (getMaxHp() <= 0)
    {
        return;
    }

    const float ratio = static_cast<float>(getHp()) / static_cast<float>(getMaxHp());
    if (ratio <= _def.phaseThreshold)
    {
        _phaseTwo = true;
        _patternIndex = 0;   // 进入第二阶段，从头开始走新的循环
        CCLOG("[Enemy] %s 进入第二阶段", _def.name.c_str());
    }
}

void Enemy::planNextIntent(const Entity* player)
{
    (void)player;   // 普通敌人用不到；ConditionalIntent 在执行/显示时读取目标状态

    updatePhase();

    const std::vector<IntentSpec>* pattern = currentPattern();
    if (pattern == nullptr || pattern->empty())
    {
        CC_SAFE_RELEASE_NULL(_intent);
        return;
    }

    const IntentSpec& spec = (*pattern)[_patternIndex % pattern->size()];
    ++_patternIndex;

    CC_SAFE_RELEASE_NULL(_intent);
    _intent = EnemyIntent::create(spec, this);
    CC_SAFE_RETAIN(_intent);
}

void Enemy::executeIntent(Battle& battle)
{
    if (_intent == nullptr || !isAlive())
    {
        return;
    }

    // TODO(B)：Battle 提供 getPlayer() 之后，这里直接交给意图自己执行：
    //   _intent->execute(battle, *this);
    // 意图内部通过 battle.dealDamage(...) 结算，保证事件与日志统一出口。
    (void)battle;
}
