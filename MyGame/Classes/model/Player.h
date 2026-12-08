/****************************************************************************
 模块：model
 负责人：B
 文件：Player.h —— 玩家与两个可玩角色

 说明：
   Player 在 Entity 的基础上增加"能量"。两个角色的差异通过继承实现：
     Ironclad（铁甲战士）—— 回合开始时保留一半护甲（向上取整）
     Silent（静默猎手）  —— 专属机制"引爆"写在卡牌与效果里，见 CardDef 的
                            EffectKind::DetonatePoison

 角色的初始牌组、初始遗物、最大生命在 data/CharacterDef.h 里配置，
 这里只负责运行时的状态（当前血量、能量）。
****************************************************************************/

#pragma once

#include "model/Entity.h"
#include "data/CharacterDef.h"

class Player : public Entity
{
public:
    // 按 CharacterDef.kind 创建对应的子类，并设置生命与能量
    static Player* create(const CharacterDef& def);
    virtual bool init(const CharacterDef& def);

    // ---- 能量 ----
    int getEnergy() const { return _energy; }
    int getMaxEnergy() const { return _maxEnergy; }
    void gainEnergy(int amount);
    bool spendEnergy(int amount);   // 能量不足返回 false，且不扣除
    void resetEnergy();             // 回满，回合开始时调用

    // ---- 角色信息（UI、RunState 会用到）----
    const std::string& getCharacterId() const { return _characterDef.id; }
    const CharacterDef& getCharacterDef() const { return _characterDef; }

    // 回合开始：回满能量 + 默认清空护甲（铁甲战士会重写）
    virtual void onTurnStart() override;

    virtual std::string getName() const override;

protected:
    Player() = default;

    CharacterDef _characterDef;
    int _energy = 0;
    int _maxEnergy = 3;
};

// 铁甲战士：护甲保留一半
class Ironclad : public Player
{
public:
    virtual void onTurnStart() override;
};

// 静默猎手：毒系角色，机制由专属卡牌"引爆"承载
class Silent : public Player
{
public:
    virtual void onTurnStart() override;   // 目前与基类一致，预留扩展点
};
