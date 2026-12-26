#pragma once

#include <string>

#include "cocos2d.h"

class SceneRouter {
public:
    static SceneRouter& get();

    void gotoMainMenu();
    void gotoMap();
    void gotoCharacterSelect();
    void gotoBattle(const std::string& characterId);
    void setCharacterId(const std::string& characterId);
    void gotoRest();
    void gotoTreasure();
    void gotoDeck();
    void gotoRoom();
    void notifySceneEntered();
    const std::string& currentCharacterId() const { return _characterId; }

    bool isSwitching() const { return _switching; }

private:
    SceneRouter() = default;
    void switchTo(cocos2d::Scene* scene);

    bool _switching = false;
    std::string _characterId;
};
