#include "ui/BattleFx.h"

#include <cmath>
#include <random>
#include <string>

#include "ui/Theme.h"

USING_NS_CC;

namespace {

Color4F toColor4F(const Color3B& color, float alpha) {
    return Color4F(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, alpha);
}

}  // namespace

void BattleFx::slash(Node* layer, const Vec2& pos, float angleDeg,
                     const Color3B& color, float scale) {
    if (layer == nullptr) return;

    DrawNode* node = DrawNode::create();
    Vec2 mainSlash[4] = {Vec2(-96.0f, 0.0f), Vec2(-10.0f, -14.0f),
                         Vec2(92.0f, 0.0f), Vec2(-10.0f, 14.0f)};
    node->drawSolidPoly(mainSlash, 4, toColor4F(color, 0.95f));

    Vec2 thinSlash[4] = {Vec2(-120.0f, 0.0f), Vec2(-20.0f, -5.0f),
                         Vec2(118.0f, 0.0f), Vec2(-20.0f, 5.0f)};
    node->drawSolidPoly(thinSlash, 4, Color4F(1.0f, 0.97f, 0.85f, 0.75f));

    node->setPosition(pos);
    node->setRotation(angleDeg);
    node->setScale(scale * 0.55f);
    node->setOpacity(0);
    node->runAction(Sequence::create(
        Spawn::create(FadeIn::create(0.04f),
                      ScaleTo::create(0.16f, scale * 1.22f), nullptr),
        Spawn::create(ScaleTo::create(0.10f, scale * 1.34f), FadeOut::create(0.20f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(node, 60);
}

void BattleFx::sparks(Node* layer, const Vec2& pos, const Color3B& color, int count) {
    if (layer == nullptr) return;

    Node* root = Node::create();
    root->setPosition(pos);
    std::mt19937 rng(20261214u);
    std::uniform_real_distribution<float> angleDist(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> speedDist(50.0f, 150.0f);
    std::uniform_real_distribution<float> radiusDist(2.0f, 5.0f);

    for (int i = 0; i < count; ++i) {
        const float angle = angleDist(rng);
        const float speed = speedDist(rng);
        const float radius = radiusDist(rng);
        DrawNode* spark = DrawNode::create();
        spark->drawSolidCircle(Vec2::ZERO, radius, 0.0f, 12, toColor4F(color, 0.95f));
        spark->runAction(Sequence::create(
            Spawn::create(EaseOut::create(MoveBy::create(0.38f,
                                                         Vec2(std::cos(angle), std::sin(angle)) * speed), 2.0f),
                          FadeOut::create(0.40f), nullptr),
            RemoveSelf::create(), nullptr));
        root->addChild(spark);
    }
    root->runAction(Sequence::create(DelayTime::create(0.45f), RemoveSelf::create(), nullptr));
    layer->addChild(root, 61);
}

void BattleFx::impact(Node* layer, const Vec2& pos, const Color3B& color) {
    if (layer == nullptr) return;

    DrawNode* flash = DrawNode::create();
    flash->drawSolidCircle(Vec2::ZERO, 24.0f, 0.0f, 28, toColor4F(color, 0.55f));
    flash->drawSolidCircle(Vec2::ZERO, 12.0f, 0.0f, 24, Color4F(1.0f, 1.0f, 1.0f, 0.85f));
    flash->setPosition(pos);
    flash->setScale(0.5f);
    flash->runAction(Sequence::create(
        Spawn::create(ScaleTo::create(0.18f, 1.9f), FadeOut::create(0.22f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(flash, 59);
}

void BattleFx::damageNumber(Node* layer, const Vec2& pos, const std::string& text,
                            const Color3B& color, float fontSize) {
    if (layer == nullptr) return;

    Label* label = Theme::labelOutline(text, fontSize,
                                       Color4F(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 1.0f),
                                       Color4F(0.0f, 0.0f, 0.0f, 0.92f), 3);
    label->setPosition(pos + Vec2(0.0f, 56.0f));
    label->setScale(0.7f);
    label->runAction(Sequence::create(
        Spawn::create(EaseOut::create(ScaleTo::create(0.12f, 1.18f), 2.0f),
                      MoveBy::create(0.12f, Vec2(0.0f, 18.0f)), nullptr),
        Spawn::create(ScaleTo::create(0.12f, 1.0f),
                      EaseOut::create(MoveBy::create(0.38f, Vec2(0.0f, 38.0f)), 1.5f),
                      FadeOut::create(0.34f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(label, 90);
}

void BattleFx::shieldPulse(Node* layer, const Vec2& pos, const Color3B& color) {
    if (layer == nullptr) return;

    DrawNode* shield = DrawNode::create();
    Vec2 pts[6] = {Vec2(-42.0f, -46.0f), Vec2(42.0f, -46.0f), Vec2(56.0f, -4.0f),
                   Vec2(0.0f, 58.0f), Vec2(-56.0f, -4.0f), Vec2(-42.0f, -46.0f)};
    shield->drawSolidPoly(pts, 5, toColor4F(color, 0.30f));
    shield->drawPoly(pts, 5, false, toColor4F(color, 0.95f));
    // 外圈
    Vec2 ring[33];
    for (int i = 0; i < 33; ++i) {
        const float a = 6.2831853f * i / 32.0f;
        ring[i] = Vec2(std::cos(a) * 78.0f, std::sin(a) * 78.0f);
    }
    shield->drawPoly(ring, 32, true, toColor4F(color, 0.55f));
    shield->setPosition(pos);
    shield->setScale(0.65f);
    shield->setOpacity(0);
    shield->runAction(Sequence::create(
        Spawn::create(FadeIn::create(0.06f), ScaleTo::create(0.22f, 1.12f), nullptr),
        Spawn::create(ScaleTo::create(0.16f, 1.22f), FadeOut::create(0.18f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(shield, 62);
}

void BattleFx::ring(Node* layer, const Vec2& pos, const Color3B& color) {
    if (layer == nullptr) return;

    DrawNode* node = DrawNode::create();
    Vec2 outerPts[33];
    for (int i = 0; i < 33; ++i) {
        const float a = 6.2831853f * i / 32.0f;
        outerPts[i] = Vec2(std::cos(a) * 92.0f, std::sin(a) * 60.0f);
    }
    node->drawSolidCircle(Vec2::ZERO, 90.0f, 0.0f, 40, toColor4F(color, 0.16f));
    node->drawPoly(outerPts, 32, true, toColor4F(color, 0.85f));
    node->setPosition(pos);
    node->setScale(0.5f);
    node->setOpacity(0);
    node->runAction(Sequence::create(
        Spawn::create(FadeIn::create(0.08f), ScaleTo::create(0.26f, 1.35f), nullptr),
        Spawn::create(ScaleTo::create(0.20f, 1.55f), FadeOut::create(0.22f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(node, 58);
}

void BattleFx::screenFlash(Node* layer, const Size& size, const Color4F& color) {
    if (layer == nullptr) return;

    DrawNode* flash = DrawNode::create();
    flash->drawSolidRect(Vec2::ZERO, Vec2(size.width, size.height), color);
    flash->runAction(Sequence::create(FadeOut::create(0.20f), RemoveSelf::create(), nullptr));
    layer->addChild(flash, 200);
}
