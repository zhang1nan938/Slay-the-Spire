#include "ui/BattleLogView.h"

#include <algorithm>

#include "ui/Theme.h"

USING_NS_CC;

namespace {
const int kMaxLines = 9;
const float kLineHeight = 22.0f;
const float kPanelWidth = 320.0f;
const float kPanelHeight = 300.0f;
}

BattleLogView* BattleLogView::create() {
    BattleLogView* view = new (std::nothrow) BattleLogView();
    if (view != nullptr && view->init()) {
        view->autorelease();
        return view;
    }
    CC_SAFE_DELETE(view);
    return nullptr;
}

bool BattleLogView::init() {
    if (!Node::init()) return false;

    _panel = Node::create();
    _panel->setPosition(Vec2(960.0f, 360.0f));

    DrawNode* bg = DrawNode::create();
    Theme::drawRoundedRect(bg, Rect(-kPanelWidth * 0.5f, -kPanelHeight * 0.5f,
                                    kPanelWidth, kPanelHeight),
                           14.0f, Color4F(0.04f, 0.05f, 0.07f, 0.94f));
    Theme::drawRoundedBorder(bg, Rect(-kPanelWidth * 0.5f, -kPanelHeight * 0.5f,
                                      kPanelWidth, kPanelHeight),
                             14.0f, Color4F(0.30f, 0.31f, 0.36f, 1.0f), 1.0f);
    _panel->addChild(bg, 0);

    Label* title = Theme::label("战斗日志", 15.0f, Theme::GOLD);
    title->setPosition(Vec2(0.0f, kPanelHeight * 0.5f - 22.0f));
    _panel->addChild(title, 1);

    _panel->setVisible(false);
    addChild(_panel);
    return true;
}

void BattleLogView::append(const std::string& text) {
    Label* line = Theme::label(text, 12.0f, Theme::withAlpha(Theme::TEXT_MAIN, 0.86f));
    line->setWidth(kPanelWidth - 30.0f);
    line->setAnchorPoint(Vec2(0.0f, 0.5f));
    line->setAlignment(TextHAlignment::LEFT);
    _panel->addChild(line, 1);
    _lines.push_back(line);

    while (static_cast<int>(_lines.size()) > kMaxLines) {
        _lines.front()->removeFromParent();
        _lines.pop_front();
    }
    relayout();
}

void BattleLogView::setLines(const std::vector<std::string>& lines) {
    for (Label* line : _lines) {
        if (line != nullptr) line->removeFromParent();
    }
    _lines.clear();
    for (const std::string& line : lines) append(line);
}

void BattleLogView::relayout() {
    float y = kPanelHeight * 0.5f - 50.0f;
    for (auto it = _lines.begin(); it != _lines.end(); ++it) {
        (*it)->setPosition(Vec2(-kPanelWidth * 0.5f + 14.0f, y));
        y -= kLineHeight;
    }
}

void BattleLogView::toggle() {
    setOpen(!_open);
}

void BattleLogView::setOpen(bool open) {
    _open = open;
    _panel->setVisible(open);
}
