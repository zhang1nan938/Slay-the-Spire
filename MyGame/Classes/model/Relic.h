/****************************************************************************
 模块：model
 负责人：B
 文件：Relic.h —— 遗物抽象与三件具体遗物

 说明：
   作业要求三件遗物分别覆盖三个触发时机，所以基类只有三个钩子：
     onBattleStart —— 战斗开始时（Battle::start 里，抽初始手牌之前）
     onCardPlayed  —— 每张牌结算前
     onTurnEnd     —— 回合结束时

   结算顺序约定（写进文档的要求）：
     同一时机先按"装备顺序"触发所有遗物，再执行卡牌自身效果，
     最后结算状态效果。这条由 A 的 Battle 保证，遗物本身不互相调用。

   Ownership：
     Relic 的持有者是 Player（或 RunState），Battle 只按顺序调用钩子，
     不负责释放。这里不需要 retain 任何东西。
****************************************************************************/

#pragma once

#include "cocos2d.h"
#include "data/RelicDef.h"

class Battle;
class Player;
class Card;

class Relic : public cocos2d::Ref
{
public:
    // 工厂：按 RelicDef.kind 造具体遗物
    static Relic* create(const RelicDef& def);
    virtual bool init(const RelicDef& def);

    const RelicDef& getDef() const { return _def; }

    // ---- 三个触发时机，默认什么都不做 ----
    virtual void onBattleStart(Battle& battle, Player& owner) { (void)battle; (void)owner; }
    virtual void onCardPlayed(Battle& battle, Player& owner, Card* card) { (void)battle; (void)owner; (void)card; }
    virtual void onTurnEnd(Battle& battle, Player& owner) { (void)battle; (void)owner; }

protected:
    RelicDef _def;
};

// 燃烧之血：战斗开始时回复 value 点生命
class BurningBloodRelic : public Relic
{
public:
    virtual void onBattleStart(Battle& battle, Player& owner) override;
};

// 手里剑：每打出第 value 张攻击牌，获得 1 点力量
class ShurikenRelic : public Relic
{
public:
    // 战斗开始时把计数清零（同一件遗物可能跨多场战斗复用）
    virtual void onBattleStart(Battle& battle, Player& owner) override;
    virtual void onCardPlayed(Battle& battle, Player& owner, Card* card) override;

private:
    int _attackCount = 0;
};

// 学者的笔记：回合结束时若手牌为空，抽 value 张
class ScholarsNotesRelic : public Relic
{
public:
    virtual void onTurnEnd(Battle& battle, Player& owner) override;
};
