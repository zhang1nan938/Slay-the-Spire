#include "scene/RestScene.h"

#include <algorithm>
#include <string>

#include "content/CardDatabase.h"
#include "content/RunRules.h"
#include "scene/RunProgress.h"
#include "scene/SceneRouter.h"
#include "ui/Art.h"
#include "ui/CardView.h"
#include "ui/Theme.h"
#include "ui/Toast.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {
const int kPerPage = 5;
}

Scene* RestScene::createScene() {
    return RestScene::create();
}

bool RestScene::init() {
    if (!BaseScene::init()) return false;
    buildBackground();
    buildMain();
    return true;
}

void RestScene::buildBackground() {
    if (Sprite* bg = Art::cover("art/map/bg_map.png", _visible)) {
        addChild(bg, -90);
    }
    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.55f));
    addChild(veil, -80);
}

void RestScene::buildMain() {
    RunProgress& progress = runProgress();
    _upgradable.clear();
    for (size_t i = 0; i < progress.deck.size(); ++i) {
        if (i < progress.upgraded.size() && progress.upgraded[i]) continue;
        if (content::isCardUpgradable(progress.deck[i])) {
            _upgradable.push_back(static_cast<int>(i));
        }
    }

    _mainLayer = Node::create();
    addChild(_mainLayer, 10);

    Label* title = Theme::labelOutline("休 息 处", 44.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 3);
    title->setPosition(P(640.0f, 630.0f));
    _mainLayer->addChild(title, 1);

    Label* subtitle = Theme::label("火光渐暖。选择休息回复生命，或在篝火旁锻造一张牌。",
                                   15.0f, Theme::TEXT_DIM);
    subtitle->setPosition(P(640.0f, 590.0f));
    _mainLayer->addChild(subtitle, 1);

    _hpLabel = Theme::label("生命 " + std::to_string(progress.health) + " / " +
                                std::to_string(progress.maxHealth),
                            18.0f, Theme::HP);
    _hpLabel->setPosition(P(640.0f, 548.0f));
    _mainLayer->addChild(_hpLabel, 1);

    Node* panel = Theme::panel(Size(720.0f, 250.0f), 18.0f,
                               Color4F(0.06f, 0.07f, 0.09f, 0.95f),
                               Theme::withAlpha(Theme::GOLD, 0.45f), 2.0f);
    panel->setPosition(P(640.0f, 350.0f));
    _mainLayer->addChild(panel, 2);

    UiButton* restButton = UiButton::create("休息", Size(220.0f, 64.0f),
                                            UiButton::Style::Primary, [this]() { rest(); });
    restButton->setPosition(P(470.0f, 360.0f));
    _mainLayer->addChild(restButton, 3);

    Label* healHint = Theme::label("回复最大生命的 30%", 13.0f, Theme::TEXT_DIM);
    healHint->setPosition(P(470.0f, 305.0f));
    _mainLayer->addChild(healHint, 3);

    UiButton* forgeButton = UiButton::create("锻造", Size(220.0f, 64.0f),
                                             UiButton::Style::Ghost, [this]() { buildForge(); });
    forgeButton->setPosition(P(810.0f, 360.0f));
    forgeButton->setEnabled(!_upgradable.empty());
    _mainLayer->addChild(forgeButton, 3);

    Label* forgeHint = Theme::label(_upgradable.empty() ? "没有可升级的牌" : "选择一张牌升级",
                                    13.0f, Theme::TEXT_DIM);
    forgeHint->setPosition(P(810.0f, 305.0f));
    _mainLayer->addChild(forgeHint, 3);

    UiButton* back = UiButton::create("返回地图", Size(160.0f, 44.0f), UiButton::Style::Ghost,
                                      []() { SceneRouter::get().gotoMap(); });
    back->setPosition(P(640.0f, 130.0f));
    _mainLayer->addChild(back, 3);
}

void RestScene::rest() {
    RunProgress& progress = runProgress();
    progress.health = content::healthAfterRest(progress.health, progress.maxHealth);
    SceneRouter::get().gotoMap();
}

void RestScene::buildForge() {
    if (_upgradable.empty()) {
        Toast::show(this, "没有可升级的牌");
        return;
    }
    if (_mainLayer != nullptr) _mainLayer->setVisible(false);
    if (_forgeLayer == nullptr) {
        _forgeLayer = Node::create();
        addChild(_forgeLayer, 20);
    }
    _page = 0;
    _forgeLayer->setVisible(true);
    refreshForge();
}

void RestScene::refreshForge() {
    if (_forgeLayer == nullptr) return;
    _forgeLayer->removeAllChildren();
    _forgeCards.clear();

    const int total = static_cast<int>(_upgradable.size());
    const int pages = (std::max)(1, (total + kPerPage - 1) / kPerPage);
    _page = (std::max)(0, (std::min)(_page, pages - 1));

    Label* title = Theme::labelOutline("锻 造", 40.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 3);
    title->setPosition(P(640.0f, 650.0f));
    _forgeLayer->addChild(title, 1);

    Label* subtitle = Theme::label("选择一张牌永久升级（本局有效）", 15.0f, Theme::TEXT_DIM);
    subtitle->setPosition(P(640.0f, 608.0f));
    _forgeLayer->addChild(subtitle, 1);

    const int begin = _page * kPerPage;
    const int end = (std::min)(total, begin + kPerPage);
    const int visible = end - begin;
    RunProgress& progress = runProgress();
    for (int k = 0; k < visible; ++k) {
        const int deckIndex = _upgradable[begin + k];
        const battle::Card* definition = content::findCard(progress.deck[deckIndex]);
        if (definition == nullptr) continue;
        CardView* view = CardView::create(*definition, deckIndex,
                                          [this, deckIndex](int) { forge(deckIndex); });
        view->setScale(0.95f);
        view->setBasePosition(P(640.0f + (k - (visible - 1) * 0.5f) * 176.0f, 350.0f));
        _forgeLayer->addChild(view, 2);
        _forgeCards.push_back(view);
    }

    _pageLabel = Theme::label("第 " + std::to_string(_page + 1) + " / " +
                                  std::to_string(pages) + " 页",
                              14.0f, Theme::TEXT_MAIN);
    _pageLabel->setPosition(P(640.0f, 170.0f));
    _forgeLayer->addChild(_pageLabel, 3);

    UiButton* prev = UiButton::create("上一页", Size(140.0f, 40.0f), UiButton::Style::Ghost,
                                      [this]() {
                                          if (_page > 0) {
                                              --_page;
                                              refreshForge();
                                          }
                                      });
    prev->setPosition(P(430.0f, 170.0f));
    prev->setEnabled(_page > 0);
    _forgeLayer->addChild(prev, 3);

    UiButton* next = UiButton::create("下一页", Size(140.0f, 40.0f), UiButton::Style::Ghost,
                                      [this]() {
                                          const int pages2 = (std::max)(1,
                                              (static_cast<int>(_upgradable.size()) + kPerPage - 1) / kPerPage);
                                          if (_page + 1 < pages2) {
                                              ++_page;
                                              refreshForge();
                                          }
                                      });
    next->setPosition(P(850.0f, 170.0f));
    next->setEnabled(_page + 1 < pages);
    _forgeLayer->addChild(next, 3);

    UiButton* cancel = UiButton::create("返回", Size(140.0f, 44.0f), UiButton::Style::Ghost,
                                        [this]() {
                                            _forgeLayer->setVisible(false);
                                            if (_mainLayer != nullptr) _mainLayer->setVisible(true);
                                        });
    cancel->setPosition(P(640.0f, 90.0f));
    _forgeLayer->addChild(cancel, 3);
}

void RestScene::forge(int deckIndex) {
    RunProgress& progress = runProgress();
    if (deckIndex < 0 || deckIndex >= static_cast<int>(progress.upgraded.size())) return;
    progress.upgraded[deckIndex] = true;
    SceneRouter::get().gotoMap();
}
