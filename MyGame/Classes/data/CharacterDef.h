/****************************************************************************
 模块：data（纯数据，无行为）
 负责人：B
 文件：CharacterDef.h —— 可玩角色的静态配置

 说明：
   一个角色的"是什么"全在这里：最大生命、初始牌组、初始遗物、主题色。
   运行时的血量与能量在 model/Player 里。
   增加第三个角色只需要：加一个 CharacterKind、加一条表项、在
   Player::create 里加一个 case（可选，若不需特殊机制可复用 Player）。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "cocos2d.h"

enum class CharacterKind
{
    Ironclad,   // 铁甲战士：护甲保留
    Silent,     // 静默猎手：毒爆
};

struct CharacterDef
{
    std::string id;             // "ironclad" / "silent"
    std::string name;           // 显示名
    std::string description;    // 角色介绍（选人界面用）
    CharacterKind kind = CharacterKind::Ironclad;
    int maxHp = 80;

    // 初始牌组：存卡牌 id，重复出现表示多张（如 5 张 "strike"）
    std::vector<std::string> startingDeck;

    std::string startingRelicId;                    // 初始遗物 id
    cocos2d::Color3B themeColor = cocos2d::Color3B(200, 200, 200);
};
