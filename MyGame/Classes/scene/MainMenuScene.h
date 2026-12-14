#pragma once

#include "scene/BaseScene.h"

/**
 * 主菜单：16:9 背景图 + 标题 Logo + 左侧竖向菜单。
 * 开始游戏目前直接进入第一章地图（选角界面在 W3 接入）。
 */
class MainMenuScene : public BaseScene {
public:
    CREATE_FUNC(MainMenuScene);

    static cocos2d::Scene* createScene();
    bool init() override;

private:
    void buildBackground();
    void buildLogo();
    void buildMenuPanel();
    void buildFooter();
};
