#pragma once

#include <string>
#include <vector>

#include "cocos2d.h"

/**
 * 地图节点的只读视图数据。
 * 正式版本由 B 的 MapDef 转换而来；当前 demoChapter1() 是第一章的演示布局，
 * 等 MapDef 定稿后只需要替换这里的构造，MapScene 不用改。
 */
enum class MapNodeType {
    Battle,
    Elite,
    Rest,
    Treasure,
    Boss
};

struct MapNodeData {
    int id = -1;
    MapNodeType type = MapNodeType::Battle;
    cocos2d::Vec2 pos;                    // 1024x768 设计坐标
    std::vector<int> next;                // 下一层可去的节点 id
};

struct MapViewData {
    std::string chapterTitle;
    std::string chapterSubtitle;
    cocos2d::Vec2 startPos;
    std::vector<int> startNext;
    std::vector<MapNodeData> nodes;

    const MapNodeData* find(int id) const;
    static MapViewData demoChapter1();
};

const char* mapNodeName(MapNodeType type);
const char* mapNodeIcon(MapNodeType type);
const char* mapNodeDescription(MapNodeType type);
cocos2d::Color4F mapNodeColor(MapNodeType type);
