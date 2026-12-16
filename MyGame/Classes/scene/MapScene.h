#pragma once

#include <set>
#include <string>
#include <vector>

#include "scene/BaseScene.h"
#include "scene/MapViewData.h"

class MapNodeView;

/**
 * 第一章分支地图。
 * 当前使用 MapViewData::demoChapter1() 的演示布局，点击金色高亮节点可以沿路线前进。
 * 战斗 / 休息 / 宝箱的正式界面尚未接入，先用 Toast 提示。
 */
class MapScene : public BaseScene {
public:
    CREATE_FUNC(MapScene);

    static cocos2d::Scene* createScene();
    bool init() override;

private:
    void buildTopBar();
    void buildBottomBar();
    void buildNodes();
    void buildEdges();
    void buildMarker();

    void refreshStates();
    void refreshMarker(bool animated);
    void onNodeClicked(int nodeId);
    void setInfoText(const std::string& text);
    void updateHover(const cocos2d::Vec2& worldPos);

    bool isReachable(int nodeId) const;
    std::vector<int> reachableNodes() const;

    MapViewData _map;
    std::vector<MapNodeView*> _views;
    std::set<int> _visited;
    int _current = -1;
    int _hovered = -1;

    cocos2d::Node* _mapLayer = nullptr;
    cocos2d::DrawNode* _edges = nullptr;
    cocos2d::Node* _marker = nullptr;
    cocos2d::Label* _info = nullptr;
    cocos2d::Label* _progress = nullptr;
};
