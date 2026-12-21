#include "scene/SceneRouter.h"

#include "scene/MainMenuScene.h"
#include "scene/MapScene.h"
#include "scene/RoomScene.h"

USING_NS_CC;

SceneRouter& SceneRouter::get() {
    static SceneRouter router;
    return router;
}

void SceneRouter::gotoMainMenu() {
    switchTo(MainMenuScene::createScene());
}

void SceneRouter::gotoRoom() {
    switchTo(RoomScene::createScene());
}

void SceneRouter::gotoMap() {
    switchTo(MapScene::createScene());
}

void SceneRouter::switchTo(Scene* scene) {
    if (scene == nullptr || _switching) {
        return;
    }
    _switching = true;
    Director::getInstance()->replaceScene(TransitionFade::create(0.22f, scene));
}

void SceneRouter::notifySceneEntered() {
    _switching = false;
}
