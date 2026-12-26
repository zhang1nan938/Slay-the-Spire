#include "scene/SceneRouter.h"

#include "scene/BattleScene.h"
#include "scene/CharacterSelectScene.h"
#include "scene/DeckScene.h"
#include "scene/MainMenuScene.h"
#include "scene/MapScene.h"
#include "scene/RestScene.h"
#include "scene/RoomScene.h"
#include "scene/TreasureScene.h"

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

void SceneRouter::gotoCharacterSelect() {
    switchTo(CharacterSelectScene::createScene());
}

void SceneRouter::gotoBattle(const std::string& characterId) {
    _characterId = characterId;
    switchTo(BattleScene::createScene(characterId));
}

void SceneRouter::setCharacterId(const std::string& characterId) {
    _characterId = characterId;
}

void SceneRouter::gotoRest() {
    switchTo(RestScene::createScene());
}

void SceneRouter::gotoTreasure() {
    switchTo(TreasureScene::createScene());
}

void SceneRouter::gotoDeck() {
    switchTo(DeckScene::createScene());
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
