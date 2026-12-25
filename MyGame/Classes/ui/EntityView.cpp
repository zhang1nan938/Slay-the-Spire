#include "ui/EntityView.h"

#include <algorithm>
#include <sstream>

#include "ui/Art.h"
#include "ui/CardText.h"
#include "ui/Theme.h"

USING_NS_CC;

EntityView* EntityView::create(const std::string& portraitPath,
                               const std::string& name,
                               float spriteHeight,
                               bool isPlayer) {
    EntityView* view = new (std::nothrow) EntityView();
    if (view != nullptr && view->init(portraitPath, name, spriteHeight, isPlayer)) {
        view->autorelease();
        return view;
    }
    CC_SAFE_DELETE(view);
    return nullptr;
}

bool EntityView::init(const std::string& portraitPath, const std::string& name,
                      float spriteHeight, bool isPlayer) {
    if (!Node::init()) return false;

    _isPlayer = isPlayer;
    _spriteHeight = spriteHeight;

    if (Sprite* sprite = Art::sprite(portraitPath)) {
        const Size size = sprite->getContentSize();
        const float scale = spriteHeight / std::max(1.0f, size.height);
        sprite->setScale(scale);
        sprite->setAnchorPoint(Vec2(0.5f, 0.0f));
        sprite->setPosition(Vec2(0.0f, -spriteHeight * 0.5f));
        addChild(sprite, 1);
        _portrait = sprite;
    } else {
        DrawNode* placeholder = DrawNode::create();
        placeholder->drawSolidRect(Vec2(-70.0f, -spriteHeight * 0.5f),
                                   Vec2(70.0f, spriteHeight * 0.5f),
                                   Color4F(0.25f, 0.22f, 0.20f, 1.0f));
        addChild(placeholder, 1);
    }

    _nameLabel = Theme::label(name, 19.0f, Theme::GOLD_LIGHT);
    _nameLabel->setPosition(Vec2(0.0f, spriteHeight * 0.5f + 26.0f));
    addChild(_nameLabel, 3);

    _hpBarY = -spriteHeight * 0.5f - 24.0f;
    _hpBar = DrawNode::create();
    addChild(_hpBar, 2);

    _hpText = Theme::label("", 12.0f, Theme::TEXT_MAIN);
    _hpText->setAnchorPoint(Vec2(0.0f, 0.5f));
    _hpText->setPosition(Vec2(92.0f, _hpBarY));
    addChild(_hpText, 3);

    _blockIcon = DrawNode::create();
    addChild(_blockIcon, 2);

    _blockText = Theme::label("", 14.0f, Color4F(0.75f, 0.88f, 1.0f, 1.0f));
    _blockText->setPosition(Vec2(-92.0f, _hpBarY));
    addChild(_blockText, 3);

    _statusLabel = Theme::label("", 12.0f, Theme::TEXT_DIM);
    _statusLabel->setPosition(Vec2(0.0f, _hpBarY - 16.0f));
    addChild(_statusLabel, 3);

    _intentBubble = Node::create();
    DrawNode* bubbleBg = DrawNode::create();
    Theme::drawRoundedRect(bubbleBg, Rect(-85.0f, -20.0f, 170.0f, 40.0f), 20.0f,
                           Color4F(0.05f, 0.06f, 0.08f, 0.92f));
    Theme::drawRoundedBorder(bubbleBg, Rect(-85.0f, -20.0f, 170.0f, 40.0f), 20.0f,
                             Color4F(0.35f, 0.36f, 0.40f, 1.0f), 1.0f);
    _intentBubble->addChild(bubbleBg, 0);

    _intentIcon = nullptr;
    _intentLabel = Theme::label("", 15.0f, Theme::TEXT_MAIN);
    _intentLabel->setPosition(Vec2(12.0f, 0.0f));
    _intentBubble->addChild(_intentLabel, 2);

    _intentBubble->setPosition(Vec2(0.0f, spriteHeight * 0.5f + 72.0f));
    addChild(_intentBubble, 4);

    _stanceBadge = Node::create();
    DrawNode* badgeBg = DrawNode::create();
    Theme::drawRoundedRect(badgeBg, Rect(-62.0f, -18.0f, 124.0f, 36.0f), 18.0f,
                           Color4F(0.08f, 0.09f, 0.12f, 0.94f));
    _stanceBadge->addChild(badgeBg, 0);
    _stanceLabel = Theme::label("", 15.0f, Theme::TEXT_MAIN);
    _stanceBadge->addChild(_stanceLabel, 1);
    _stanceBadge->setPosition(Vec2(0.0f, spriteHeight * 0.5f + 72.0f));
    _stanceBadge->setVisible(false);
    addChild(_stanceBadge, 4);

    setContentSize(Size(220.0f, spriteHeight + 120.0f));
    return true;
}

void EntityView::setData(const EntityViewData& data) {
    _data = data;
    if (_nameLabel != nullptr) _nameLabel->setString(data.name);
    redrawHp();
    redrawStatus();

    if (_isPlayer) {
        const bool hasStance = data.stance != battle::StanceKind::None;
        _stanceBadge->setVisible(hasStance);
        if (hasStance) {
            if (data.stance == battle::StanceKind::Divinity) {
                _stanceLabel->setString("神格 · 伤害 ×3");
                _stanceLabel->setColor(Color3B(255, 222, 140));
            } else if (data.stance == battle::StanceKind::Wrath) {
                _stanceLabel->setString("愤怒 · 伤害 ×2");
                _stanceLabel->setColor(Color3B(255, 130, 90));
            } else {
                _stanceLabel->setString("平静");
                _stanceLabel->setColor(Color3B(150, 210, 255));
            }
        }
        if (_intentBubble != nullptr) _intentBubble->setVisible(false);
        return;
    }

    const bool showIntent = data.intent.valid;
    _intentBubble->setVisible(showIntent);
    if (showIntent) {
        _intentLabel->setString(data.intent.text);
        _intentLabel->setColor(data.intent.attacking ? Color3B(240, 150, 110)
                                                     : Color3B(150, 200, 240));
        if (_intentIcon != nullptr) {
            _intentIcon->removeFromParent();
            _intentIcon = nullptr;
        }
        const char* path = data.intent.attacking ? "art/ui/intent_attack.png"
                                                 : "art/ui/intent_defend.png";
        _intentIcon = Art::sprite(path);
        if (_intentIcon != nullptr) {
            _intentIcon->setScale(26.0f / _intentIcon->getContentSize().width);
            _intentIcon->setPosition(Vec2(-58.0f, 0.0f));
            _intentBubble->addChild(_intentIcon, 1);
        }
    }

    setOpacity(data.alive ? 255 : 70);
}

void EntityView::redrawHp() {
    if (_hpBar == nullptr) return;

    const float width = 170.0f;
    const float height = 12.0f;
    const float left = -width * 0.5f;
    const float ratio = _data.maxHealth > 0
        ? std::max(0.0f, std::min(1.0f, static_cast<float>(_data.health) / _data.maxHealth))
        : 0.0f;

    _hpBar->clear();
    Theme::drawRoundedRect(_hpBar, Rect(left, _hpBarY - height * 0.5f, width, height), 6.0f,
                           Color4F(0.30f, 0.30f, 0.34f, 1.0f));
    Theme::drawRoundedRect(_hpBar,
                           Rect(left + 1.5f, _hpBarY - height * 0.5f + 1.5f,
                                width - 3.0f, height - 3.0f),
                           5.0f, Color4F(0.10f, 0.07f, 0.07f, 1.0f));
    if (ratio > 0.0f) {
        Theme::drawRoundedRect(_hpBar,
                               Rect(left + 2.0f, _hpBarY - height * 0.5f + 2.0f,
                                    (width - 4.0f) * ratio, height - 4.0f),
                               4.0f, Theme::HP);
    }

    if (_hpText != nullptr) {
        _hpText->setString(std::to_string(_data.health) + " / " + std::to_string(_data.maxHealth));
    }

    _blockIcon->clear();
    _blockText->setString("");
    if (_data.block > 0) {
        const float bx = -108.0f;
        const float by = _hpBarY;
        Vec2 shield[6] = {Vec2(bx, by + 10.0f), Vec2(bx + 9.0f, by + 6.0f),
                          Vec2(bx + 8.0f, by - 4.0f), Vec2(bx, by - 11.0f),
                          Vec2(bx - 8.0f, by - 4.0f), Vec2(bx - 9.0f, by + 6.0f)};
        _blockIcon->drawSolidPoly(shield, 6, Color4F(0.36f, 0.56f, 0.80f, 1.0f));
        _blockText->setString(std::to_string(_data.block));
        _blockText->setPosition(Vec2(bx, by));
    }
}

void EntityView::redrawStatus() {
    if (_statusLabel == nullptr) return;

    std::ostringstream out;
    int count = 0;
    for (const auto& status : _data.statuses) {
        if (status.stacks <= 0) continue;
        if (count > 0) out << "  ";
        out << CardText::statusName(status.kind) << status.stacks;
        ++count;
    }
    _statusLabel->setString(out.str());
    _statusLabel->setVisible(count > 0);
}

void EntityView::playHit() {
    if (_portrait == nullptr) return;
    _portrait->stopAllActions();
    _portrait->setColor(Color3B(255, 110, 100));
    _portrait->runAction(Sequence::create(
        TintTo::create(0.12f, 255, 255, 255),
        nullptr));
    runAction(Sequence::create(
        MoveBy::create(0.04f, Vec2(6.0f, 0.0f)),
        MoveBy::create(0.04f, Vec2(-12.0f, 0.0f)),
        MoveBy::create(0.04f, Vec2(6.0f, 0.0f)),
        nullptr));
}

void EntityView::playAttackLunge() {
    runAction(Sequence::create(
        EaseOut::create(MoveBy::create(0.12f, Vec2(-40.0f, 0.0f)), 2.0f),
        EaseIn::create(MoveBy::create(0.18f, Vec2(40.0f, 0.0f)), 2.0f),
        nullptr));
}

Rect EntityView::worldBounds() const {
    const Vec2 pos = getPosition();
    return Rect(pos.x - 105.0f, pos.y - _spriteHeight * 0.5f,
                210.0f, _spriteHeight);
}
