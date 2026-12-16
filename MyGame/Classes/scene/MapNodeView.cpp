#include "scene/MapNodeView.h"

#include <algorithm>

#include "ui/Art.h"
#include "ui/Theme.h"

USING_NS_CC;

namespace {

const char* iconPath(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return "art/map/icon_node_battle.png";
        case MapNodeType::Elite:
            return "art/map/icon_node_elite.png";
        case MapNodeType::Rest:
            return "art/map/icon_node_rest.png";
        case MapNodeType::Treasure:
            return "art/map/icon_node_treasure.png";
        case MapNodeType::Boss:
            return "art/map/icon_node_boss.png";
    }
    return "";
}

}  // namespace

MapNodeView* MapNodeView::create(const MapNodeData& data, float radius) {
    MapNodeView* view = new (std::nothrow) MapNodeView();
    if (view != nullptr && view->init(data, radius)) {
        view->autorelease();
        return view;
    }
    CC_SAFE_DELETE(view);
    return nullptr;
}

bool MapNodeView::init(const MapNodeData& data, float radius) {
    if (!Node::init()) {
        return false;
    }

    _data = data;
    _radius = radius;
    setContentSize(Size(radius * 2.0f, radius * 2.0f));

    _glow = DrawNode::create();
    _glow->drawSolidCircle(Vec2::ZERO, radius + 14.0f, 0.0f, 48, Theme::withAlpha(Theme::GOLD, 0.05f));
    _glow->drawSolidCircle(Vec2::ZERO, radius + 9.0f, 0.0f, 48, Theme::withAlpha(Theme::GOLD, 0.08f));
    _glow->setVisible(false);
    addChild(_glow, -2);

    _body = DrawNode::create();
    addChild(_body, -1);

    Sprite* icon = Art::sprite(iconPath(_data.type));
    if (icon != nullptr) {
        const float side = radius * (data.type == MapNodeType::Boss ? 1.25f : 1.12f);
        const float scale = side / std::max(icon->getContentSize().width, icon->getContentSize().height);
        icon->setScale(scale);
        icon->setPosition(Vec2(0.0f, 1.0f));
        addChild(icon, 1);
        _icon = icon;
    } else {
        _fallback = Theme::label(mapNodeIcon(_data.type), std::max(16.0f, radius * 0.8f), Theme::TEXT_MAIN);
        _fallback->setPosition(Vec2::ZERO);
        addChild(_fallback, 1);
    }

    _glow->runAction(RepeatForever::create(Sequence::create(
        ScaleTo::create(1.2f, 1.16f),
        ScaleTo::create(1.2f, 1.0f),
        nullptr)));

    redraw();
    return true;
}

void MapNodeView::setState(State state) {
    if (_state == state) {
        return;
    }
    _state = state;
    _glow->setVisible(state == State::Reachable);
    redraw();
}

void MapNodeView::setHovered(bool hovered) {
    if (_hovered == hovered) {
        return;
    }
    _hovered = hovered;
    if (_state != State::Locked) {
        setScale(hovered ? 1.07f : 1.0f);
    }
    redraw();
}

void MapNodeView::redraw() {
    if (_body == nullptr) {
        return;
    }

    const bool isBoss = (_data.type == MapNodeType::Boss);
    const bool locked = (_state == State::Locked);

    _body->clear();
    _body->drawSolidCircle(Vec2::ZERO, _radius + 4.0f, 0.0f, 40, Color4F(0.0f, 0.0f, 0.0f, 0.35f));
    _body->drawSolidCircle(Vec2::ZERO, _radius, 0.0f, 40, Color4F(0.075f, 0.062f, 0.050f, 0.98f));

    if (_state == State::Visited) {
        // 已走：细实心金环 + 右下角对勾徽章
        _body->drawSolidCircle(Vec2::ZERO, _radius + 2.0f, 0.0f, 40,
                               Theme::withAlpha(Theme::GOLD, 0.92f));
        _body->drawSolidCircle(Vec2::ZERO, _radius - 1.0f, 0.0f, 40,
                               Color4F(0.075f, 0.062f, 0.050f, 1.0f));
        const float bx = _radius * 0.70f;
        const float by = -_radius * 0.70f;
        _body->drawSolidCircle(Vec2(bx, by), 11.0f, 0.0f, 24, Theme::GOLD_LIGHT);
        _body->drawSolidCircle(Vec2(bx, by), 9.0f, 0.0f, 24, Color4F(0.10f, 0.08f, 0.06f, 1.0f));
        _body->drawLine(Vec2(bx - 4.5f, by + 0.5f), Vec2(bx - 1.0f, by - 3.0f), Theme::GOLD_LIGHT);
        _body->drawLine(Vec2(bx - 1.0f, by - 3.0f), Vec2(bx + 5.0f, by + 4.0f), Theme::GOLD_LIGHT);
    } else {
        float ringAlpha = 0.0f;
        if (_state == State::Reachable) {
            ringAlpha = 1.0f;
        } else if (isBoss) {
            ringAlpha = 0.50f;
        }
        if (ringAlpha > 0.0f) {
            const float alpha = _hovered ? std::min(1.0f, ringAlpha + 0.15f) : ringAlpha;
            Theme::drawDashedCircle(_body,
                                    Vec2::ZERO,
                                    _radius + 6.0f,
                                    isBoss ? 24 : 14,
                                    0.66f,
                                    isBoss ? 3.0f : 2.0f,
                                    Theme::withAlpha(Theme::GOLD, alpha));
        }
    }

    const float iconOpacity = locked ? (isBoss ? 0.80f : 0.55f)
                                     : (_state == State::Visited ? 0.82f : 1.0f);
    if (_icon != nullptr) {
        _icon->setOpacity(static_cast<GLubyte>(255.0f * iconOpacity));
        if (locked) {
            _icon->setColor(Color3B(178, 170, 154));
        } else {
            _icon->setColor(Color3B(255, 255, 255));
        }
    }
    if (_fallback != nullptr) {
        const Color4F color = locked ? Theme::TEXT_FAINT
                                     : (_state == State::Reachable ? Theme::TEXT_MAIN : Theme::GOLD_LIGHT);
        _fallback->setColor(Color3B(static_cast<GLubyte>(color.r * 255.0f),
                                    static_cast<GLubyte>(color.g * 255.0f),
                                    static_cast<GLubyte>(color.b * 255.0f)));
    }
}
