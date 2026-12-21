#include "ui/UiButton.h"

#include <algorithm>
#include <cmath>

#include "ui/Theme.h"
#include "app/SettingsLayer.h"

USING_NS_CC;

UiButton* UiButton::create(const std::string& text,
                           const Size& size,
                           Style style,
                           const std::function<void()>& onClick) {
    UiButton* button = new (std::nothrow) UiButton();
    if (button != nullptr && button->init(text, size, style, onClick)) {
        button->autorelease();
        return button;
    }
    CC_SAFE_DELETE(button);
    return nullptr;
}

bool UiButton::init(const std::string& text,
                    const Size& size,
                    Style style,
                    const std::function<void()>& onClick) {
    if (!Node::init()) {
        return false;
    }

    _size = size;
    _style = style;
    _onClick = onClick;
    setContentSize(size);

    _bg = DrawNode::create();
    addChild(_bg);

    const float fontSize = std::max(13.0f, std::min(20.0f, size.height * 0.36f));
    const Color4F textColor = (style == Style::Primary) ? Color4F(0.09f, 0.09f, 0.11f, 1.0f)
                                                       : (style == Style::Danger ? Theme::DANGER : Theme::TEXT_MAIN);
    _label = Theme::label(text, fontSize, textColor);
    _label->setPosition(Vec2::ZERO);
    addChild(_label);

    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->setSwallowTouches(true);
    touchListener->onTouchBegan = [this](Touch* touch, Event*) {
        if (!_enabled || !hitTest(touch->getLocation())) {
            return false;
        }
        _pressed = true;
        redraw();
        return true;
    };
    touchListener->onTouchMoved = [this](Touch* touch, Event*) {
        const bool inside = hitTest(touch->getLocation());
        if (inside != _pressed) {
            _pressed = inside;
            redraw();
        }
    };
    touchListener->onTouchEnded = [this](Touch* touch, Event*) {
        const bool inside = hitTest(touch->getLocation());
        _pressed = false;
        redraw();
        if (inside && _enabled && _onClick) {
            // 回调可能移除并重建当前手牌按钮，先保存一份回调。
            const auto click = _onClick;
            SettingsLayer::playClick();
            click();
        }
    };
    touchListener->onTouchCancelled = [this](Touch*, Event*) {
        _pressed = false;
        redraw();
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchListener, this);

    auto mouseListener = EventListenerMouse::create();
    mouseListener->onMouseMove = [this](EventMouse* event) {
        // getLocationInView() 返回的才是设计坐标；getLocation() 在 3.17 会二次翻转 y
        const bool inside = hitTest(event->getLocationInView());
        if (inside != _hover) {
            _hover = inside;
            redraw();
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouseListener, this);

    redraw();
    return true;
}

void UiButton::setEnabled(bool enabled) {
    if (_enabled == enabled) {
        return;
    }
    _enabled = enabled;
    _pressed = false;
    _hover = false;
    redraw();
}

void UiButton::setText(const std::string& text) {
    if (_label != nullptr) {
        _label->setString(text);
    }
}

bool UiButton::hitTest(const Vec2& worldPos) const {
    for (const Node* n = this; n; n = n->getParent()) {
        if (!n->isVisible() || n->getScaleX() == 0 || n->getScaleY() == 0) return false;
    }
    const Vec2 local = convertToNodeSpace(worldPos);
    return Rect(-_size.width * 0.5f, -_size.height * 0.5f, _size.width, _size.height).containsPoint(local);
}

void UiButton::redraw() {
    if (_bg == nullptr) {
        return;
    }

    Color4F fill;
    Color4F border(0.0f, 0.0f, 0.0f, 0.0f);
    float borderWidth = 0.0f;
    Color4F textColor;

    switch (_style) {
        case Style::Primary:
            fill = Theme::GOLD;
            textColor = Color4F(0.09f, 0.09f, 0.11f, 1.0f);
            break;
        case Style::Danger:
            fill = Color4F(0.170f, 0.085f, 0.105f, 1.0f);
            border = Color4F(0.620f, 0.290f, 0.310f, 1.0f);
            borderWidth = 1.5f;
            textColor = Color4F(0.930f, 0.520f, 0.500f, 1.0f);
            break;
        case Style::Ghost:
        default:
            fill = Theme::PANEL;
            border = Theme::BORDER;
            borderWidth = 1.5f;
            textColor = Theme::TEXT_MAIN;
            break;
    }

    if (_style == Style::Primary) {
        fill = _hover ? Theme::GOLD_LIGHT : Theme::GOLD;
    } else if (_hover) {
        fill = Theme::PANEL_LIGHT;
        if (_style == Style::Danger) {
            fill = Color4F(0.240f, 0.100f, 0.120f, 1.0f);
        }
    }

    if (_pressed) {
        fill = Theme::mix(fill, Color4F(0.0f, 0.0f, 0.0f, 1.0f), 0.18f);
    }

    if (!_enabled) {
        fill = Color4F(0.090f, 0.105f, 0.135f, 1.0f);
        border = Color4F(0.175f, 0.195f, 0.225f, 1.0f);
        textColor = Color4F(0.49f, 0.52f, 0.58f, 1.0f);
    }

    if (_label != nullptr) {
        _label->setColor(Color3B(static_cast<GLubyte>(textColor.r * 255.0f),
                                 static_cast<GLubyte>(textColor.g * 255.0f),
                                 static_cast<GLubyte>(textColor.b * 255.0f)));
    }

    _bg->clear();
    const float radius = std::min(12.0f, _size.height * 0.22f);
    const Rect outer(-_size.width * 0.5f, -_size.height * 0.5f, _size.width, _size.height);
    if (borderWidth > 0.0f) {
        Theme::drawRoundedRect(_bg, outer, radius, border);
        const Rect inner(outer.origin.x + borderWidth,
                         outer.origin.y + borderWidth,
                         _size.width - borderWidth * 2.0f,
                         _size.height - borderWidth * 2.0f);
        Theme::drawRoundedRect(_bg, inner, std::max(0.0f, radius - borderWidth), fill);
    } else {
        Theme::drawRoundedRect(_bg, outer, radius, fill);
    }
}
