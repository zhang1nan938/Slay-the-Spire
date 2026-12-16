/****************************************************************************
 模块：data
 负责人：B
 文件：CardDatabase.h —— 卡牌查表

 说明：
   全部是静态函数，不需要实例，也不做单例。
   卡牌表是只读的，程序启动后第一次访问时初始化一次
   （函数内 static 局部变量，C++11 起线程安全）。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "data/CardDef.h"

class CardDatabase
{
public:
    // 全部卡牌（含初始牌）
    static const std::vector<CardDef>& all();

    // 按 id 查找，找不到返回 nullptr
    static const CardDef* find(const std::string& id);

    // 按 id 列表批量查找（用于展开角色的初始牌组），
    // 找不到的 id 会被跳过并打一条警告。
    static std::vector<const CardDef*> findMany(const std::vector<std::string>& ids);
};
