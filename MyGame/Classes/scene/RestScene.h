#pragma once

#include <vector>

#include "scene/BaseScene.h"

class UiButton;
class CardView;

/// 休息处：休息回复 30% 生命，或锻造升级一张牌。
class RestScene : public BaseScene {
public:
    CREATE_FUNC(RestScene);

    static cocos2d::Scene* createScene();
    bool init() override;

private:
    void buildBackground();
    void buildMain();
    void buildForge();
    void refreshForge();
    void rest();
    void forge(int deckIndex);

    cocos2d::Node* _mainLayer = nullptr;
    cocos2d::Node* _forgeLayer = nullptr;
    cocos2d::Label* _hpLabel = nullptr;
    cocos2d::Label* _pageLabel = nullptr;
    std::vector<int> _upgradable;
    std::vector<CardView*> _forgeCards;
    int _page = 0;
};
