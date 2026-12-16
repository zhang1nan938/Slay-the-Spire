#include "ui/Toast.h"

#include <algorithm>

#include "ui/Theme.h"

USING_NS_CC;

namespace {
const int kToastTag = 90210;
}

void Toast::show(Node* parent, const std::string& text, float seconds) {
    if (parent == nullptr) {
        return;
    }

    if (Node* old = parent->getChildByTag(kToastTag)) {
        old->removeFromParent();
    }

    Label* label = Theme::label(text, 16.0f, Theme::TEXT_MAIN);
    const Size labelSize = label->getContentSize();
    const Size boxSize(std::max(160.0f, labelSize.width + 56.0f), 46.0f);

    Node* root = Node::create();
    root->setTag(kToastTag);

    DrawNode* bg = DrawNode::create();
    const Rect rect(-boxSize.width * 0.5f, -boxSize.height * 0.5f, boxSize.width, boxSize.height);
    Theme::drawRoundedRect(bg, rect, boxSize.height * 0.5f, Color4F(0.05f, 0.06f, 0.08f, 1.0f));
    Theme::drawRoundedBorder(bg, rect, boxSize.height * 0.5f, Color4F(0.22f, 0.25f, 0.31f, 1.0f), 1.0f);
    root->addChild(bg);

    label->setPosition(Vec2::ZERO);
    root->addChild(label);

    const Size visible = Director::getInstance()->getVisibleSize();
    root->setPosition(Vec2(visible.width * 0.5f, 96.0f));
    root->setScale(0.92f);
    parent->addChild(root, 900);

    root->runAction(Sequence::create(
        EaseBackOut::create(ScaleTo::create(0.18f, 1.0f)),
        DelayTime::create(std::max(0.4f, seconds)),
        Spawn::create(MoveBy::create(0.22f, Vec2(0.0f, 14.0f)),
                      ScaleTo::create(0.22f, 0.96f),
                      nullptr),
        CallFunc::create([root]() { root->removeFromParent(); }),
        nullptr));
}
