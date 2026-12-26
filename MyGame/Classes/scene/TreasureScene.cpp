#include "scene/TreasureScene.h"

#include <ctime>
#include <random>

#include "content/RelicDefinition.h"
#include "scene/RunProgress.h"
#include "scene/SceneRouter.h"
#include "ui/Art.h"
#include "ui/Theme.h"
#include "ui/UiButton.h"

USING_NS_CC;

Scene* TreasureScene::createScene() {
    return TreasureScene::create();
}

bool TreasureScene::init() {
    if (!BaseScene::init()) return false;
    buildBackground();

    RunProgress& progress = runProgress();
    const auto pool = content::getObtainableRelics(progress.characterId, progress.relics);
    const content::RelicDefinition* chosen = nullptr;
    if (!pool.empty()) {
        std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
        std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
        chosen = pool[dist(rng)];
        _relicId = chosen->id;
    }

    Label* title = Theme::labelOutline("宝 箱", 44.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 3);
    title->setPosition(P(640.0f, 620.0f));
    addChild(title, 10);

    Node* panel = Theme::panel(Size(720.0f, 330.0f), 20.0f,
                               Color4F(0.06f, 0.07f, 0.09f, 0.96f),
                               Theme::withAlpha(Theme::GOLD, 0.5f), 2.0f);
    panel->setPosition(P(640.0f, 360.0f));
    addChild(panel, 5);

    if (chosen == nullptr) {
        Label* empty = Theme::label("宝箱里没有可获得的遗物", 22.0f, Theme::TEXT_DIM);
        empty->setPosition(P(640.0f, 380.0f));
        addChild(empty, 10);
    } else {
        Label* discovered = Theme::label("发现遗物", 16.0f, Theme::TEXT_DIM);
        discovered->setPosition(P(640.0f, 485.0f));
        addChild(discovered, 10);

        Label* name = Theme::label(chosen->name, 36.0f, Theme::GOLD_LIGHT);
        name->setPosition(P(640.0f, 430.0f));
        addChild(name, 10);

        Label* description = Theme::label(chosen->description, 18.0f, Theme::TEXT_MAIN);
        description->setWidth(600.0f);
        description->setAlignment(TextHAlignment::CENTER);
        description->setPosition(P(640.0f, 340.0f));
        addChild(description, 10);
    }

    UiButton* accept = UiButton::create(chosen == nullptr ? "返回地图" : "收下并返回地图",
                                        Size(240.0f, 56.0f), UiButton::Style::Primary,
                                        [this]() { claim(); });
    accept->setPosition(P(640.0f, 140.0f));
    addChild(accept, 10);
    return true;
}

void TreasureScene::buildBackground() {
    if (Sprite* bg = Art::cover("art/map/bg_map.png", _visible)) {
        addChild(bg, -90);
    }
    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.55f));
    addChild(veil, -80);
}

void TreasureScene::claim() {
    if (!_claimed && !_relicId.empty()) {
        _claimed = true;
        runProgress().relics.push_back(_relicId);
    }
    SceneRouter::get().gotoMap();
}
