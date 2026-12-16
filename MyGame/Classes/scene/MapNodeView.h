#pragma once

#include "cocos2d.h"
#include "scene/MapViewData.h"

/**
 * 地图上的一个节点：深色圆 + 类型图标 + 状态环。
 * 可走：金色虚线环 + 呼吸光晕；已走：金环 + 勾；不可走：压暗。
 */
class MapNodeView : public cocos2d::Node {
public:
    enum class State {
        Locked,
        Reachable,
        Visited
    };

    static MapNodeView* create(const MapNodeData& data, float radius);

    void setState(State state);
    State state() const { return _state; }

    void setHovered(bool hovered);

    int nodeId() const { return _data.id; }
    const MapNodeData& data() const { return _data; }
    float radius() const { return _radius; }

private:
    bool init(const MapNodeData& data, float radius);
    void redraw();

    MapNodeData _data;
    float _radius = 34.0f;
    State _state = State::Locked;
    bool _hovered = false;

    cocos2d::DrawNode* _glow = nullptr;
    cocos2d::DrawNode* _body = nullptr;
    cocos2d::Sprite* _icon = nullptr;
    cocos2d::Label* _fallback = nullptr;
};
