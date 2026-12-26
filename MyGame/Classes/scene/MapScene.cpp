#include "scene/MapScene.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "scene/MapNodeView.h"
#include "scene/RunProgress.h"
#include "scene/SceneRouter.h"
#include "app/SettingsLayer.h"
#include "ui/Art.h"
#include "ui/Theme.h"
#include "ui/Toast.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {

const float kTopBarHeight = 56.0f;
const float kBottomBarHeight = 54.0f;
const float kInfoY = 646.0f;

float nodeRadius(MapNodeType type) {
    return type == MapNodeType::Boss ? 55.0f : 34.0f;
}

Vec2 shrink(Vec2 from, Vec2 to, float fromRadius, float toRadius) {
    Vec2 dir = to - from;
    const float len = dir.length();
    if (len <= 0.001f) {
        return from;
    }
    dir = dir / len;
    const float offset = std::min(len * 0.45f, fromRadius + toRadius);
    return from + dir * offset;
}

}  // namespace

Scene* MapScene::createScene() {
    return MapScene::create();
}

bool MapScene::init() {
    if (!BaseScene::init()) {
        return false;
    }

    _map = MapViewData::demoChapter1();

    RunProgress& progress = runProgress();
    for (int id : progress.mapVisited) _visited.insert(id);
    _current = progress.mapCurrent;

    if (Sprite* background = Art::cover("art/map/bg_map.png", _visible)) {
        addChild(background, -90);
    }

    _mapLayer = Node::create();
    addChild(_mapLayer, 1);

    _edges = DrawNode::create();
    _mapLayer->addChild(_edges, 0);

    // 起点标记
    DrawNode* startNode = DrawNode::create();
    startNode->drawSolidCircle(P(_map.startPos.x, _map.startPos.y), 15.0f, 0.0f, 32,
                               Theme::withAlpha(Theme::GOLD, 0.10f));
    startNode->drawSolidCircle(P(_map.startPos.x, _map.startPos.y), 5.0f, 0.0f, 24, Theme::GOLD);
    _mapLayer->addChild(startNode, 1);

    Label* startLabel = Theme::label("起点", 13.0f, Theme::withAlpha(Theme::TEXT_MAIN, 0.75f));
    startLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
    startLabel->setPosition(P(_map.startPos.x + 24.0f, _map.startPos.y));
    _mapLayer->addChild(startLabel, 1);

    buildNodes();
    buildMarker();
    buildTopBar();
    buildBottomBar();
    refreshStates();
    refreshMarker(false);
    setInfoText(_map.chapterSubtitle);

    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->setSwallowTouches(true);
    touchListener->onTouchBegan = [](Touch*, Event*) { return true; };
    touchListener->onTouchEnded = [this](Touch* touch, Event*) {
        const Vec2 location = touch->getLocation();
        for (MapNodeView* view : _views) {
            if (view->state() != MapNodeView::State::Reachable) {
                continue;
            }
            if (location.distance(view->getPosition()) <= view->radius() + 12.0f) {
                onNodeClicked(view->nodeId());
                break;
            }
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchListener, this);

    auto mouseListener = EventListenerMouse::create();
    mouseListener->onMouseMove = [this](EventMouse* event) {
        // 3.17 的 getLocation() 会把已经翻转过的 y 再翻一次，这里必须用 getLocationInView()
        updateHover(event->getLocationInView());
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouseListener, this);

    auto keyboardListener = EventListenerKeyboard::create();
    keyboardListener->onKeyReleased = [](EventKeyboard::KeyCode code, Event*) {
        if (code == EventKeyboard::KeyCode::KEY_ESCAPE) {
            SceneRouter::get().gotoMainMenu();
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboardListener, this);

    return true;
}

void MapScene::buildNodes() {
    for (const MapNodeData& node : _map.nodes) {
        MapNodeView* view = MapNodeView::create(node, nodeRadius(node.type));
        view->setPosition(P(node.pos.x, node.pos.y));
        _mapLayer->addChild(view, 2);
        _views.push_back(view);

        view->setScale(0.0f);
        const float delay = 0.04f + (node.pos.y - 80.0f) / 560.0f * 0.32f;
        view->runAction(Sequence::create(DelayTime::create(delay),
                                         EaseBackOut::create(ScaleTo::create(0.24f, 1.0f)),
                                         nullptr));
    }
}

void MapScene::buildMarker() {
    _marker = Node::create();

    DrawNode* glow = DrawNode::create();
    glow->drawSolidCircle(Vec2::ZERO, 17.0f, 0.0f, 32, Theme::withAlpha(Theme::GOLD, 0.10f));
    glow->runAction(RepeatForever::create(Sequence::create(
        ScaleTo::create(0.9f, 1.25f),
        ScaleTo::create(0.9f, 1.0f),
        nullptr)));
    _marker->addChild(glow, 0);

    DrawNode* diamond = DrawNode::create();
    Vec2 points[4] = {Vec2(0.0f, 10.0f), Vec2(7.0f, 0.0f), Vec2(0.0f, -10.0f), Vec2(-7.0f, 0.0f)};
    diamond->drawSolidPoly(points, 4, Theme::GOLD);
    _marker->addChild(diamond, 1);

    _mapLayer->addChild(_marker, 4);
}

void MapScene::buildTopBar() {
    const float top = _visible.height;

    DrawNode* bar = DrawNode::create();
    bar->drawSolidRect(Vec2(0.0f, top - kTopBarHeight), Vec2(_visible.width, top),
                       Color4F(0.030f, 0.038f, 0.030f, 0.78f));
    bar->drawLine(Vec2(0.0f, top - kTopBarHeight), Vec2(_visible.width, top - kTopBarHeight),
                  Theme::withAlpha(Theme::GOLD, 0.30f));
    addChild(bar, 5);

    UiButton* back = UiButton::create("返回", Size(104.0f, 38.0f), UiButton::Style::Ghost,
                                      [this]() { SceneRouter::get().gotoMainMenu(); });
    back->setPosition(P(74.0f, top - 28.0f));
    addChild(back, 10);

    Label* title = Theme::labelOutline(_map.chapterTitle, 24.0f, Theme::GOLD, Color4F(0.0f, 0.0f, 0.0f, 0.85f), 2);
    title->setPosition(P(640.0f, top - 26.0f));
    addChild(title, 10);

    _progress = Theme::label("已走 0 / " + std::to_string(_map.nodes.size()), 12.0f, Theme::TEXT_DIM);
    _progress->setAnchorPoint(Vec2(0.0f, 0.5f));
    _progress->setPosition(P(146.0f, top - 28.0f));
    addChild(_progress, 10);

    UiButton* settings = UiButton::create("设置", Size(104.0f, 38.0f), UiButton::Style::Ghost, []() {
        SettingsLayer::open();
    });
    settings->setPosition(P(1206.0f, top - 28.0f));
    addChild(settings, 10);
}

void MapScene::buildBottomBar() {
    DrawNode* bar = DrawNode::create();
    bar->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, kBottomBarHeight),
                       Color4F(0.030f, 0.038f, 0.030f, 0.86f));
    bar->drawLine(Vec2(0.0f, kBottomBarHeight), Vec2(_visible.width, kBottomBarHeight),
                  Theme::withAlpha(Theme::GOLD, 0.30f));
    addChild(bar, 5);

    // 生命
    Label* hpCaption = Theme::label("生命", 13.0f, Theme::TEXT_DIM);
    hpCaption->setAnchorPoint(Vec2(0.0f, 0.5f));
    hpCaption->setPosition(P(22.0f, 27.0f));
    addChild(hpCaption, 10);

    DrawNode* hpBar = DrawNode::create();
    const RunProgress& progress = runProgress();
    const float hpRatio = progress.maxHealth > 0
        ? (std::max)(0.0f, (std::min)(1.0f, static_cast<float>(progress.health) / progress.maxHealth))
        : 0.0f;
    const Rect hpRect(64.0f + _offsetX, 20.0f, 120.0f, 14.0f);
    Theme::drawRoundedRect(hpBar, hpRect, 7.0f, Color4F(0.14f, 0.09f, 0.09f, 1.0f));
    if (hpRatio > 0.0f) {
        Theme::drawRoundedRect(hpBar, Rect(hpRect.origin.x + 2.0f, hpRect.origin.y + 2.0f,
                                           (hpRect.size.width - 4.0f) * hpRatio,
                                           hpRect.size.height - 4.0f),
                               5.0f, Theme::HP);
    }
    addChild(hpBar, 10);

    Label* hpValue = Theme::label(std::to_string(progress.health) + " / " +
                                      std::to_string(progress.maxHealth),
                                  14.0f, Theme::TEXT_MAIN);
    hpValue->setAnchorPoint(Vec2(0.0f, 0.5f));
    hpValue->setPosition(P(194.0f, 27.0f));
    addChild(hpValue, 10);

    // 金币
    DrawNode* coin = DrawNode::create();
    coin->drawSolidCircle(P(258.0f, 27.0f), 7.0f, 0.0f, 24, Theme::GOLD);
    coin->drawSolidCircle(P(258.0f, 27.0f), 3.0f, 0.0f, 24, Color4F(0.55f, 0.40f, 0.16f, 1.0f));
    addChild(coin, 10);

    Label* coinValue = Theme::label(std::to_string(progress.gold), 14.0f, Theme::TEXT_DIM);
    coinValue->setAnchorPoint(Vec2(0.0f, 0.5f));
    coinValue->setPosition(P(272.0f, 27.0f));
    addChild(coinValue, 10);

    UiButton* deck = UiButton::create("牌组 " + std::to_string(progress.deck.size()),
                                      Size(104.0f, 32.0f), UiButton::Style::Ghost, []() {
        SceneRouter::get().gotoDeck();
    });
    deck->setPosition(P(372.0f, 27.0f));
    addChild(deck, 10);

    // 遗物槽位
    Label* relicCaption = Theme::label("遗物", 13.0f, Theme::TEXT_DIM);
    relicCaption->setAnchorPoint(Vec2(0.0f, 0.5f));
    relicCaption->setPosition(P(448.0f, 27.0f));
    addChild(relicCaption, 10);

    DrawNode* slots = DrawNode::create();
    for (int i = 0; i < 3; ++i) {
        const Vec2 center = P(492.0f + i * 26.0f, 27.0f);
        slots->drawSolidCircle(center, 11.0f, 0.0f, 24, Theme::withAlpha(Theme::GOLD, 0.25f));
        slots->drawSolidCircle(center, 9.0f, 0.0f, 24, Color4F(0.09f, 0.08f, 0.06f, 1.0f));
        slots->drawLine(Vec2(center.x - 4.0f, center.y), Vec2(center.x + 4.0f, center.y), Theme::TEXT_FAINT);
    }
    addChild(slots, 10);

    Label* hint = Theme::label("选择金色虚线节点前进 · 战斗胜利后返回地图", 12.0f, Theme::TEXT_FAINT);
    hint->setAnchorPoint(Vec2(1.0f, 0.5f));
    hint->setPosition(P(1256.0f, 27.0f));
    addChild(hint, 10);
}

void MapScene::refreshStates() {
    const std::vector<int> reachable = reachableNodes();
    for (MapNodeView* view : _views) {
        const int id = view->nodeId();
        if (_visited.find(id) != _visited.end()) {
            view->setState(MapNodeView::State::Visited);
        } else if (std::find(reachable.begin(), reachable.end(), id) != reachable.end()) {
            view->setState(MapNodeView::State::Reachable);
        } else {
            view->setState(MapNodeView::State::Locked);
        }
    }

    if (_progress != nullptr) {
        _progress->setString("已走 " + std::to_string(_visited.size()) + " / " +
                             std::to_string(_map.nodes.size()));
    }

    buildEdges();
}

void MapScene::buildEdges() {
    if (_edges == nullptr) {
        return;
    }
    _edges->clear();

    auto drawEdge = [this](const Vec2& from, const Vec2& to, bool walked, bool preview) {
        const Color4F color = walked ? Theme::withAlpha(Theme::GOLD, 0.98f)
                                     : (preview ? Theme::withAlpha(Theme::GOLD, 0.68f)
                                                : Theme::withAlpha(Theme::GOLD, 0.26f));
        const float width = walked ? 2.4f : 1.7f;
        Theme::drawDashedLine(_edges, from, to, 9.0f, 7.0f, width, color);
    };

    // 起点 -> 第一层
    for (int nextId : _map.startNext) {
        if (const MapNodeData* target = _map.find(nextId)) {
            const Vec2 from = P(_map.startPos.x, _map.startPos.y);
            const Vec2 to = P(target->pos.x, target->pos.y);
            const bool walked = _visited.find(nextId) != _visited.end();
            drawEdge(shrink(from, to, 15.0f, nodeRadius(target->type)),
                     shrink(to, from, nodeRadius(target->type), 15.0f),
                     walked, false);
        }
    }

    for (const MapNodeData& node : _map.nodes) {
        const Vec2 from = P(node.pos.x, node.pos.y);
        for (int nextId : node.next) {
            const MapNodeData* target = _map.find(nextId);
            if (target == nullptr) {
                continue;
            }
            const Vec2 to = P(target->pos.x, target->pos.y);
            const bool fromVisited = _visited.find(node.id) != _visited.end();
            const bool toVisited = _visited.find(nextId) != _visited.end();
            const bool reachedEdge = fromVisited && toVisited;
            drawEdge(shrink(from, to, nodeRadius(node.type), nodeRadius(target->type)),
                     shrink(to, from, nodeRadius(target->type), nodeRadius(node.type)),
                     reachedEdge,
                     isReachable(nextId));
        }
    }
}

void MapScene::refreshMarker(bool animated) {
    if (_marker == nullptr) {
        return;
    }

    Vec2 target = P(_map.startPos.x, _map.startPos.y + 34.0f);
    if (_current >= 0) {
        if (const MapNodeData* node = _map.find(_current)) {
            target = P(node->pos.x, node->pos.y + nodeRadius(node->type) + 26.0f);
        }
    }

    if (animated) {
        _marker->runAction(EaseInOut::create(MoveTo::create(0.30f, target), 1.6f));
    } else {
        _marker->setPosition(target);
    }
}

void MapScene::onNodeClicked(int nodeId) {
    if (!isReachable(nodeId)) {
        return;
    }
    const MapNodeData* node = _map.find(nodeId);
    if (node == nullptr) {
        return;
    }

    _visited.insert(nodeId);
    _current = nodeId;
    RunProgress& progress = runProgress();
    progress.mapVisited.assign(_visited.begin(), _visited.end());
    progress.mapCurrent = _current;
    refreshStates();
    refreshMarker(true);

    switch (node->type) {
        case MapNodeType::Battle:
        case MapNodeType::Elite:
        case MapNodeType::Boss: {
            const std::string& characterId = SceneRouter::get().currentCharacterId();
            if (characterId.empty()) {
                SceneRouter::get().gotoCharacterSelect();
            } else {
                SceneRouter::get().gotoBattle(characterId);
            }
            return;
        }
        case MapNodeType::Rest:
            SceneRouter::get().gotoRest();
            return;
        case MapNodeType::Treasure:
            SceneRouter::get().gotoTreasure();
            return;
    }
    setInfoText(mapNodeDescription(node->type));
}

std::vector<int> MapScene::reachableNodes() const {
    if (_current < 0) {
        return _map.startNext;
    }
    if (const MapNodeData* node = _map.find(_current)) {
        return node->next;
    }
    return {};
}

bool MapScene::isReachable(int nodeId) const {
    const std::vector<int> reachable = reachableNodes();
    return std::find(reachable.begin(), reachable.end(), nodeId) != reachable.end();
}

void MapScene::setInfoText(const std::string& text) {
    if (_info == nullptr) {
        _info = Theme::label(text, 13.0f, Theme::withAlpha(Theme::TEXT_MAIN, 0.70f));
        _info->setAnchorPoint(Vec2(0.0f, 0.5f));
        _info->setPosition(P(24.0f, kInfoY));
        addChild(_info, 10);
        return;
    }
    _info->setString(text);
}

void MapScene::updateHover(const Vec2& worldPos) {
    int hovered = -1;
    for (MapNodeView* view : _views) {
        if (worldPos.distance(view->getPosition()) <= view->radius() + 8.0f) {
            hovered = view->nodeId();
            break;
        }
    }
    if (hovered == _hovered) {
        return;
    }
    _hovered = hovered;

    for (MapNodeView* view : _views) {
        view->setHovered(view->nodeId() == hovered);
    }

    if (hovered >= 0) {
        if (const MapNodeData* node = _map.find(hovered)) {
            setInfoText(mapNodeDescription(node->type));
        }
    } else {
        setInfoText(_map.chapterSubtitle);
    }
}
