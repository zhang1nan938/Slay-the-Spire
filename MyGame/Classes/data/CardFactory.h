/****************************************************************************
 模块：data
 负责人：B（数据侧） / A（Card 类本身）
 文件：CardFactory.h —— 按 id 创建卡牌对象

 说明：
   Card 是 A 的类（model/Card.h），这里只做"查表 + 转交创建"。
   在 A 的 Card::create(const CardDef&) 落地之前，本工厂先返回 nullptr，
   保证 B 的模块能独立编译；A 完成后把 CardFactory.cpp 里的 TODO 打开即可。
****************************************************************************/

#pragma once

#include <string>

class Card;

class CardFactory
{
public:
    // 找不到 id 或 Card 尚未实现时返回 nullptr
    static Card* create(const std::string& id);
};
