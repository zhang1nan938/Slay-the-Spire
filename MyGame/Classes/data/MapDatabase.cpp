/****************************************************************************
 文件：MapDatabase.cpp
 负责人：B
 说明：第一章地图数据。

 结构（自左向右）：
   0 起点
   ├─ 1 ─┐
   └─ 2 ─┴─ 3 精英 / 4 休息
             ├─ 5 战斗 / 6 宝箱
             └─ 7 精英
                └─ 8 休息
                   └─ 9 战斗
                      ├─ 10 战斗
                      └─ 11 精英
                         └─ 12 休息 → 13 战斗 → 14 首领

 坐标是设计分辨率（1920×1200）下的位置，C 的 MapScene 直接读来摆节点。
 TODO(B)：如需更长的章节，继续往后加节点并更新 next。
****************************************************************************/

#include "data/MapDatabase.h"

USING_NS_CC;

namespace
{
    MapNodeDef makeNode(int id, MapNodeType type, float x, float y, std::vector<int> next)
    {
        MapNodeDef node;
        node.id = id;
        node.type = type;
        node.position = Vec2(x, y);
        node.next = next;
        return node;
    }
}

const MapDef& MapDatabase::chapterOne()
{
    static const MapDef map = []()
    {
        MapDef def;
        def.chapterName = "第一章 · 腐化回廊";
        def.startNodeId = 0;
        def.nodes = {
            makeNode(0,  MapNodeType::Battle,   140.f, 560.f, { 1, 2 }),
            makeNode(1,  MapNodeType::Battle,   320.f, 720.f, { 3 }),
            makeNode(2,  MapNodeType::Battle,   320.f, 400.f, { 3, 4 }),
            makeNode(3,  MapNodeType::Elite,    500.f, 780.f, { 5 }),
            makeNode(4,  MapNodeType::Rest,     500.f, 340.f, { 5, 6 }),
            makeNode(5,  MapNodeType::Battle,   680.f, 680.f, { 7 }),
            makeNode(6,  MapNodeType::Treasure, 680.f, 260.f, { 7 }),
            makeNode(7,  MapNodeType::Elite,    860.f, 560.f, { 8 }),
            makeNode(8,  MapNodeType::Rest,    1040.f, 560.f, { 9 }),
            makeNode(9,  MapNodeType::Battle,  1220.f, 560.f, { 10, 11 }),
            makeNode(10, MapNodeType::Battle,  1400.f, 720.f, { 12 }),
            makeNode(11, MapNodeType::Elite,   1400.f, 400.f, { 12 }),
            makeNode(12, MapNodeType::Rest,    1520.f, 560.f, { 13 }),
            makeNode(13, MapNodeType::Battle,  1660.f, 560.f, { 14 }),
            makeNode(14, MapNodeType::Boss,    1800.f, 560.f, {}),
        };
        return def;
    }();

    return map;
}
