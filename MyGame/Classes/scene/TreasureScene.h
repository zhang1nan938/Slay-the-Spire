#pragma once

#include <string>

#include "scene/BaseScene.h"

class UiButton;

/// 宝箱：从当前角色可获得的遗物池里随机抽一件。
class TreasureScene : public BaseScene {
public:
    CREATE_FUNC(TreasureScene);

    static cocos2d::Scene* createScene();
    bool init() override;

private:
    void buildBackground();
    void claim();

    std::string _relicId;
    bool _claimed = false;
};
