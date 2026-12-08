/****************************************************************************
 文件：Player.cpp
 负责人：B
 说明：玩家创建、能量管理与角色专属机制的回合钩子。
****************************************************************************/

#include "model/Player.h"

#include <new>

USING_NS_CC;

Player* Player::create(const CharacterDef& def)
{
    Player* player = nullptr;

    // 工厂：按角色类型造具体子类
    switch (def.kind)
    {
        case CharacterKind::Ironclad:
            player = new (std::nothrow) Ironclad();
            break;
        case CharacterKind::Silent:
            player = new (std::nothrow) Silent();
            break;
        default:
            break;
    }

    if (player != nullptr && player->init(def))
    {
        player->autorelease();
        return player;
    }

    CC_SAFE_DELETE(player);
    return nullptr;
}

bool Player::init(const CharacterDef& def)
{
    _characterDef = def;

    _maxHp = def.maxHp;
    _hp = _maxHp;
    _block = 0;

    _maxEnergy = 3;
    _energy = _maxEnergy;

    return true;
}

void Player::gainEnergy(int amount)
{
    if (amount <= 0)
    {
        return;
    }

    _energy += amount;
    if (_energy > _maxEnergy)
    {
        // 《杀戮尖塔》里能量不会超过上限（除非有遗物特殊说明）
        _energy = _maxEnergy;
    }
}

bool Player::spendEnergy(int amount)
{
    if (amount < 0 || _energy < amount)
    {
        return false;
    }

    _energy -= amount;
    return true;
}

void Player::resetEnergy()
{
    _energy = _maxEnergy;
}

void Player::onTurnStart()
{
    resetEnergy();

    // 默认规则：护甲清零。铁甲战士会覆盖这个行为
    Entity::onTurnStart();
}

std::string Player::getName() const
{
    return _characterDef.name;
}

// ---------------------------------------------------------------------------
// 铁甲战士：回合开始时保留一半护甲
// ---------------------------------------------------------------------------

void Ironclad::onTurnStart()
{
    // 先记住要保留的护甲（向上取整，避免 1 点护甲被吞掉）
    const int keepBlock = (_block + 1) / 2;

    // 走一遍基类流程：回能量 + 清空护甲
    Player::onTurnStart();

    // 再把保留的部分加回来
    addBlock(keepBlock);
}

// ---------------------------------------------------------------------------
// 静默猎手：目前没有回合开始的特效，
// 专属机制"引爆"由 EffectKind::DetonatePoison 的卡牌触发（见 CardDatabase）。
// 留这个重写函数是为了以后加"毒伤 +1"之类的被动时有地方写。
// ---------------------------------------------------------------------------

void Silent::onTurnStart()
{
    Player::onTurnStart();
}
