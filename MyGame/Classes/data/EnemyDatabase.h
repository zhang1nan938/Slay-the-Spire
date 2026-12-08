/****************************************************************************
 模块：data
 负责人：B
 文件：EnemyDatabase.h —— 敌人查表与创建

 说明：
   数据在 EnemyDatabase.cpp 里，创建走 Enemy::create(def)。
   A 的战斗流程拿到的永远是 model/Enemy，不直接碰数据表。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "data/EnemyDef.h"

class Enemy;

class EnemyDatabase
{
public:
    static const std::vector<EnemyDef>& all();
    static const EnemyDef* find(const std::string& id);

    // 按 id 造一个敌人；找不到返回 nullptr。
    // 返回的对象已 autorelease。
    static Enemy* createEnemy(const std::string& id);
};
