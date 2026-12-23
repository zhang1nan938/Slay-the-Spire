#pragma once

#include "scene/BaseScene.h"

class UiButton;

/// 选角界面：两个角色卡，展示立绘、生命、机制与初始牌组。
class CharacterSelectScene : public BaseScene {
public:
    CREATE_FUNC(CharacterSelectScene);

    static cocos2d::Scene* createScene();
    bool init() override;

private:
    void buildBackground();
    void buildCards();
    void buildFooter();
    void refreshSelection();
    void startBattle();

    cocos2d::Node* makeCharacterCard(int index, const cocos2d::Vec2& position);
    void selectCharacter(int index);

    int _selected = -1;
    std::vector<cocos2d::Node*> _cards;
    std::vector<cocos2d::DrawNode*> _cardBackgrounds;
    UiButton* _startButton = nullptr;
};
