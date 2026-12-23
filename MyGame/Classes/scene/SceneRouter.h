#pragma once

#include <string>

#include "cocos2d.h"

/**
 * 场景路由器：所有跳转集中在这里，场景之间不互相 include。
 * 主菜单、地图、选角/战斗与联机房间共用同一个切换入口。
 */
class SceneRouter {
public:
    static SceneRouter& get();

    void gotoMainMenu();
    void gotoMap();
    void gotoCharacterSelect();
    void gotoBattle(const std::string& characterId);
    void gotoRoom();

    /// BaseScene::onEnter 调用，解除防重入标记
    void notifySceneEntered();

    const std::string& currentCharacterId() const { return _characterId; }

    bool isSwitching() const { return _switching; }

private:
    SceneRouter() = default;
    void switchTo(cocos2d::Scene* scene);

    bool _switching = false;
    std::string _characterId;
};
