#pragma once

#include "cocos2d.h"

/**
 * 场景路由器：所有跳转集中在这里，场景之间不互相 include。
 * 目前只接了主菜单与地图；选角/战斗/奖励/结算在后续周次接入。
 */
class SceneRouter {
public:
    static SceneRouter& get();

    void gotoMainMenu();
    void gotoMap();

    /// BaseScene::onEnter 调用，解除防重入标记
    void notifySceneEntered();

    bool isSwitching() const { return _switching; }

private:
    SceneRouter() = default;
    void switchTo(cocos2d::Scene* scene);

    bool _switching = false;
};
