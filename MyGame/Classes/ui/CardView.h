#pragma once

#include <functional>
#include <string>

#include "battle/Card.h"
#include "cocos2d.h"

/// 单张手牌：使用预渲染的暗金卡面图，负责悬停/选中/可打出的状态。
class CardView : public cocos2d::Node {
public:
    static CardView* create(const battle::Card& card,
                            int handIndex,
                            const std::function<void(int)>& onClick);

    void setPlayable(bool playable);
    void setSelected(bool selected);
    void setActualCost(int cost);
    void setHandIndex(int index) { _handIndex = index; }
    void setBasePosition(const cocos2d::Vec2& position);
    int handIndex() const { return _handIndex; }
    const std::string& cardId() const { return _card.id; }

    static const cocos2d::Size& cardSize();

private:
    bool init(const battle::Card& card, int handIndex,
              const std::function<void(int)>& onClick);
    void redraw();
    bool hitTest(const cocos2d::Vec2& worldPos) const;
    void setHovered(bool hovered);

    battle::Card _card;
    int _handIndex = 0;
    bool _playable = true;
    bool _selected = false;
    bool _hovered = false;
    bool _pressed = false;

    cocos2d::Vec2 _basePosition;
    cocos2d::DrawNode* _bg = nullptr;
    cocos2d::Sprite* _face = nullptr;
    cocos2d::DrawNode* _costOverlay = nullptr;
    cocos2d::Label* _costLabel = nullptr;
    int _actualCost = -1;
    std::function<void(int)> _onClick;
};
