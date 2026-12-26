#include "scene/DeckScene.h"

#include <algorithm>
#include <string>

#include "content/CardDatabase.h"
#include "scene/RunProgress.h"
#include "scene/SceneRouter.h"
#include "ui/Art.h"
#include "ui/CardView.h"
#include "ui/Theme.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {
const int kPerPage = 5;
}

Scene* DeckScene::createScene() {
    return DeckScene::create();
}

bool DeckScene::init() {
    if (!BaseScene::init()) return false;
    buildBackground();

    RunProgress& progress = runProgress();

    Label* title = Theme::labelOutline("当前牌组（" + std::to_string(progress.deck.size()) + "）",
                                       34.0f, Theme::GOLD, Color4F(0.0f, 0.0f, 0.0f, 0.9f), 2);
    title->setPosition(P(640.0f, 650.0f));
    addChild(title, 10);

    Label* hint = Theme::label("带“已升级”标记的牌在战斗中会使用升级后的费用/效果。",
                               14.0f, Theme::TEXT_DIM);
    hint->setPosition(P(640.0f, 608.0f));
    addChild(hint, 10);

    _cardLayer = Node::create();
    addChild(_cardLayer, 5);

    _pageLabel = Theme::label("", 14.0f, Theme::TEXT_MAIN);
    _pageLabel->setPosition(P(640.0f, 150.0f));
    addChild(_pageLabel, 10);

    UiButton* prev = UiButton::create("上一页", Size(140.0f, 40.0f), UiButton::Style::Ghost,
                                      [this]() { changePage(-1); });
    prev->setPosition(P(430.0f, 150.0f));
    addChild(prev, 10);

    UiButton* next = UiButton::create("下一页", Size(140.0f, 40.0f), UiButton::Style::Ghost,
                                      [this]() { changePage(1); });
    next->setPosition(P(850.0f, 150.0f));
    addChild(next, 10);

    UiButton* back = UiButton::create("返回地图", Size(180.0f, 46.0f), UiButton::Style::Primary,
                                      []() { SceneRouter::get().gotoMap(); });
    back->setPosition(P(640.0f, 80.0f));
    addChild(back, 10);

    refresh();
    return true;
}

void DeckScene::buildBackground() {
    if (Sprite* bg = Art::cover("art/map/bg_map.png", _visible)) {
        addChild(bg, -90);
    }
    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.55f));
    addChild(veil, -80);
}

void DeckScene::changePage(int delta) {
    const RunProgress& progress = runProgress();
    const int pages = (std::max)(1, (static_cast<int>(progress.deck.size()) + kPerPage - 1) / kPerPage);
    const int next = (std::max)(0, (std::min)(_page + delta, pages - 1));
    if (next != _page) {
        _page = next;
        refresh();
    }
}

void DeckScene::refresh() {
    if (_cardLayer == nullptr) return;
    _cardLayer->removeAllChildren();

    RunProgress& progress = runProgress();
    const int total = static_cast<int>(progress.deck.size());
    const int pages = (std::max)(1, (total + kPerPage - 1) / kPerPage);
    _page = (std::max)(0, (std::min)(_page, pages - 1));

    if (_pageLabel != nullptr) {
        _pageLabel->setString("第 " + std::to_string(_page + 1) + " / " +
                              std::to_string(pages) + " 页");
    }

    const int begin = _page * kPerPage;
    const int end = (std::min)(total, begin + kPerPage);
    const int visible = end - begin;
    for (int k = 0; k < visible; ++k) {
        const size_t index = static_cast<size_t>(begin + k);
        const battle::Card* definition = content::findCard(progress.deck[index]);
        if (definition == nullptr) continue;
        const Vec2 pos(640.0f + (k - (visible - 1) * 0.5f) * 176.0f, 360.0f);

        CardView* view = CardView::create(*definition, static_cast<int>(index), [](int) {});
        view->setScale(0.95f);
        view->setBasePosition(pos);
        _cardLayer->addChild(view, 2);

        const bool upgraded = index < progress.upgraded.size() && progress.upgraded[index];
        if (upgraded) {
            Label* badge = Theme::label("已升级", 14.0f, Color4F(0.63f, 0.98f, 0.71f, 1.0f));
            badge->setPosition(pos + Vec2(0.0f, 158.0f));
            _cardLayer->addChild(badge, 4);
        }
    }
}
