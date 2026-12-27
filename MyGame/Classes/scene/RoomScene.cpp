#include "scene/RoomScene.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

#include "battle/Card.h"
#include "content/CardDatabase.h"
#include "content/RelicDefinition.h"
#include "scene/CharacterPresets.h"
#include "scene/MapNodeView.h"
#include "scene/MapViewData.h"
#include "scene/SceneRouter.h"
#include "ui/Art.h"
#include "ui/CardText.h"
#include "ui/CardView.h"
#include "ui/EntityView.h"
#include "ui/Theme.h"
#include "ui/Toast.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {

Color4F panelFill() {
    return Color4F(0.071f, 0.082f, 0.107f, 1.0f);
}

Color3B rgb(const Color4F& color) {
    return Color3B(static_cast<GLubyte>(color.r * 255.0f),
                   static_cast<GLubyte>(color.g * 255.0f),
                   static_cast<GLubyte>(color.b * 255.0f));
}

void addPanel(Node* parent, const Vec2& center, const Size& size) {
    Node* panel = Theme::panel(size, 16.0f, panelFill(),
                               Color4F(0.32f, 0.28f, 0.21f, 1.0f), 1.0f);
    panel->setPosition(center);
    parent->addChild(panel);
}

Label* addLabel(Node* parent, const std::string& text, float size,
                const Color4F& color, const Vec2& position,
                const Vec2& anchor = Vec2(0.5f, 0.5f)) {
    Label* label = Theme::label(text, size, color);
    label->setAnchorPoint(anchor);
    label->setPosition(position);
    parent->addChild(label, 3);
    return label;
}

std::string phaseText(net::Phase phase) {
    switch (phase) {
        case net::Phase::Lobby: return "等待队员";
        case net::Phase::Map: return "地图探索";
        case net::Phase::Fighting: return "战斗进行中";
        case net::Phase::CardReward: return "选择卡牌奖励";
        case net::Phase::RelicReward: return "选择遗物";
        case net::Phase::Rest: return "休息处";
        case net::Phase::Won: return "远征胜利";
        case net::Phase::Lost: return "远征失败";
    }
    return "联机房间";
}

std::string linkText(net::Link link) {
    switch (link) {
        case net::Link::Offline: return "尚未连接";
        case net::Link::Listening: return "房间已创建 · 等待队友加入";
        case net::Link::Connecting: return "正在连接房主…";
        case net::Link::Online: return "两名队员已连接";
        case net::Link::Disconnected: return "连接已断开";
    }
    return "联机状态未知";
}

bool isLobbyLink(net::Link link) {
    return link == net::Link::Online;
}

float mapNodeRadius(MapNodeType type) {
    if (type == MapNodeType::Boss) return 55.0f;
    if (type == MapNodeType::Elite) return 38.0f;
    return 34.0f;
}

Vec2 shrinkMapEdge(Vec2 from, Vec2 to, float fromRadius, float toRadius) {
    Vec2 dir = to - from;
    const float len = dir.length();
    if (len <= 0.001f) return from;
    dir = dir / len;
    return from + dir * std::min(len * 0.45f, fromRadius + toRadius);
}

const net::MapNodeView* findRoomNode(const net::RoomState& state, int id) {
    for (const auto& node : state.map) {
        if (node.id == id) return &node;
    }
    return nullptr;
}

std::string heroPortraitPath(int hero) {
    return hero == 1 ? "art/characters/sukuna.png"
                     : "art/characters/milk_dragon.png";
}

std::vector<StatusView> enemyStatusViews(const net::EnemyView& enemy) {
    std::vector<StatusView> statuses;
    if (enemy.strength > 0) statuses.push_back({battle::StatusKind::Strength, enemy.strength});
    if (enemy.vulnerable > 0) statuses.push_back({battle::StatusKind::Vulnerable, enemy.vulnerable});
    if (enemy.weak > 0) statuses.push_back({battle::StatusKind::Weak, enemy.weak});
    if (enemy.poison > 0) statuses.push_back({battle::StatusKind::Poison, enemy.poison});
    if (enemy.burn > 0) statuses.push_back({battle::StatusKind::Burn, enemy.burn});
    if (enemy.dust > 0) statuses.push_back({battle::StatusKind::Dust, enemy.dust});
    if (enemy.platedArmor > 0) statuses.push_back({battle::StatusKind::PlatedArmor, enemy.platedArmor});
    if (enemy.intangible > 0) statuses.push_back({battle::StatusKind::Intangible, enemy.intangible});
    return statuses;
}

std::vector<StatusView> playerStatusViews(const net::PlayerView& player) {
    std::vector<StatusView> statuses;
    if (player.strength > 0) statuses.push_back({battle::StatusKind::Strength, player.strength});
    if (player.dexterity > 0) statuses.push_back({battle::StatusKind::Dexterity, player.dexterity});
    if (player.vulnerable > 0) statuses.push_back({battle::StatusKind::Vulnerable, player.vulnerable});
    if (player.weak > 0) statuses.push_back({battle::StatusKind::Weak, player.weak});
    if (player.poison > 0) statuses.push_back({battle::StatusKind::Poison, player.poison});
    if (player.burn > 0) statuses.push_back({battle::StatusKind::Burn, player.burn});
    if (player.dust > 0) statuses.push_back({battle::StatusKind::Dust, player.dust});
    if (player.platedArmor > 0) statuses.push_back({battle::StatusKind::PlatedArmor, player.platedArmor});
    if (player.intangible > 0) statuses.push_back({battle::StatusKind::Intangible, player.intangible});
    return statuses;
}

battle::StanceKind stanceFromInt(int stance) {
    if (stance == 1) return battle::StanceKind::Calm;
    if (stance == 2) return battle::StanceKind::Wrath;
    if (stance == 3) return battle::StanceKind::Divinity;
    return battle::StanceKind::None;
}

std::string relicNames(const std::vector<std::string>& relics) {
    if (relics.empty()) return "无";
    std::ostringstream out;
    for (std::size_t i = 0; i < relics.size(); ++i) {
        if (i > 0) out << "、";
        const content::RelicDefinition* relic = content::findRelic(relics[i]);
        out << (relic != nullptr ? relic->name : relics[i]);
    }
    return out.str();
}

}  // namespace

Scene* RoomScene::createScene() {
    return RoomScene::create();
}

bool RoomScene::init() {
    if (!BaseScene::init()) {
        return false;
    }

    buildBackground();
    buildHeader();
    buildLobby();
    buildMapView();
    buildBattle();
    buildRewardView();
    _mapView->setVisible(false);
    _battle->setVisible(false);
    _rewardView->setVisible(false);
    _lastLink = _sync.link();

    auto keyboardListener = EventListenerKeyboard::create();
    keyboardListener->onKeyReleased = [this](EventKeyboard::KeyCode code, Event*) {
        onKeyReleased(code);
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboardListener, this);

    auto mouseListener = EventListenerMouse::create();
    mouseListener->onMouseScroll = [this](EventMouse* event) {
        if (_sync.state().phase != net::Phase::Map || _mapScrollLayer == nullptr) return;
        float contentTop = 0.0f;
        for (const auto& node : _sync.state().map) {
            contentTop = (std::max)(contentTop, static_cast<float>(node.y) + 70.0f);
        }
        const float minScroll = (std::min)(0.0f, (_visible.height - 100.0f) - (contentTop + 40.0f));
        _mapScrollY = (std::max)(minScroll, (std::min)(0.0f,
            _mapScrollY + event->getScrollY() * 70.0f));
        _mapScrollLayer->setPositionY(_mapScrollY);
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouseListener, this);

    scheduleUpdate();
    refresh();
    return true;
}

void RoomScene::buildBackground() {
    if (Sprite* background = Art::cover("art/menu/bg_menu.jpg", _visible)) {
        background->setColor(Color3B(200, 195, 190));
        background->setOpacity(188);
        addChild(background, -90);
    }

    DrawNode* veil = DrawNode::create();
    Theme::drawGradient(veil, Rect(0.0f, 0.0f, _visible.width, _visible.height),
                        Color4F(0.025f, 0.031f, 0.045f, 0.63f),
                        Color4F(0.025f, 0.031f, 0.045f, 0.38f), 32);
    addChild(veil, -80);
}

void RoomScene::buildHeader() {
    DrawNode* bar = DrawNode::create();
    Theme::drawRoundedRect(bar, Rect(20.0f, 640.0f, _visible.width - 40.0f, 62.0f),
                           14.0f, Color4F(0.025f, 0.030f, 0.042f, 0.94f));
    Theme::drawRoundedBorder(bar, Rect(20.0f, 640.0f, _visible.width - 40.0f, 62.0f),
                             14.0f, Theme::withAlpha(Theme::GOLD, 0.40f), 1.0f);
    addChild(bar, 1);

    Label* title = addLabel(this, "双人远征  ·  局域网合作", 23.0f,
                            Theme::GOLD_LIGHT, P(54.0f, 671.0f), Vec2(0.0f, 0.5f));
    title->enableOutline(Color4B(8, 9, 12, 200), 1);
    _linkLabel = addLabel(this, "", 17.0f, Theme::TEXT_DIM, P(640.0f, 671.0f));
    _messageLabel = addLabel(this, "", 14.0f, Theme::TEXT_MAIN, P(640.0f, 27.0f));

    UiButton* back = UiButton::create("返回菜单", Size(125.0f, 38.0f),
                                      UiButton::Style::Ghost,
                                      [this]() { onBackToMenu(); });
    back->setPosition(P(1174.0f, 671.0f));
    addChild(back, 5);
}

void RoomScene::buildLobby() {
    _lobby = Node::create();
    addChild(_lobby, 2);

    addPanel(_lobby, P(393.0f, 430.0f), Size(710.0f, 380.0f));
    addPanel(_lobby, P(1002.0f, 430.0f), Size(440.0f, 380.0f));

    addLabel(_lobby, "远征队伍", 19.0f, Theme::GOLD_LIGHT, P(393.0f, 585.0f));
    addLabel(_lobby, "创建或加入房间", 19.0f, Theme::GOLD_LIGHT, P(1002.0f, 585.0f));

    for (int player = 0; player < 2; ++player) {
        const float x = player == 0 ? 225.0f : 562.0f;
        addPanel(_lobby, P(x, 484.0f), Size(310.0f, 120.0f));
        _seatLabels[player] = addLabel(_lobby, "", 16.0f, Theme::GOLD_LIGHT,
                                       P(x - 130.0f, 515.0f), Vec2(0.0f, 0.5f));
        _heroLabels[player] = addLabel(_lobby, "", 14.0f, Theme::TEXT_MAIN,
                                       P(x - 130.0f, 474.0f), Vec2(0.0f, 0.5f));
        _heroLabels[player]->setDimensions(271.0f, 55.0f);
        _heroLabels[player]->setHorizontalAlignment(TextHAlignment::LEFT);
        _heroLabels[player]->setVerticalAlignment(TextVAlignment::CENTER);
    }

    addLabel(_lobby, "选择你的角色", 14.0f, Theme::TEXT_DIM, P(393.0f, 400.0f));
    _heroButtons[0] = UiButton::create(net::heroName(0), Size(195.0f, 42.0f),
                                       UiButton::Style::Ghost,
                                       [this]() { onSelectHero(0); });
    _heroButtons[0]->setPosition(P(292.0f, 356.0f));
    _lobby->addChild(_heroButtons[0]);
    _heroButtons[1] = UiButton::create(net::heroName(1), Size(195.0f, 42.0f),
                                       UiButton::Style::Ghost,
                                       [this]() { onSelectHero(1); });
    _heroButtons[1]->setPosition(P(494.0f, 356.0f));
    _lobby->addChild(_heroButtons[1]);

    _readyButton = UiButton::create("准备就绪", Size(195.0f, 46.0f),
                                    UiButton::Style::Primary,
                                    [this]() { onToggleReady(); });
    _readyButton->setPosition(P(292.0f, 296.0f));
    _readyButton->setName("RoomScene.Ready");
    _lobby->addChild(_readyButton);

    _startButton = UiButton::create("房主开始", Size(195.0f, 46.0f),
                                    UiButton::Style::Primary,
                                    [this]() { onStartBattle(); });
    _startButton->setPosition(P(494.0f, 296.0f));
    _startButton->setName("RoomScene.Start");
    _lobby->addChild(_startButton);

    _ipButton = UiButton::create("", Size(365.0f, 48.0f),
                                 UiButton::Style::Ghost,
                                 [this]() {
                                     if (!_editingIp && _ip == "127.0.0.1") _ip.clear();
                                     _editingIp = true;
                                     _ipButton->setText("正在输入  ·  " + _ip);
                                     refreshLinkStatus();
                                 });
    _ipButton->setPosition(P(1002.0f, 520.0f));
    _ipButton->setName("RoomScene.IpInput");
    _lobby->addChild(_ipButton);

    _portButton = UiButton::create("", Size(365.0f, 42.0f),
                                   UiButton::Style::Ghost,
                                   [this]() {
                                       _editingPort = true;
                                       _portButton->setText("正在输入端口  ·  " + _port);
                                   });
    _portButton->setPosition(P(1002.0f, 470.0f));
    _portButton->setName("RoomScene.PortInput");
    _lobby->addChild(_portButton);

    _createButton = UiButton::create("创建房间", Size(365.0f, 48.0f),
                                     UiButton::Style::Primary,
                                     [this]() { onCreateRoom(); });
    _createButton->setPosition(P(1002.0f, 408.0f));
    _createButton->setName("RoomScene.CreateRoom");
    _lobby->addChild(_createButton);

    _joinButton = UiButton::create("加入房间", Size(365.0f, 48.0f),
                                   UiButton::Style::Ghost,
                                   [this]() { onJoinRoom(); });
    _joinButton->setPosition(P(1002.0f, 348.0f));
    _joinButton->setName("RoomScene.JoinRoom");
    _lobby->addChild(_joinButton);

    _leaveButton = UiButton::create("离开房间", Size(365.0f, 42.0f),
                                    UiButton::Style::Danger,
                                    [this]() { onLeaveRoom(); });
    _leaveButton->setPosition(P(1002.0f, 288.0f));
    _lobby->addChild(_leaveButton);

    addLabel(_lobby, "同机双开用 127.0.0.1，异机输入房主的局域网 IP",
             14.0f, Theme::TEXT_DIM, P(1002.0f, 230.0f));
    addPanel(_lobby, P(630, 147), Size(1184, 128));
    addLabel(_lobby, "双人远征    合作规则", 23, Theme::GOLD_LIGHT, P(110, 170), Vec2(0, 0.5f));
    addLabel(_lobby, "两名玩家各选一名角色，牌组与生命独立；沿地图逐层推进，任一队员倒下则远征失败。", 16,
             Theme::TEXT_MAIN, P(110, 123), Vec2(0, 0.5f));
    addLabel(_lobby, "房主创建房间，队友输入地址加入。\n双方选角并准备后，由房主开始远征。", 16,
             Theme::TEXT_DIM, P(850, 147), Vec2(0, 0.5f));
    _campaignLabel = addLabel(_lobby, "", 22.0f, Theme::GOLD_LIGHT, P(640.0f, 585.0f));
}

void RoomScene::buildMapView() {
    _mapView = Node::create();
    addChild(_mapView, 0);

    if (Sprite* background = Art::cover("art/map/bg_map.png", _visible)) {
        background->setColor(Color3B(175, 170, 160));
        background->setOpacity(210);
        _mapView->addChild(background, -90);
    }
    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.30f));
    _mapView->addChild(veil, -80);

    _mapScrollLayer = Node::create();
    _mapView->addChild(_mapScrollLayer, 1);
    _mapInfoLabel = addLabel(_mapView, "", 13.0f, Theme::TEXT_MAIN,
                             P(640.0f, 56.0f));
    _mapInfoLabel->setDimensions(1120.0f, 34.0f);
    _mapInfoLabel->setHorizontalAlignment(TextHAlignment::CENTER);

    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->setSwallowTouches(false);
    touchListener->onTouchBegan = [](Touch*, Event*) { return true; };
    touchListener->onTouchEnded = [this](Touch* touch, Event*) {
        if (_sync.state().phase != net::Phase::Map) return;
        const Vec2 location = touch->getLocation();
        for (MapNodeView* view : _mapNodeViews) {
            if (view == nullptr || view->state() != MapNodeView::State::Reachable) continue;
            const Vec2 center = view->convertToWorldSpace(Vec2::ZERO);
            if (location.distance(center) <= view->radius() + 12.0f) {
                onMapNodeClicked(view->nodeId());
                return;
            }
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchListener, this);
}

void RoomScene::buildBattle() {
    _battle = Node::create();
    addChild(_battle, 2);

    if (Sprite* bg = Art::cover("art/battle/bg_battle.jpg", _visible)) {
        _battle->addChild(bg, -90);
    }
    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.32f));
    _battle->addChild(veil, -70);

    for (int player = 0; player < 2; ++player) {
        const float x = player == 0 ? 244.0f : 673.0f;
        addPanel(_battle, P(x, 555.0f), Size(411.0f, 138.0f));
        _playerLabels[player] = addLabel(_battle, "", 13.0f, Theme::TEXT_MAIN,
                                         P(player == 0 ? 146.0f : 574.0f, 610.0f), Vec2(0.0f, 1.0f));
        _playerLabels[player]->setDimensions(292.0f, 116.0f);
        _playerLabels[player]->setHorizontalAlignment(TextHAlignment::LEFT);
        _playerLabels[player]->setVerticalAlignment(TextVAlignment::TOP);
    }

    _enemyLayer = Node::create();
    _battle->addChild(_enemyLayer, 8);

    addPanel(_battle, P(1073.0f, 378.0f), Size(354.0f, 492.0f));
    addLabel(_battle, "战斗记录", 17.0f, Theme::GOLD_LIGHT, P(1073.0f, 589.0f));
    _logLabel = addLabel(_battle, "", 12.0f, Theme::TEXT_MAIN,
                         P(915.0f, 552.0f), Vec2(0.0f, 1.0f));
    _logLabel->setDimensions(316.0f, 390.0f);
    _logLabel->setHorizontalAlignment(TextHAlignment::LEFT);
    _logLabel->setVerticalAlignment(TextVAlignment::TOP);

    _turnLabel = addLabel(_battle, "", 14.0f, Theme::TEXT_DIM, P(640.0f, 622.0f));
    _enemyStatusLabel = addLabel(_battle, "", 13.0f, Theme::TEXT_MAIN, P(640.0f, 600.0f));
    _handHint = addLabel(_battle, "", 14.0f, Theme::TEXT_MAIN, P(640.0f, 272.0f));

    _endTurnButton = UiButton::create("结束回合", Size(180.0f, 42.0f),
                                      UiButton::Style::Primary,
                                      [this]() { onEndTurn(); });
    _endTurnButton->setPosition(P(1095.0f, 78.0f));
    _endTurnButton->setName("RoomScene.EndTurn");
    _battle->addChild(_endTurnButton, 30);

    UiButton* leave = UiButton::create("离开房间", Size(160.0f, 36.0f),
                                       UiButton::Style::Danger,
                                       [this]() { onLeaveRoom(); });
    leave->setPosition(P(1095.0f, 122.0f));
    _battle->addChild(leave, 30);

    _result = addLabel(_battle, "", 38, Theme::GOLD_LIGHT, P(640, 470));
    _result->enableOutline(Color4B::BLACK, 2);
    _result->setLocalZOrder(60);
    _summary = addLabel(_battle, "", 18, Theme::TEXT_MAIN, P(640, 405));
    _summary->setLocalZOrder(60);
    _summary->setDimensions(800.0f, 60.0f);
    _summary->setHorizontalAlignment(TextHAlignment::CENTER);

    auto enemyTouch = EventListenerTouchOneByOne::create();
    enemyTouch->setSwallowTouches(false);
    enemyTouch->onTouchBegan = [](Touch*, Event*) { return true; };
    enemyTouch->onTouchEnded = [this](Touch* touch, Event*) {
        if (_sync.state().phase != net::Phase::Fighting || _selectedHand < 0) return;
        const Vec2 location = touch->getLocation();
        for (std::size_t i = 0; i < _enemyViews.size(); ++i) {
            if (_enemyViews[i] != nullptr &&
                _enemyViews[i]->worldBounds().containsPoint(location)) {
                onEnemyClicked(static_cast<int>(i));
                return;
            }
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(enemyTouch, this);

    _battle->setVisible(false);
}

void RoomScene::buildRewardView() {
    _rewardView = Node::create();
    addChild(_rewardView, 2);
    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.62f));
    _rewardView->addChild(veil, 0);
    addPanel(_rewardView, P(640.0f, 400.0f), Size(960.0f, 430.0f));
    _rewardTitle = addLabel(_rewardView, "", 34.0f, Theme::GOLD_LIGHT, P(640.0f, 582.0f));
    _rewardTitle->enableOutline(Color4B::BLACK, 2);
    _rewardSubtitle = addLabel(_rewardView, "", 15.0f, Theme::TEXT_DIM, P(640.0f, 540.0f));
    _rewardSubtitle->setDimensions(880.0f, 40.0f);
    _rewardSubtitle->setHorizontalAlignment(TextHAlignment::CENTER);
    _rewardContent = Node::create();
    _rewardView->addChild(_rewardContent, 5);
}

void RoomScene::update(float) {
    _sync.poll();
    const net::Link link = _sync.link();
    const net::RoomState& state = _sync.state();
    const std::string message = _sync.message();
    const bool pending = _sync.pending();
    if (link != _lastLink || state.revision != _lastRevision ||
        message != _lastMessage || pending != _lastPending) {
        if (state.revision != _lastRevision) _selectedHand = -1;
        _lastLink = link;
        _lastRevision = state.revision;
        _lastMessage = message;
        _lastPending = pending;
        if (link == net::Link::Online && !_sentInitialHero) {
            _sentInitialHero = _sync.selectHero(_selectedHero);
        }
        refresh();
    }
}

void RoomScene::refresh() {
    const net::RoomState& state = _sync.state();
    const net::Link link = _sync.link();
    const net::Phase phase = state.phase;
    _lobby->setVisible(phase == net::Phase::Lobby);
    _mapView->setVisible(phase == net::Phase::Map);
    _battle->setVisible(phase == net::Phase::Fighting ||
                        phase == net::Phase::Won || phase == net::Phase::Lost);
    _rewardView->setVisible(phase == net::Phase::CardReward ||
                            phase == net::Phase::RelicReward ||
                            phase == net::Phase::Rest);
    // 离开战斗/奖励界面时清掉旧的 CardView/UiButton，避免隐藏节点仍拦截地图点击。
    if (phase != net::Phase::Fighting) {
        for (CardView* view : _handViews) {
            if (view != nullptr) view->removeFromParentAndCleanup(true);
        }
        _handViews.clear();
    }
    if (phase != net::Phase::CardReward && phase != net::Phase::RelicReward &&
        phase != net::Phase::Rest) {
        if (_rewardContent != nullptr) _rewardContent->removeAllChildren();
        _rewardCardViews.clear();
        _campaignButtons.clear();
    }
    if (phase != net::Phase::Map) {
        for (UiButton* button : _mapButtons) {
            if (button != nullptr) button->removeFromParentAndCleanup(true);
        }
        _mapButtons.clear();
    }
    refreshLinkStatus();

    if (phase == net::Phase::Lobby) {
        const int seat = link == net::Link::Online ? _sync.seat() :
                         link == net::Link::Listening ? 0 : -1;
        for (int player = 0; player < 2; ++player) {
            std::string slot = player == seat ? "队员 " + std::to_string(player + 1) + "  ·  你" :
                               "队员 " + std::to_string(player + 1);
            if (link == net::Link::Offline && player == 0) slot += "  ·  本机预选";
            if (link != net::Link::Online && player == 1) slot += "  ·  等待加入";
            if (link == net::Link::Online && state.players[player].ready) slot += "  ·  已准备";
            _seatLabels[player]->setString(slot);
            if (player == 1 && link != net::Link::Online) {
                _heroLabels[player]->setString("等待队友加入后选择角色");
            } else {
                const int hero = player == seat || (link == net::Link::Offline && player == 0)
                                     ? _selectedHero : state.players[player].hero;
                _heroLabels[player]->setString(net::heroName(hero) + "  ·  " +
                                               net::heroDescription(hero));
            }
        }

        const bool online = isLobbyLink(link);
        const int localSeat = online ? _sync.seat() : 0;
        const bool localReady = online && state.players[localSeat].ready;
        _heroButtons[0]->setText(net::heroName(0) + (_selectedHero == 0 ? "  ·  已选择" : ""));
        _heroButtons[1]->setText(net::heroName(1) + (_selectedHero == 1 ? "  ·  已选择" : ""));
        const bool waitingForAck = _sync.pending();
        _heroButtons[0]->setEnabled((!online || !localReady) && !waitingForAck);
        _heroButtons[1]->setEnabled((!online || !localReady) && !waitingForAck);
        _readyButton->setEnabled(online && !waitingForAck);
        _readyButton->setText(localReady ? "取消准备" : "准备就绪");
        const bool bothReady = online && state.players[0].ready && state.players[1].ready;
        _startButton->setEnabled(bothReady && _sync.seat() == 0 && !waitingForAck);
        _startButton->setText(_sync.seat() == 0 ? "开始合作远征" : "等待房主开始");
        if (link == net::Link::Listening || (online && _sync.seat() == 0)) {
            _ipButton->setText(online ? "房主  ·  队友已加入" : "用 ipconfig 查看本机 IPv4");
        } else {
            _ipButton->setText((_editingIp ? "正在输入  ·  " : "房主 IPv4  ·  ") + _ip);
        }
        if (!_editingPort) _portButton->setText("端口  ·  " + _port);
        _ipButton->setEnabled(link == net::Link::Offline || link == net::Link::Disconnected);
        _portButton->setEnabled(link == net::Link::Offline || link == net::Link::Disconnected);
        _createButton->setEnabled(link == net::Link::Offline || link == net::Link::Disconnected);
        _joinButton->setEnabled(link == net::Link::Offline || link == net::Link::Disconnected);
        _leaveButton->setEnabled(link != net::Link::Offline);
    } else if (phase == net::Phase::Map) {
        refreshMap();
    } else if (phase == net::Phase::Fighting ||
               phase == net::Phase::Won || phase == net::Phase::Lost) {
        refreshBattle();
    } else {
        refreshRewards();
    }

    const std::string message = _sync.message();
    if (!message.empty()) {
        _messageLabel->setString(message);
        _messageLabel->setColor(rgb(link == net::Link::Disconnected
                                        ? Theme::DANGER : Theme::GOLD_LIGHT));
    } else {
        _messageLabel->setString(phase == net::Phase::Lobby
                                     ? "按 Esc 返回菜单    /    TCP 9527"
                                     : phaseText(phase));
        _messageLabel->setColor(rgb(Theme::TEXT_FAINT));
    }
}

void RoomScene::refreshMap() {
    if (_mapScrollLayer == nullptr) return;
    for (UiButton* button : _mapButtons) {
        if (button != nullptr) button->removeFromParentAndCleanup(true);
    }
    _mapButtons.clear();
    _mapScrollLayer->removeAllChildren();
    _mapNodeViews.clear();

    const auto& state = _sync.state();
    DrawNode* edges = DrawNode::create();
    _mapScrollLayer->addChild(edges, 0);

    const auto typeOf = [](const net::MapNodeView& node) {
        return static_cast<MapNodeType>(node.type);
    };
    const float startX = 640.0f;
    const float startY = 60.0f;
    DrawNode* startNode = DrawNode::create();
    startNode->drawSolidCircle(P(startX, startY), 14.0f, 0.0f, 32,
                               Theme::withAlpha(Theme::GOLD, 0.12f));
    startNode->drawSolidCircle(P(startX, startY), 5.0f, 0.0f, 24, Theme::GOLD);
    _mapScrollLayer->addChild(startNode, 1);
    Label* startLabel = Theme::label("起点", 13.0f, Theme::withAlpha(Theme::TEXT_MAIN, 0.75f));
    startLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
    startLabel->setPosition(P(startX + 24.0f, startY));
    _mapScrollLayer->addChild(startLabel, 1);

    for (int id : state.mapOptions) {
        const net::MapNodeView* target = findRoomNode(state, id);
        if (!target) continue;
        const Vec2 from = P(startX, startY);
        const Vec2 to = P(static_cast<float>(target->x), static_cast<float>(target->y));
        Theme::drawDashedLine(edges,
            shrinkMapEdge(from, to, 15.0f, mapNodeRadius(typeOf(*target))),
            shrinkMapEdge(to, from, mapNodeRadius(typeOf(*target)), 15.0f),
            9.0f, 7.0f, 1.7f, Theme::withAlpha(Theme::GOLD, 0.52f));
    }

    for (const auto& node : state.map) {
        const MapNodeType type = typeOf(node);
        const Vec2 from = P(static_cast<float>(node.x), static_cast<float>(node.y));
        for (int nextId : node.next) {
            const net::MapNodeView* target = findRoomNode(state, nextId);
            if (!target) continue;
            const MapNodeType targetType = typeOf(*target);
            const Vec2 to = P(static_cast<float>(target->x), static_cast<float>(target->y));
            const bool fromVisited = std::find(state.mapVisited.begin(), state.mapVisited.end(),
                                               node.id) != state.mapVisited.end();
            const bool toVisited = std::find(state.mapVisited.begin(), state.mapVisited.end(),
                                             nextId) != state.mapVisited.end();
            const bool preview = std::find(state.mapOptions.begin(), state.mapOptions.end(),
                                           nextId) != state.mapOptions.end();
            const Color4F color = (fromVisited && toVisited)
                ? Theme::withAlpha(Theme::GOLD, 0.98f)
                : (preview ? Theme::withAlpha(Theme::GOLD, 0.68f)
                           : Theme::withAlpha(Theme::GOLD, 0.26f));
            Theme::drawDashedLine(edges,
                shrinkMapEdge(from, to, mapNodeRadius(type), mapNodeRadius(targetType)),
                shrinkMapEdge(to, from, mapNodeRadius(targetType), mapNodeRadius(type)),
                9.0f, 7.0f, (fromVisited && toVisited) ? 2.4f : 1.7f, color);
        }
    }

    for (const auto& node : state.map) {
        const MapNodeType type = typeOf(node);
        MapNodeData data;
        data.id = node.id;
        data.type = type;
        data.pos = Vec2(static_cast<float>(node.x), static_cast<float>(node.y));
        data.next = node.next;
        MapNodeView* view = MapNodeView::create(data, mapNodeRadius(type));
        if (view == nullptr) continue;
        view->setPosition(P(data.pos.x, data.pos.y));
        const bool visited = std::find(state.mapVisited.begin(), state.mapVisited.end(),
                                       node.id) != state.mapVisited.end();
        const bool reachable = std::find(state.mapOptions.begin(), state.mapOptions.end(),
                                         node.id) != state.mapOptions.end();
        view->setState(visited ? MapNodeView::State::Visited :
                       (reachable ? MapNodeView::State::Reachable
                                  : MapNodeView::State::Locked));
        _mapScrollLayer->addChild(view, 2);
        _mapNodeViews.push_back(view);
    }

    const net::MapNodeView* current = findRoomNode(state, state.mapCurrent);
    DrawNode* marker = DrawNode::create();
    Vec2 points[4] = {Vec2(0.0f, 10.0f), Vec2(7.0f, 0.0f),
                      Vec2(0.0f, -10.0f), Vec2(-7.0f, 0.0f)};
    marker->drawSolidPoly(points, 4, Theme::GOLD);
    const float markerX = current ? static_cast<float>(current->x) : startX;
    const float markerY = current ? static_cast<float>(current->y) + mapNodeRadius(typeOf(*current)) + 26.0f
                                  : startY + 30.0f;
    marker->setPosition(P(markerX, markerY));
    _mapScrollLayer->addChild(marker, 4);

    float contentTop = 0.0f;
    for (const auto& node : state.map) {
        contentTop = (std::max)(contentTop, static_cast<float>(node.y) + 70.0f);
    }
    const float minScroll = (std::min)(0.0f, (_visible.height - 100.0f) - (contentTop + 40.0f));
    if (state.mapCurrent >= 0 && current != nullptr) {
        const float targetY = static_cast<float>(current->y) +
                              mapNodeRadius(typeOf(*current)) + 30.0f;
        _mapScrollY = 360.0f - targetY;
    } else {
        _mapScrollY = 0.0f;
    }
    _mapScrollY = (std::max)(minScroll, (std::min)(0.0f, _mapScrollY));
    _mapScrollLayer->setPositionY(_mapScrollY);

    const net::PlayerView& p0 = state.players[0];
    const net::PlayerView& p1 = state.players[1];
    std::ostringstream info;
    info << "房主 " << net::heroName(p0.hero) << " " << p0.hp << "/" << p0.maxHp
         << " HP · 遗物 " << relicNames(p0.relics)
         << "    队友 " << net::heroName(p1.hero) << " " << p1.hp << "/" << p1.maxHp
         << " HP · 遗物 " << relicNames(p1.relics);
    if (_sync.seat() == 0) {
        info << "    滚轮上下查看 · 点击金色节点前进";
    } else {
        info << "    等待房主选择路线";
    }
    _mapInfoLabel->setString(info.str());

    const char* typeNames[] = {"普通战斗", "精英战斗", "休息", "宝箱", "首领"};
    const bool canChoose = _sync.link() == net::Link::Online &&
                           _sync.seat() == 0 && !_sync.pending();
    const int optionCount = static_cast<int>(state.mapOptions.size());
    const float spacing = 148.0f;
    const float buttonStartX = 640.0f - spacing * (optionCount - 1) * 0.5f;
    for (int i = 0; i < optionCount; ++i) {
        const net::MapNodeView* node = findRoomNode(state, state.mapOptions[i]);
        if (node == nullptr) continue;
        const int nodeId = node->id;
        const std::string text = std::string("进入 · ") +
            typeNames[(std::max)(0, (std::min)(4, node->type))];
        UiButton* button = UiButton::create(text, Size(138.0f, 40.0f),
            UiButton::Style::Primary, [this, nodeId]() {
                onMapNodeClicked(nodeId);
            });
        button->setPosition(P(buttonStartX + spacing * i, 614.0f));
        button->setEnabled(canChoose);
        _mapView->addChild(button, 10);
        _mapButtons.push_back(button);
    }
}

void RoomScene::refreshBattle() {
    if (_battle == nullptr) return;
    const auto& state = _sync.state();
    const int seat = _sync.seat();
    const bool ongoing = state.phase == net::Phase::Fighting;

    for (int player = 0; player < 2; ++player) {
        const net::PlayerView& view = state.players[player];
        if (_playerPortraits[player] != nullptr) {
            _playerPortraits[player]->removeFromParentAndCleanup(true);
            _playerPortraits[player] = nullptr;
        }
        if (Sprite* portrait = Art::sprite(heroPortraitPath(view.hero))) {
            const Size size = portrait->getContentSize();
            const float scale = 112.0f / (std::max)(1.0f, size.height);
            portrait->setScale(scale);
            portrait->setAnchorPoint(Vec2(0.5f, 0.5f));
            portrait->setPosition(P(player == 0 ? 94.0f : 523.0f, 555.0f));
            _battle->addChild(portrait, 4);
            _playerPortraits[player] = portrait;
        }
        std::ostringstream line;
        line << (player == 0 ? "房主" : "队友") << " · " << net::heroName(view.hero)
             << "  " << view.hp << " / " << view.maxHp << " HP  护盾 " << view.block
             << "  能量 " << view.energy << "  抽牌 " << view.draw
             << "  弃牌 " << view.discard
             << (ongoing && state.active == player ? "  ▶ 行动中" : "")
             << "\n遗物：" << relicNames(view.relics)
             << "\n状态：" << view.status;
        _playerLabels[player]->setString(line.str());
        _playerLabels[player]->setColor(state.active == player
            ? Color3B(247, 221, 151) : Color3B(225, 226, 229));
    }

    if (_enemyLayer != nullptr) {
        _enemyLayer->removeAllChildren();
        _enemyViews.clear();
    }
    const int enemyCount = static_cast<int>(state.enemies.size());
    for (int i = 0; i < enemyCount; ++i) {
        const net::EnemyView& enemy = state.enemies[static_cast<std::size_t>(i)];
        const bool boss = enemy.id == "boss_bear" || enemy.id == "boss_gojo";
        const float height = boss ? 190.0f : 150.0f;
        float x = 700.0f;
        if (enemyCount == 1) x = 690.0f;
        else if (enemyCount == 2) x = i == 0 ? 590.0f : 790.0f;
        else x = 500.0f + i * 180.0f;
        EntityView* view = EntityView::create(enemyPortrait(enemy.id), enemy.name,
                                              height, false);
        if (view == nullptr) continue;
        view->setPosition(P(x, boss ? 365.0f : 380.0f));
        EntityViewData data;
        data.name = enemy.name;
        data.health = enemy.hp;
        data.maxHealth = enemy.maxHp;
        data.block = enemy.block;
        data.alive = enemy.alive;
        data.statuses = enemyStatusViews(enemy);
        data.intent.valid = enemy.intentValid && enemy.alive;
        data.intent.attacking = enemy.intentAttacking;
        data.intent.text = enemy.intent;
        view->setData(data);
        _enemyLayer->addChild(view, 8);
        _enemyViews.push_back(view);
    }

    std::string activeName;
    if (state.phase == net::Phase::Fighting) {
        activeName = state.active == seat ? "轮到你行动" :
                     (state.active == 0 ? "房主行动" : "队友行动");
    }
    std::ostringstream turn;
    turn << "第 " << state.round << " 回合  ·  你是"
         << (seat == 0 ? "房主" : "队友")
         << (activeName.empty() ? "  ·  " + phaseText(state.phase)
                                : "  ·  " + activeName);
    if (seat >= 0 && seat < 2) {
        const net::PlayerView& local = state.players[seat];
        turn << "  ·  你的能量 " << local.energy
             << "  ·  抽牌 " << local.draw << "  ·  弃牌 " << local.discard;
    }
    _turnLabel->setString(turn.str());
    _enemyStatusLabel->setString("");

    std::ostringstream log;
    for (std::size_t i = 0; i < state.log.size(); ++i) {
        if (i != 0) log << "\n";
        log << state.log[i];
    }
    _logLabel->setString(log.str());

    const bool localTurn = ongoing && seat >= 0 && seat < 2 &&
                           state.active == seat && _sync.link() == net::Link::Online &&
                           !_sync.pending();
    _endTurnButton->setVisible(ongoing);
    _endTurnButton->setEnabled(localTurn);
    _handHint->setVisible(ongoing);
    _handHint->setString(localTurn
        ? "你的手牌 · 点击卡牌，需要目标时再点击敌人"
        : (ongoing ? "等待另一名玩家行动" : ""));
    _result->setVisible(!ongoing);
    _summary->setVisible(!ongoing);
    _result->setString(state.phase == net::Phase::Won ? "远征胜利" : "远征失败");
    _summary->setString(state.phase == net::Phase::Won
        ? "你们击败了最终首领，完成了本次远征。离开房间即可重新组队。"
        : "一名队员倒下了。离开房间，重新选择角色后再挑战吧。");

    if (ongoing) refreshCards();
    else {
        for (CardView* view : _handViews) {
            if (view != nullptr) view->removeFromParentAndCleanup(true);
        }
        _handViews.clear();
    }
}

void RoomScene::refreshCards() {
    for (CardView* view : _handViews) {
        if (view != nullptr) view->removeFromParentAndCleanup(true);
    }
    _handViews.clear();

    const net::RoomState& state = _sync.state();
    const int seat = _sync.seat();
    if (seat < 0 || seat > 1 || state.phase != net::Phase::Fighting) return;
    const auto& hand = state.players[seat].hand;
    if (hand.empty()) return;

    const bool localTurn = state.active == seat && _sync.link() == net::Link::Online &&
                           !_sync.pending();
    const int count = static_cast<int>(hand.size());
    const float spacing = (std::min)(108.0f, 980.0f / (std::max)(1, count));
    const float total = spacing * (count - 1);
    const float half = (count - 1) * 0.5f;
    for (int i = 0; i < count; ++i) {
        const net::HandCard& handCard = hand[static_cast<std::size_t>(i)];
        const battle::Card* definition = content::findCard(handCard.id);
        if (definition == nullptr) continue;
        CardView* view = CardView::create(*definition, i,
                                          [this](int index) { onCardClicked(index); },
                                          handCard.upgraded);
        view->setActualCost(handCard.cost);
        view->setPlayable(localTurn && handCard.playable);
        view->setScale(0.66f);
        const float x = 640.0f - total * 0.5f + spacing * i;
        const float normalized = half > 0.0f
            ? std::abs(static_cast<float>(i) - half) / half : 0.0f;
        const float y = 132.0f + (1.0f - normalized) * 12.0f;
        const float angle = (static_cast<float>(i) - half) *
                            (std::min)(4.0f, 18.0f / (std::max)(1, count - 1));
        view->setRotation(angle);
        view->setBaseZOrder(20 + i);
        view->setBasePosition(P(x, y));
        _battle->addChild(view, 20 + i);
        _handViews.push_back(view);
    }
    if (_selectedHand >= 0 && _selectedHand < static_cast<int>(_handViews.size())) {
        _handViews[_selectedHand]->setSelected(true);
    }
}

void RoomScene::refreshRewards() {
    if (_rewardContent == nullptr) return;
    _rewardContent->removeAllChildren();
    _campaignButtons.clear();
    _rewardCardViews.clear();
    const auto& state = _sync.state();
    const int seat = _sync.seat();
    const bool pending = _sync.pending();

    if (state.phase == net::Phase::CardReward && seat >= 0 && seat < 2) {
        const auto& player = state.players[seat];
        _rewardTitle->setString("战斗奖励 · 选择一张卡牌");
        _rewardSubtitle->setString(player.rewardChosen
            ? "你已选择，等待另一名队员完成奖励选择。"
            : "点击一张卡牌加入你的牌组，或跳过本次奖励。");
        const auto& rewards = player.cardRewards;
        for (std::size_t i = 0; i < rewards.size(); ++i) {
            const battle::Card* card = content::findCard(rewards[i]);
            if (card == nullptr) continue;
            CardView* view = CardView::create(*card, static_cast<int>(i),
                [this, i](int) { onChooseCardReward(static_cast<int>(i)); },
                false);
            view->setScale(1.05f);
            view->setBaseZOrder(10 + static_cast<int>(i));
            view->setBasePosition(P(400.0f + static_cast<float>(i) * 240.0f, 360.0f));
            view->setPlayable(!player.rewardChosen && !pending);
            _rewardContent->addChild(view, 10 + static_cast<int>(i));
            _rewardCardViews.push_back(view);
        }
        UiButton* skip = UiButton::create("跳过奖励", Size(180.0f, 46.0f),
            UiButton::Style::Ghost, [this]() { onSkipCardReward(); });
        skip->setPosition(P(640.0f, 205.0f));
        skip->setEnabled(!player.rewardChosen && !pending);
        _rewardContent->addChild(skip, 10);
        _campaignButtons.push_back(skip);
    } else if (state.phase == net::Phase::RelicReward) {
        const bool choosing = state.rewardChooser == seat;
        _rewardTitle->setString("宝 箱 · 选择一件遗物");
        _rewardSubtitle->setString(choosing
            ? "选择一件普通遗物加入你的遗物栏。"
            : "等待另一名队员选择遗物。");
        for (std::size_t i = 0; i < state.relicRewards.size(); ++i) {
            const content::RelicDefinition* relic =
                content::findRelic(state.relicRewards[i]);
            const std::string name = relic != nullptr ? relic->name : state.relicRewards[i];
            UiButton* button = UiButton::create(name, Size(300.0f, 64.0f),
                UiButton::Style::Primary, [this, i]() {
                    onChooseRelicReward(static_cast<int>(i));
                });
            button->setPosition(P(520.0f + static_cast<float>(i) * 240.0f, 380.0f));
            button->setEnabled(choosing && !pending);
            _rewardContent->addChild(button, 10);
            _campaignButtons.push_back(button);
            if (relic != nullptr) {
                Label* desc = Theme::label(relic->description, 12.0f, Theme::TEXT_DIM);
                desc->setDimensions(260.0f, 60.0f);
                desc->setHorizontalAlignment(TextHAlignment::CENTER);
                desc->setVerticalAlignment(TextVAlignment::TOP);
                desc->setPosition(P(520.0f + static_cast<float>(i) * 240.0f, 300.0f));
                _rewardContent->addChild(desc, 10);
            }
        }
        if (state.relicRewards.empty()) {
            Label* empty = Theme::label("没有可获得的普通遗物。", 20.0f, Theme::TEXT_DIM);
            empty->setPosition(P(640.0f, 360.0f));
            _rewardContent->addChild(empty, 10);
            UiButton* cont = UiButton::create("继续前进", Size(190.0f, 48.0f),
                UiButton::Style::Primary, [this]() { onContinueRoom(); });
            cont->setPosition(P(640.0f, 220.0f));
            cont->setEnabled(seat == 0 && !pending);
            _rewardContent->addChild(cont, 10);
            _campaignButtons.push_back(cont);
        }
    } else if (state.phase == net::Phase::Rest) {
        _rewardTitle->setString("休 息 处");
        _rewardSubtitle->setString("两名队员在篝火旁休整，各自回复了最大生命的 30%。");
        std::ostringstream hp;
        hp << "房主 " << net::heroName(state.players[0].hero) << "  "
           << state.players[0].hp << " / " << state.players[0].maxHp << " HP"
           << "        队友 " << net::heroName(state.players[1].hero) << "  "
           << state.players[1].hp << " / " << state.players[1].maxHp << " HP";
        Label* hpLabel = Theme::label(hp.str(), 20.0f, Theme::TEXT_MAIN);
        hpLabel->setPosition(P(640.0f, 380.0f));
        _rewardContent->addChild(hpLabel, 10);
        UiButton* cont = UiButton::create("继续前进", Size(200.0f, 52.0f),
            UiButton::Style::Primary, [this]() { onContinueRoom(); });
        cont->setPosition(P(640.0f, 260.0f));
        cont->setEnabled((seat == 0 || seat == 1) && !pending);
        _rewardContent->addChild(cont, 10);
        _campaignButtons.push_back(cont);
    }
}

void RoomScene::refreshLinkStatus() {
    if (_linkLabel != nullptr) {
        _linkLabel->setString(linkText(_sync.link()));
        _linkLabel->setColor(rgb(_sync.link() == net::Link::Online
                                     ? Theme::GOLD_LIGHT : Theme::TEXT_DIM));
    }
}

void RoomScene::showMessage(const std::string& text) {
    if (!text.empty()) Toast::show(this, text, 2.4f);
}

void RoomScene::onCreateRoom() {
    _editingIp = false;
    _editingPort = false;
    _sentInitialHero = false;
    const unsigned long value = std::strtoul(_port.c_str(), nullptr, 10);
    if (value < 1 || value > 65535) {
        showMessage("端口必须是 1 到 65535。请输入有效端口。");
        return;
    }
    if (!_sync.host(static_cast<unsigned short>(value))) {
        showMessage(_sync.message().empty() ? "创建房间失败，请检查端口。" : _sync.message());
    }
    refresh();
}

void RoomScene::onJoinRoom() {
    _editingIp = false;
    _editingPort = false;
    _sentInitialHero = false;
    if (_ip.empty()) {
        showMessage("请输入房主电脑的 IPv4 地址。");
        return;
    }
    const unsigned long value = std::strtoul(_port.c_str(), nullptr, 10);
    if (value < 1 || value > 65535) {
        showMessage("端口必须是 1 到 65535。请输入有效端口。");
        return;
    }
    if (!_sync.join(_ip, static_cast<unsigned short>(value))) {
        showMessage(_sync.message().empty() ? "连接失败，请检查 IP 与防火墙。" : _sync.message());
    }
    refresh();
}

void RoomScene::onSelectHero(int hero) {
    if (hero < 0 || hero > 1) return;
    _selectedHero = hero;
    if (_sync.link() == net::Link::Online) {
        _sentInitialHero = _sync.selectHero(hero);
        if (!_sentInitialHero) showMessage(_sync.message());
    }
    refresh();
}

void RoomScene::onToggleReady() {
    if (_sync.link() != net::Link::Online) return;
    const int seat = _sync.seat();
    const bool next = !_sync.state().players[seat].ready;
    if (!_sync.ready(next)) showMessage(_sync.message());
    refresh();
}

void RoomScene::onStartBattle() {
    if (_sync.seat() != 0) {
        showMessage("请等待房主开始远征。");
        return;
    }
    if (!_sync.start()) showMessage(_sync.message());
    refresh();
}

void RoomScene::onLeaveRoom() {
    _sync.leave();
    _editingIp = false;
    _sentInitialHero = false;
    _lastRevision = -1;
    showMessage("已离开房间。");
    refresh();
}

void RoomScene::onBackToMenu() {
    _sync.leave();
    _editingIp = false;
    SceneRouter::get().gotoMainMenu();
}

void RoomScene::onMapNodeClicked(int nodeId) {
    if (_sync.state().phase != net::Phase::Map) return;
    if (_sync.seat() != 0) {
        showMessage("等待房主选择路线。");
        return;
    }
    if (!_sync.chooseMapNode(nodeId)) {
        showMessage(_sync.message().empty() ? "这个节点现在不能进入。" : _sync.message());
        return;
    }
    refresh();
}

void RoomScene::onCardClicked(int handIndex) {
    _selectedHand = -1;
    if (_lastRevision != _sync.state().revision || _sync.pending()) return;
    const net::RoomState& state = _sync.state();
    const int seat = _sync.seat();
    if (seat < 0 || seat > 1 || state.phase != net::Phase::Fighting ||
        state.active != seat) return;
    const auto& hand = state.players[seat].hand;
    if (handIndex < 0 || static_cast<std::size_t>(handIndex) >= hand.size()) return;
    const net::HandCard& handCard = hand[static_cast<std::size_t>(handIndex)];
    if (!handCard.playable || state.players[seat].energy < handCard.cost) {
        showMessage("这张牌现在无法打出。");
        return;
    }
    const battle::Card* card = content::findCard(handCard.id);
    if (card != nullptr && CardText::needsTarget(*card)) {
        int target = -1;
        for (std::size_t i = 0; i < state.enemies.size(); ++i) {
            if (state.enemies[i].alive) {
                target = static_cast<int>(i);
                break;
            }
        }
        if (state.enemies.size() > 1 && target >= 0) {
            _selectedHand = handIndex;
            for (std::size_t i = 0; i < _handViews.size(); ++i) {
                _handViews[i]->setSelected(static_cast<int>(i) == handIndex);
            }
            showMessage("请选择目标敌人。");
            return;
        }
        if (target < 0) {
            showMessage("没有可以攻击的敌人。");
            return;
        }
        if (!_sync.play(handIndex, target)) {
            showMessage(_sync.message().empty() ? "这张牌现在无法打出。" : _sync.message());
        }
        return;
    }
    if (!_sync.play(handIndex, 0)) {
        showMessage(_sync.message().empty() ? "这张牌现在无法打出。" : _sync.message());
    }
}

void RoomScene::onEnemyClicked(int enemyIndex) {
    if (_selectedHand < 0) return;
    if (_sync.state().phase != net::Phase::Fighting) return;
    if (enemyIndex < 0 ||
        static_cast<std::size_t>(enemyIndex) >= _sync.state().enemies.size()) return;
    if (!_sync.state().enemies[static_cast<std::size_t>(enemyIndex)].alive) return;
    const int handIndex = _selectedHand;
    _selectedHand = -1;
    if (!_sync.play(handIndex, enemyIndex)) {
        showMessage(_sync.message().empty() ? "这张牌现在无法打出。" : _sync.message());
    }
}

void RoomScene::onEndTurn() {
    if (!_sync.endTurn()) {
        showMessage(_sync.message().empty() ? "现在无法结束回合。" : _sync.message());
        return;
    }
    refresh();
}

void RoomScene::onContinueRoom() {
    if (!_sync.continueRoom()) {
        showMessage(_sync.message());
        return;
    }
    refresh();
}

void RoomScene::onChooseCardReward(int index) {
    if (!_sync.chooseCardReward(index)) showMessage(_sync.message());
    refresh();
}

void RoomScene::onSkipCardReward() {
    if (!_sync.skipCardReward()) showMessage(_sync.message());
    refresh();
}

void RoomScene::onChooseRelicReward(int index) {
    if (!_sync.chooseRelicReward(index)) showMessage(_sync.message());
    refresh();
}

void RoomScene::onKeyReleased(EventKeyboard::KeyCode code) {
    const int key = static_cast<int>(code);
    if (_editingIp || _editingPort) {
        if (key == static_cast<int>(EventKeyboard::KeyCode::KEY_ESCAPE) ||
            key == static_cast<int>(EventKeyboard::KeyCode::KEY_ENTER) ||
            key == static_cast<int>(EventKeyboard::KeyCode::KEY_KP_ENTER)) {
            _editingIp = false;
            _editingPort = false;
            if (_ip.empty()) _ip = "127.0.0.1";
            _ipButton->setText("房主 IPv4  ·  " + _ip);
            _portButton->setText("端口  ·  " + _port);
            return;
        }
        std::string& editing = _editingPort ? _port : _ip;
        if (code == EventKeyboard::KeyCode::KEY_DELETE) {
            editing.clear();
        } else if (key == static_cast<int>(EventKeyboard::KeyCode::KEY_BACKSPACE)) {
            if (!editing.empty()) editing.pop_back();
        } else if (key >= static_cast<int>(EventKeyboard::KeyCode::KEY_0) &&
                   key <= static_cast<int>(EventKeyboard::KeyCode::KEY_9)) {
            const std::size_t limit = _editingPort ? 5 : 15;
            if (editing.size() < limit) {
                editing.push_back(static_cast<char>('0' + key -
                    static_cast<int>(EventKeyboard::KeyCode::KEY_0)));
            }
        } else if (!_editingPort &&
                   key == static_cast<int>(EventKeyboard::KeyCode::KEY_PERIOD) &&
                   editing.size() < 15) {
            editing.push_back('.');
        }
        if (_editingPort) _portButton->setText("正在输入端口  ·  " + _port);
        else _ipButton->setText("正在输入  ·  " + _ip);
        return;
    }

    if (code == EventKeyboard::KeyCode::KEY_ESCAPE) {
        onBackToMenu();
    }
}
