#pragma once

#include "scene/BaseScene.h"

class CardView;

/// 牌组查看：分页展示当前牌组，并标记已升级的牌。
class DeckScene : public BaseScene {
public:
    CREATE_FUNC(DeckScene);

    static cocos2d::Scene* createScene();
    bool init() override;

private:
    void buildBackground();
    void refresh();
    void changePage(int delta);

    cocos2d::Node* _cardLayer = nullptr;
    cocos2d::Label* _pageLabel = nullptr;
    int _page = 0;
};
