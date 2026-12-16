#include "scene/BaseScene.h"

#include <algorithm>

#include "scene/SceneRouter.h"
#include "ui/Theme.h"

USING_NS_CC;

namespace {
const float kDesignWidth = 1280.0f;
}

bool BaseScene::init() {
    if (!Scene::init()) {
        return false;
    }

    _visible = Director::getInstance()->getVisibleSize();
    _offsetX = std::max(0.0f, (_visible.width - kDesignWidth) * 0.5f);

    addBackdrop();
    return true;
}

void BaseScene::onEnter() {
    Scene::onEnter();
    SceneRouter::get().notifySceneEntered();
}

Vec2 BaseScene::P(float x, float y) const {
    return Vec2(x + _offsetX, y);
}

void BaseScene::addBackdrop() {
    DrawNode* bg = DrawNode::create();
    const Rect full(0.0f, 0.0f, _visible.width, _visible.height);
    Theme::drawGradient(bg, full, Theme::BG_BOTTOM, Theme::BG_TOP, 40);

    // 顶部与底部压暗，让顶栏/底栏的文字更清楚
    Theme::drawGradient(bg,
                        Rect(0.0f, _visible.height - 160.0f, _visible.width, 160.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.30f),
                        18);
    Theme::drawGradient(bg,
                        Rect(0.0f, 0.0f, _visible.width, 120.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.30f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                        16);

    bg->setPosition(Vec2::ZERO);
    addChild(bg, -100);
}
