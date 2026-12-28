#pragma once

#include <deque>
#include <string>
#include <vector>

#include "cocos2d.h"

/// 战斗日志：可收起的右侧面板，最多保留 9 行。
class BattleLogView : public cocos2d::Node {
public:
    static BattleLogView* create();

    void append(const std::string& text);
    void setLines(const std::vector<std::string>& lines);
    void toggle();
    void setOpen(bool open);

private:
    bool init();
    void relayout();

    cocos2d::Node* _panel = nullptr;
    std::deque<cocos2d::Label*> _lines;
    bool _open = false;
};
