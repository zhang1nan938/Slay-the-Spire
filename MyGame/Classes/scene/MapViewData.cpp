#include "scene/MapViewData.h"

#include <utility>

#include "ui/Theme.h"

USING_NS_CC;

const MapNodeData* MapViewData::find(int id) const {
    for (const MapNodeData& node : nodes) {
        if (node.id == id) {
            return &node;
        }
    }
    return nullptr;
}

MapViewData MapViewData::demoChapter1() {
    MapViewData data;
    data.chapterTitle = "第一章 · 高塔底层";
    data.chapterSubtitle = "沿金色虚线向上攀爬，节点内容在战斗后揭晓";
    data.startPos = Vec2(640.0f, 88.0f);
    data.startNext = {0, 1};

    auto add = [&data](int id, MapNodeType type, float x, float y, std::vector<int> next) {
        MapNodeData node;
        node.id = id;
        node.type = type;
        node.pos = Vec2(x, y);
        node.next = std::move(next);
        data.nodes.push_back(node);
    };

    // 第一层：两场普通战
    add(0, MapNodeType::Battle, 500.0f, 162.0f, {2, 3});
    add(1, MapNodeType::Battle, 780.0f, 162.0f, {3, 4});

    // 第二层：战斗 / 休息 / 战斗
    add(2, MapNodeType::Battle, 400.0f, 238.0f, {5, 6});
    add(3, MapNodeType::Rest, 640.0f, 238.0f, {6});
    add(4, MapNodeType::Battle, 880.0f, 238.0f, {6, 7});

    // 第三层：精英 / 宝箱 / 战斗
    add(5, MapNodeType::Elite, 470.0f, 314.0f, {8, 9});
    add(6, MapNodeType::Treasure, 640.0f, 314.0f, {9});
    add(7, MapNodeType::Battle, 810.0f, 314.0f, {9, 10});

    // 第四层：战斗 / 休息 / 战斗
    add(8, MapNodeType::Battle, 400.0f, 390.0f, {11, 12});
    add(9, MapNodeType::Rest, 640.0f, 390.0f, {12});
    add(10, MapNodeType::Battle, 880.0f, 390.0f, {12, 13});

    // 第五层：战斗 / 宝箱 / 战斗
    add(11, MapNodeType::Battle, 400.0f, 466.0f, {14});
    add(12, MapNodeType::Treasure, 640.0f, 466.0f, {14});
    add(13, MapNodeType::Battle, 880.0f, 466.0f, {14});

    // 首领
    add(14, MapNodeType::Boss, 640.0f, 575.0f, {});

    return data;
}

const char* mapNodeName(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return "战斗";
        case MapNodeType::Elite:
            return "精英";
        case MapNodeType::Rest:
            return "休息";
        case MapNodeType::Treasure:
            return "宝箱";
        case MapNodeType::Boss:
            return "首领";
    }
    return "未知";
}

const char* mapNodeIcon(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return "战";
        case MapNodeType::Elite:
            return "精";
        case MapNodeType::Rest:
            return "休";
        case MapNodeType::Treasure:
            return "宝";
        case MapNodeType::Boss:
            return "王";
    }
    return "?";
}

const char* mapNodeDescription(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return "普通战斗：击败敌人后三选一获得卡牌";
        case MapNodeType::Elite:
            return "精英战斗：更强的敌人，胜利后额外获得遗物";
        case MapNodeType::Rest:
            return "休息处：回复生命，或整理牌组";
        case MapNodeType::Treasure:
            return "宝箱：获得遗物或金币";
        case MapNodeType::Boss:
            return "首领：六火守卫，击败后通关本章";
    }
    return "";
}

Color4F mapNodeColor(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return Color4F(0.710f, 0.337f, 0.251f, 1.0f);
        case MapNodeType::Elite:
            return Color4F(0.620f, 0.290f, 0.360f, 1.0f);
        case MapNodeType::Rest:
            return Color4F(0.350f, 0.550f, 0.380f, 1.0f);
        case MapNodeType::Treasure:
            return Color4F(0.720f, 0.560f, 0.270f, 1.0f);
        case MapNodeType::Boss:
            return Color4F(0.550f, 0.220f, 0.220f, 1.0f);
    }
    return Theme::TEXT_DIM;
}
