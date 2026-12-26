#include "scene/CharacterSelectScene.h"

#include <map>
#include <sstream>

#include "content/CardDatabase.h"
#include "scene/CharacterPresets.h"
#include "scene/RunProgress.h"
#include "scene/SceneRouter.h"
#include "ui/Art.h"
#include "ui/Theme.h"
#include "ui/Toast.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {

const Size kCardSize(430.0f, 520.0f);

std::string deckSummary(const std::vector<std::string>& deck) {
    std::map<std::string, int> counts;
    std::vector<std::string> order;
    for (const auto& id : deck) {
        if (counts.find(id) == counts.end()) order.push_back(id);
        counts[id] += 1;
    }

    std::ostringstream out;
    for (size_t i = 0; i < order.size(); ++i) {
        if (i > 0) out << " · ";
        const battle::Card* card = content::findCard(order[i]);
        out << (card ? card->name : order[i]);
        if (counts[order[i]] > 1) out << "×" << counts[order[i]];
    }
    return out.str();
}

}  // namespace

Scene* CharacterSelectScene::createScene() {
    return CharacterSelectScene::create();
}

bool CharacterSelectScene::init() {
    if (!BaseScene::init()) return false;

    buildBackground();
    buildCards();
    buildFooter();
    refreshSelection();
    return true;
}

void CharacterSelectScene::buildBackground() {
    if (Sprite* bg = Art::cover("art/menu/bg_menu.jpg", _visible)) {
        addChild(bg, -90);
    }

    DrawNode* shade = DrawNode::create();
    Theme::drawGradient(shade, Rect(0.0f, 0.0f, _visible.width, 260.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.70f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f), 24);
    Theme::drawGradient(shade, Rect(0.0f, _visible.height - 200.0f, _visible.width, 200.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.60f), 20);
    addChild(shade, -80);

    Label* title = Theme::labelOutline("选择你的角色", 40.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 3);
    title->setPosition(P(640.0f, 654.0f));
    addChild(title, 10);

    Label* subtitle = Theme::labelOutline("两位行者，两种打法：先选人，再进入试炼。", 15.0f,
                                          Theme::withAlpha(Theme::TEXT_MAIN, 0.92f),
                                          Color4F(0.0f, 0.0f, 0.0f, 0.9f), 2);
    subtitle->setPosition(P(640.0f, 616.0f));
    addChild(subtitle, 10);
}

void CharacterSelectScene::buildCards() {
    const auto& presets = characterPresets();
    if (presets.empty()) return;

    const float xs[2] = {390.0f, 890.0f};
    for (size_t i = 0; i < presets.size() && i < 2; ++i) {
        Node* card = makeCharacterCard(static_cast<int>(i), P(xs[i], 320.0f));
        addChild(card, 10);
        _cards.push_back(card);
    }
}

Node* CharacterSelectScene::makeCharacterCard(int index, const Vec2& position) {
    const auto& preset = characterPresets()[index];

    Node* card = Node::create();
    card->setContentSize(kCardSize);
    card->setPosition(position);

    DrawNode* bg = DrawNode::create();
    card->addChild(bg, 0);
    _cardBackgrounds.push_back(bg);

    if (Sprite* portrait = Art::sprite(preset.portrait)) {
        const Size size = portrait->getContentSize();
        const float scale = std::min(360.0f / size.width, 300.0f / size.height);
        portrait->setScale(scale);
        portrait->setPosition(Vec2(0.0f, 112.0f));
        card->addChild(portrait, 1);
    }

    Label* name = Theme::label(preset.name, 28.0f, Theme::TEXT_MAIN);
    name->setPosition(Vec2(0.0f, -62.0f));
    card->addChild(name, 2);

    Label* title = Theme::label(preset.title, 13.0f, Theme::withAlpha(preset.accent, 0.9f));
    title->setPosition(Vec2(0.0f, -88.0f));
    card->addChild(title, 2);

    Label* hp = Theme::label("生命 " + std::to_string(preset.maxHealth), 15.0f, Theme::HP);
    hp->setPosition(Vec2(0.0f, -112.0f));
    card->addChild(hp, 2);

    Label* mechanic = Theme::label(preset.mechanic, 12.0f, Theme::TEXT_DIM);
    mechanic->setWidth(360.0f);
    mechanic->setAlignment(TextHAlignment::CENTER);
    mechanic->setPosition(Vec2(0.0f, -140.0f));
    card->addChild(mechanic, 2);

    Label* deck = Theme::label("初始牌组：\n" + deckSummary(preset.deck), 11.0f,
                               Theme::withAlpha(Theme::TEXT_MAIN, 0.62f));
    deck->setWidth(370.0f);
    deck->setAlignment(TextHAlignment::CENTER);
    deck->setPosition(Vec2(0.0f, -192.0f));
    card->addChild(deck, 2);

    auto listener = EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);
    listener->onTouchBegan = [card](Touch* touch, Event*) {
        const Vec2 local = card->convertToNodeSpace(touch->getLocation());
        return Rect(-kCardSize.width * 0.5f, -kCardSize.height * 0.5f,
                    kCardSize.width, kCardSize.height).containsPoint(local);
    };
    listener->onTouchEnded = [this, card, index](Touch* touch, Event*) {
        const Vec2 local = card->convertToNodeSpace(touch->getLocation());
        if (Rect(-kCardSize.width * 0.5f, -kCardSize.height * 0.5f,
                 kCardSize.width, kCardSize.height).containsPoint(local)) {
            selectCharacter(index);
        }
    };
    card->getEventDispatcher()->addEventListenerWithSceneGraphPriority(listener, card);
    return card;
}

void CharacterSelectScene::buildFooter() {
    UiButton* back = UiButton::create("返回", Size(104.0f, 40.0f), UiButton::Style::Ghost,
                                      []() { SceneRouter::get().gotoMainMenu(); });
    back->setPosition(P(78.0f, 694.0f));
    addChild(back, 20);

    _startButton = UiButton::create("开始战斗", Size(240.0f, 56.0f),
                                    UiButton::Style::Primary, [this]() { startBattle(); });
    _startButton->setPosition(P(640.0f, 78.0f));
    addChild(_startButton, 20);
    _startButton->setEnabled(false);
}

void CharacterSelectScene::selectCharacter(int index) {
    _selected = index;
    refreshSelection();
}

void CharacterSelectScene::refreshSelection() {
    for (size_t i = 0; i < _cardBackgrounds.size(); ++i) {
        DrawNode* bg = _cardBackgrounds[i];
        const bool selected = (static_cast<int>(i) == _selected);
        bg->clear();
        const Color4F border = selected ? Theme::GOLD_LIGHT : Color4F(0.30f, 0.31f, 0.36f, 1.0f);
        Theme::drawRoundedRect(bg,
                               Rect(-kCardSize.width * 0.5f, -kCardSize.height * 0.5f,
                                    kCardSize.width, kCardSize.height),
                               18.0f, border);
        Theme::drawRoundedRect(bg,
                               Rect(-kCardSize.width * 0.5f + 2.0f, -kCardSize.height * 0.5f + 2.0f,
                                    kCardSize.width - 4.0f, kCardSize.height - 4.0f),
                               16.0f, Color4F(0.045f, 0.050f, 0.062f, 0.90f));
    }
    if (_startButton != nullptr) {
        _startButton->setEnabled(_selected >= 0);
    }
}

void CharacterSelectScene::startBattle() {
    if (_selected < 0) {
        Toast::show(this, "请先选择一个角色");
        return;
    }
    const CharacterPreset& preset = characterPresets()[_selected];
    runProgress().reset(preset.id, preset.maxHealth, preset.deck, preset.relics);
    SceneRouter::get().setCharacterId(preset.id);
    SceneRouter::get().gotoMap();
}
