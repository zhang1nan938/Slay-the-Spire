#pragma once

#include <string>

#include "cocos2d.h"

/*
 * 场景路由器：所有跳转集中在这里，场景之间不互相 include。
 * 主菜单、地图与联机房间共用同一个切换入口。
 */
class SceneRouter {
public:
    static SceneRouter& get();

    void gotoMainMenu();
    void gotoMap();
    void gotoCharacterSelect();
    void gotoBattle(const std::string& characterId);
    void gotoRoom();
    void notifySceneEntered();
    const std::string& currentCharacterId() const { return _characterId; }

    bool isSwitching() const { return _switching; }

private:
    bool _switching = false;
    SceneRouter() = default;
    void switchTo(cocos2d::Scene* scene);

    bool _switching = false;
    std::string _characterId;
};
