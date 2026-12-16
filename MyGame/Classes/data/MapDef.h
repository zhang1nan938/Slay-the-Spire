/****************************************************************************
 模块：data
 负责人：B（地图数据） / C（MapScene 负责画出来）
 文件：MapDef.h —— 一章冒险的地图结构

 说明：
   地图是一张有向图：每个节点有类型和若干后继。
   position 用设计分辨率下的坐标（1920×1200），C 的 MapScene 直接读它摆位置。
   节点类型决定点了之后去哪个场景：Battle/Elite/Boss → BattleScene，
   Rest → 休息（回血），Treasure → 宝箱（给遗物/金币）。

 这一章建议 15 个节点、4 条分支，具体数值在 MapDatabase 里填。
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "cocos2d.h"

enum class MapNodeType
{
    Battle,     // 普通战斗
    Elite,      // 精英战斗（奖励更好）
    Rest,       // 休息：回复生命
    Treasure,   // 宝箱
    Boss,       // 首领战
};

struct MapNodeDef
{
    int id = 0;
    MapNodeType type = MapNodeType::Battle;
    std::vector<int> next;              // 后继节点 id，空表示终点
    cocos2d::Vec2 position;             // 设计坐标（左下角原点）
};

struct MapDef
{
    std::string chapterName;
    int startNodeId = 0;
    std::vector<MapNodeDef> nodes;
};
