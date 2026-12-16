#pragma once

#include <functional>
#include <string>

#include "cocos2d.h"

/**
 * 自绘按钮：圆角面板 + 文本，带悬停/按下反馈。
 * 不用 ui::Button，避免依赖 Scale9Sprite 与图片资源。
 */
class UiButton : public cocos2d::Node {
public:
    enum class Style {
        Primary,  // 金色主按钮
        Ghost,    // 深色描边按钮
        Danger    // 危险操作
    };

    static UiButton* create(const std::string& text,
                            const cocos2d::Size& size,
                            Style style,
                            const std::function<void()>& onClick);

    void setEnabled(bool enabled);
    bool isEnabled() const { return _enabled; }
    void setText(const std::string& text);

private:
    bool init(const std::string& text,
              const cocos2d::Size& size,
              Style style,
              const std::function<void()>& onClick);

    void redraw();
    bool hitTest(const cocos2d::Vec2& worldPos) const;

    cocos2d::DrawNode* _bg = nullptr;
    cocos2d::Label* _label = nullptr;
    cocos2d::Size _size;
    Style _style = Style::Ghost;
    std::function<void()> _onClick;

    bool _enabled = true;
    bool _hover = false;
    bool _pressed = false;
};
