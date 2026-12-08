/****************************************************************************
 模块：data
 负责人：B（数据） / C（MapScene 使用）
 文件：MapDatabase.h —— 第一章地图
****************************************************************************/

#pragma once

#include "data/MapDef.h"

class MapDatabase
{
public:
    // 第一章：15 个节点，含分支、精英、休息、宝箱与首领
    static const MapDef& chapterOne();
};
