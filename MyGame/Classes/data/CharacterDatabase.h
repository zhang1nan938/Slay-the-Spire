/****************************************************************************
 模块：data
 负责人：B
 文件：CharacterDatabase.h —— 角色查表与创建

 说明：
   选人界面（C）只需要拿到 CharacterDef 显示信息；
   RunState / Battle 需要的是运行时 Player，用 createPlayer 创建。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "data/CharacterDef.h"

class Player;

class CharacterDatabase
{
public:
    static const std::vector<CharacterDef>& all();
    static const CharacterDef* find(const std::string& id);

    // 按 id 造角色；找不到返回 nullptr，返回对象已 autorelease
    static Player* createPlayer(const std::string& id);
};
