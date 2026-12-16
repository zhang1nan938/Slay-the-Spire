/****************************************************************************
 文件：Relic.cpp
 负责人：B
 说明：遗物工厂与三件遗物的触发逻辑。

 已实现：燃烧之血（只依赖 Player::heal）。
 TODO(B)：手里剑需要判断卡牌类型（依赖 A 的 Card::getDef），
          学者的笔记需要读手牌（依赖 A 的 Battle::getHand），
          这两件等接口落地后再补完。
****************************************************************************/

#include "model/Relic.h"
#include "model/Player.h"
#include "model/Entity.h"

#include <new>

USING_NS_CC;

Relic* Relic::create(const RelicDef& def)
{
    Relic* relic = nullptr;

    switch (def.kind)
    {
        case RelicKind::BurningBlood:
            relic = new (std::nothrow) BurningBloodRelic();
            break;
        case RelicKind::Shuriken:
            relic = new (std::nothrow) ShurikenRelic();
            break;
        case RelicKind::ScholarsNotes:
            relic = new (std::nothrow) ScholarsNotesRelic();
            break;
        default:
            break;
    }

    if (relic != nullptr && relic->init(def))
    {
        relic->autorelease();
        return relic;
    }

    CC_SAFE_DELETE(relic);
    return nullptr;
}

bool Relic::init(const RelicDef& def)
{
    _def = def;
    return true;
}

// ---------------------------------------------------------------------------
// 燃烧之血：战斗开始回复 6 点生命
// ---------------------------------------------------------------------------

void BurningBloodRelic::onBattleStart(Battle& battle, Player& owner)
{
    (void)battle;      // 只改玩家自己的数据，不需要经由 Battle

    if (_def.value > 0)
    {
        owner.heal(_def.value);
        CCLOG("[Relic] 燃烧之血：回复 %d 点生命", _def.value);
    }
}

// ---------------------------------------------------------------------------
// 手里剑：每第 3 张攻击牌 +1 力量
// ---------------------------------------------------------------------------

void ShurikenRelic::onBattleStart(Battle& battle, Player& owner)
{
    (void)battle;
    (void)owner;
    _attackCount = 0;
}

void ShurikenRelic::onCardPlayed(Battle& battle, Player& owner, Card* card)
{
    // TODO(B)：等 A 的 Card::getDef() 可用后实现：
    //   if (card == nullptr || card->getDef().type != CardType::Attack) { return; }
    //   ++_attackCount;
    //   if (_attackCount % _def.value == 0)
    //   {
    //       battle.applyStatus(&owner, StatusType::Strength, 1);
    //   }
    // 注意 value 为 0 时要防除零。
    (void)battle;
    (void)owner;
    (void)card;
}

// ---------------------------------------------------------------------------
// 学者的笔记：回合结束手牌为空时抽 1 张
// ---------------------------------------------------------------------------

void ScholarsNotesRelic::onTurnEnd(Battle& battle, Player& owner)
{
    // TODO(B)：等 A 的 Battle 提供手牌查询后实现：
    //   if (battle.getHand().empty()) { battle.drawCards(_def.value); }
    // 注意：抽牌本身可能触发别的遗物，所以要保证 Battle::drawCards
    //       不会重入到回合结束的遗物钩子（Battle 里用 _isResolving 标志防重入）。
    (void)battle;
    (void)owner;
}
