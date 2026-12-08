/****************************************************************************
 模块：model
 负责人：B
 文件：Enemy.h —— 敌人实体与意图循环

 说明：
   敌人 = Entity + 一条意图循环（EnemyDef.pattern）。
   首领有第二条循环：血量比例低于 phaseThreshold 时切换，只切一次。

   意图的"规划"和"执行"是分开的：
     planNextIntent() 在敌人行动完之后调用，决定下一回合做什么，
                       这样玩家在自己的回合里始终能看到敌人下一步的意图；
     executeIntent()  在敌人的回合里由 Battle 调用。

 依赖：
   Battle 尚未由 A 写出，这里只用前向声明；Battle& 参数不访问成员，
   所以本文件与 Enemy.cpp 可以独立编译。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "model/Entity.h"
#include "data/EnemyDef.h"

class Battle;
class EnemyIntent;

class Enemy : public Entity
{
public:
    static Enemy* create(const EnemyDef& def);
    virtual bool init(const EnemyDef& def);

    const EnemyDef& getDef() const { return _def; }

    // 规划下一回合意图。player 用于"根据战况改变意图"的敌人
    // （例如玩家护甲很高时改成破防）。传 nullptr 也能工作。
    void planNextIntent(const Entity* player);

    EnemyIntent* getIntent() const { return _intent; }

    // 执行当前意图。A 的 Battle 在敌人回合调用。
    void executeIntent(Battle& battle);

    bool isPhaseTwo() const { return _phaseTwo; }

    virtual std::string getName() const override;

    virtual ~Enemy();

private:
    // 当前应该使用哪条循环（普通 / 第二阶段）
    const std::vector<IntentSpec>* currentPattern() const;
    // 检查并切换第二阶段
    void updatePhase();

    EnemyDef _def;
    size_t _patternIndex = 0;
    bool _phaseTwo = false;

    // 当前意图。持有引用：EnemyIntent::create 返回的是 autorelease 对象，
    // 不 retain 的话自动释放池一清就悬空。
    EnemyIntent* _intent = nullptr;
};
