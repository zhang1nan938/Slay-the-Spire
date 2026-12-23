#include "scene/RoomScene.h"

#include <algorithm>
#include <sstream>

#include "scene/SceneRouter.h"
#include "ui/Art.h"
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
        case net::Phase::Fighting: return "战斗进行中";
        case net::Phase::Won: return "共同胜利";
        case net::Phase::Lost: return "远征结束";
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
    buildBattle();
    _battle->setVisible(false);
    _lastLink = _sync.link();

    auto keyboardListener = EventListenerKeyboard::create();
    keyboardListener->onKeyReleased = [this](EventKeyboard::KeyCode code, Event*) {
        onKeyReleased(code);
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboardListener, this);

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

    addLabel(_lobby, "远征队伍", 19.0f, Theme::GOLD_LIGHT,
             P(393.0f, 585.0f));
    addLabel(_lobby, "创建或加入房间", 19.0f, Theme::GOLD_LIGHT,
             P(1002.0f, 585.0f));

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

    addLabel(_lobby, "选择你的角色", 14.0f, Theme::TEXT_DIM,
             P(393.0f, 400.0f));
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

    _createButton = UiButton::create("创建房间  ·  端口 9527",
                                     Size(365.0f, 48.0f), UiButton::Style::Primary,
                                     [this]() { onCreateRoom(); });
    _createButton->setPosition(P(1002.0f, 458.0f));
    _createButton->setName("RoomScene.CreateRoom");
    _lobby->addChild(_createButton);
    _joinButton = UiButton::create("加入房间", Size(365.0f, 48.0f),
                                   UiButton::Style::Ghost,
                                   [this]() { onJoinRoom(); });
    _joinButton->setPosition(P(1002.0f, 396.0f));
    _joinButton->setName("RoomScene.JoinRoom");
    _lobby->addChild(_joinButton);

    _leaveButton = UiButton::create("离开房间", Size(365.0f, 42.0f),
                                    UiButton::Style::Danger,
                                    [this]() { onLeaveRoom(); });
    _leaveButton->setPosition(P(1002.0f, 330.0f));
    _lobby->addChild(_leaveButton);

    addLabel(_lobby, "同机双开用 127.0.0.1，异机输入房主的局域网 IP",
             14.0f, Theme::TEXT_DIM, P(1002.0f, 275.0f));
    addPanel(_lobby, P(630, 147), Size(1184, 128));
    if (auto flame = Art::sprite("art/map/icon_node_boss.png")) {
        flame->setScale(92 / flame->getContentSize().height);
        flame->setPosition(P(112, 147));
        _lobby->addChild(flame, 2);
    }
    addLabel(_lobby, "本场挑战    赤纹守卫", 23, Theme::GOLD_LIGHT, P(180, 170), Vec2(0, 0.5f));
    addLabel(_lobby, "两人依次出牌，首领随后攻击全队。任一队员倒下，挑战失败。", 16,
             Theme::TEXT_MAIN, P(180, 123), Vec2(0, 0.5f));
    addLabel(_lobby, "房主创建房间，队友输入地址加入。\n双方选角并准备后，由房主开战。", 16,
             Theme::TEXT_DIM, P(850, 147), Vec2(0, 0.5f));
}

void RoomScene::buildBattle() {
    _battle = Node::create();
    addChild(_battle, 2);

    _healthBars = DrawNode::create();
    _battle->addChild(_healthBars, 2);
    for (int player = 0; player < 2; ++player) {
        const float x = player == 0 ? 244.0f : 673.0f;
        addPanel(_battle, P(x, 555.0f), Size(411.0f, 138.0f));
        _playerLabels[player] = addLabel(_battle, "", 16.0f, Theme::TEXT_MAIN,
                                         P(x - 182.0f, 565.0f), Vec2(0.0f, 0.5f));
    }

    addPanel(_battle, P(458.0f, 390.0f), Size(840.0f, 160.0f));
    if (auto flame = Art::sprite("art/map/icon_node_boss.png")) {
        flame->setScale(110 / flame->getContentSize().height);
        flame->setPosition(P(127, 390));
        _battle->addChild(flame, 2);
    }
    _enemyLabel = addLabel(_battle, "", 24.0f, Theme::GOLD_LIGHT,
                           P(503.0f, 438.0f));
    _enemyStatusLabel = addLabel(_battle, "", 15.0f, Theme::TEXT_MAIN,
                                 P(503.0f, 376.0f));
    _turnLabel = addLabel(_battle, "", 14.0f, Theme::TEXT_DIM,
                          P(503.0f, 337.0f));

    addPanel(_battle, P(1073.0f, 378.0f), Size(354.0f, 492.0f));
    addLabel(_battle, "战斗记录", 17.0f, Theme::GOLD_LIGHT,
             P(1073.0f, 589.0f));
    _logLabel = addLabel(_battle, "", 12.0f, Theme::TEXT_MAIN,
                         P(915.0f, 552.0f), Vec2(0.0f, 1.0f));
    _logLabel->setDimensions(316.0f, 390.0f);
    _logLabel->setHorizontalAlignment(TextHAlignment::LEFT);
    _logLabel->setVerticalAlignment(TextVAlignment::TOP);

    _handHint = addLabel(_battle, "你的手牌  ·  点击卡牌即可出牌（目标为首领）",
             16.0f, Theme::TEXT_MAIN, P(458.0f, 276.0f));
    _endTurnButton = UiButton::create("结束回合", Size(190.0f, 42.0f),
                                      UiButton::Style::Primary,
                                      [this]() { onEndTurn(); });
    _endTurnButton->setPosition(P(458.0f, 43.0f));
    _endTurnButton->setName("RoomScene.EndTurn");
    _battle->addChild(_endTurnButton);

    UiButton* leave = UiButton::create("离开房间", Size(145.0f, 40.0f),
                                       UiButton::Style::Danger,
                                       [this]() { onLeaveRoom(); });
    leave->setPosition(P(1073.0f, 86.0f));
    _battle->addChild(leave);
    _result = addLabel(_battle, "", 38, Theme::GOLD_LIGHT, P(458, 225));
    _result->enableOutline(Color4B::BLACK, 2);
    _summary = addLabel(_battle, "", 18, Theme::TEXT_MAIN, P(458, 150));
}

void RoomScene::update(float) {
    _sync.poll();
    const net::Link link = _sync.link();
    const net::RoomState& state = _sync.state();
    const std::string message = _sync.message();
    const bool pending = _sync.pending();
    if (link != _lastLink || state.revision != _lastRevision ||
        message != _lastMessage || pending != _lastPending) {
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
    const bool fighting = state.phase != net::Phase::Lobby;
    _lobby->setVisible(!fighting);
    _battle->setVisible(fighting);
    refreshLinkStatus();

    if (!fighting) {
        const int seat = link == net::Link::Online ? _sync.seat() :
                         link == net::Link::Listening ? 0 : -1;
        for (int player = 0; player < 2; ++player) {
            std::string slot = player == seat ? "队员 " + std::to_string(player + 1) + "  ·  你" :
                               "队员 " + std::to_string(player + 1);
            if (link == net::Link::Offline && player == 0) {
                slot += "  ·  本机预选";
            }
            if (link != net::Link::Online && player == 1) {
                slot += "  ·  等待加入";
            }
            if (link == net::Link::Online && state.players[player].ready) {
                slot += "  ·  已准备";
            }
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
        _heroButtons[0]->setText(net::heroName(0) +
                                 (_selectedHero == 0 ? "  ·  已选择" : ""));
        _heroButtons[1]->setText(net::heroName(1) +
                                 (_selectedHero == 1 ? "  ·  已选择" : ""));
        const bool waitingForAck = _sync.pending();
        _heroButtons[0]->setEnabled((!online || !localReady) && !waitingForAck);
        _heroButtons[1]->setEnabled((!online || !localReady) && !waitingForAck);
        _readyButton->setEnabled(online && state.phase == net::Phase::Lobby &&
                                 !waitingForAck);
        _readyButton->setText(localReady ? "取消准备" : "准备就绪");
        const bool bothReady = online && state.players[0].ready && state.players[1].ready;
        _startButton->setEnabled(bothReady && _sync.seat() == 0 &&
                                 !waitingForAck);
        _startButton->setText(_sync.seat() == 0 ? "开始合作战斗" : "等待房主开始");
        if (link == net::Link::Listening || (online && _sync.seat() == 0)) {
            _ipButton->setText(online ? "房主  ·  队友已加入" : "用 ipconfig 查看本机 IPv4");
        } else {
            _ipButton->setText((_editingIp ? "正在输入  ·  " : "房主 IPv4  ·  ") + _ip);
        }
        _ipButton->setEnabled(link == net::Link::Offline || link == net::Link::Disconnected);
        _createButton->setEnabled(link == net::Link::Offline ||
                                  link == net::Link::Disconnected);
        _joinButton->setEnabled(link == net::Link::Offline ||
                                link == net::Link::Disconnected);
        _leaveButton->setEnabled(link != net::Link::Offline);
    } else {
        const bool ongoing = state.phase == net::Phase::Fighting;
        _handHint->setVisible(ongoing);
        _endTurnButton->setVisible(ongoing);
        _result->setString(ongoing ? "" : (state.phase == net::Phase::Won ? "远征胜利" : "远征失败"));
        _summary->setString(ongoing ? "" : (state.phase == net::Phase::Won ?
            "你们合力击败了赤纹守卫。离开房间即可重新组队。" :
            "一名队员倒下了。离开房间，重新选择角色再挑战吧。"));
        _healthBars->clear();
        auto meter = [this](float x, float y, float width, int hp, int maximum, Color4F fill) {
            _healthBars->drawSolidRect(P(x,y), P(x+width,y+6), Theme::PANEL_LIGHT);
            if (maximum > 0 && hp > 0)
                _healthBars->drawSolidRect(P(x,y), P(x+width*hp/maximum,y+6), fill);
        };
        meter(208, 406, 590, state.enemyHp, state.enemyMaxHp, Color4F(0.91f,0.36f,0.25f,1));
        for (int player = 0; player < 2; ++player) {
            const net::PlayerView& view = state.players[player];
            meter(player == 0 ? 62.0f : 491.0f, 503, 364, view.hp, view.maxHp,
                  player == 0 ? Theme::BLOCK : Theme::GOLD);
            std::ostringstream line;
            line << (player == 0 ? "房主" : "队友") << "  ·  "
                 << net::heroName(view.hero) << "  "
                 << view.hp << " / " << view.maxHp << " HP  ·  护盾 " << view.block
                 << "\n能量 " << view.energy << "  ·  抽牌 " << view.draw
                 << "  ·  弃牌 " << view.discard
                 << "\n" << view.status
                 << (ongoing && state.active == player ? "\n▶ 正在行动" : "");
            _playerLabels[player]->setString(line.str());
            _playerLabels[player]->setColor(state.active == player
                ? Color3B(247, 221, 151) : Color3B(225, 226, 229));
        }

        std::ostringstream enemy;
        enemy << state.enemy << "  ·  " << state.enemyHp << " / "
              << state.enemyMaxHp << " HP";
        if (state.enemyBlock > 0) enemy << "  ·  护盾 " << state.enemyBlock;
        _enemyLabel->setString(enemy.str());
        _enemyStatusLabel->setString(ongoing ? "状态  " + state.enemyStatus + "     意图  " + state.intent :
             (state.phase == net::Phase::Won ? "首领已被击败" : "队伍未能抵挡本轮攻击"));
        const std::string activeName = state.phase != net::Phase::Fighting
            ? "" : state.active == _sync.seat() ? "轮到你行动" :
              (state.active == 0 ? "房主行动" : "队友行动");
        _turnLabel->setString("第 " + std::to_string(state.round) + " 回合  ·  你是" +
                              std::string(_sync.seat() == 0 ? "房主" : "队友") +
                              (activeName.empty() ? "  ·  " + phaseText(state.phase)
                                                  : "  ·  " + activeName));

        std::ostringstream log;
        for (std::size_t i = 0; i < state.log.size(); ++i) {
            if (i != 0) log << "\n";
            log << state.log[i];
        }
        _logLabel->setString(log.str());

        const int seat = _sync.seat();
        const bool mayPlay = _sync.link() == net::Link::Online &&
                             state.phase == net::Phase::Fighting &&
                             state.active == seat && !_sync.pending();
        _endTurnButton->setEnabled(mayPlay);
        refreshCards();
    }

    const std::string message = _sync.message();
    _messageLabel->setPosition(fighting ? P(900, 36) : P(640, 36));
    if (!message.empty()) {
        _messageLabel->setString(message);
        _messageLabel->setColor(rgb(_sync.link() == net::Link::Disconnected
                                        ? Theme::DANGER : Theme::GOLD_LIGHT));
    } else {
        _messageLabel->setString(fighting ? "" : "按 Esc 返回菜单    /    TCP 9527");
        _messageLabel->setColor(rgb(Theme::TEXT_FAINT));
    }
}

void RoomScene::refreshCards() {
    for (UiButton* button : _cardButtons) {
        if (button != nullptr) {
            button->removeFromParentAndCleanup(true);
        }
    }
    _cardButtons.clear();

    const net::RoomState& state = _sync.state();
    const int seat = _sync.seat();
    if (seat < 0 || seat > 1 || state.phase != net::Phase::Fighting) return;
    const auto& hand = state.players[seat].hand;
    const bool mayPlay = _sync.link() == net::Link::Online &&
                         state.phase == net::Phase::Fighting &&
                         state.active == seat && !_sync.pending();
    const std::size_t count = (std::min)(hand.size(), static_cast<std::size_t>(10));

    for (std::size_t i = 0; i < count; ++i) {
        const int column = static_cast<int>(i % 5);
        const int row = static_cast<int>(i / 5);
        const Vec2 center = P(160.0f + column * 140.0f, 204.0f - row * 89.0f);
        UiButton* cardButton = UiButton::create(
            std::to_string(hand[i].cost) + "  能量",
            Size(132.0f, 78.0f),
            UiButton::Style::Ghost,
            [this, index = static_cast<int>(i)]() { onCardClicked(index); });
        cardButton->setPosition(center);
        cardButton->setName("RoomScene.Card_" + std::to_string(i));
        cardButton->setEnabled(mayPlay);

        const bool affordable = state.players[seat].energy >= hand[i].cost;
        Label* name = Theme::label(hand[i].name, 15.0f,
                                   affordable ? Theme::GOLD_LIGHT : Theme::DANGER);
        name->setPosition(Vec2(0.0f, 23.0f));
        cardButton->addChild(name, 2);
        Label* effect = Theme::label(hand[i].effect, 11.0f, Theme::TEXT_DIM);
        effect->setDimensions(124.0f, 26.0f);
        effect->setHorizontalAlignment(TextHAlignment::CENTER);
        effect->setVerticalAlignment(TextVAlignment::CENTER);
        effect->setPosition(Vec2(0.0f, -25.0f));
        cardButton->addChild(effect, 2);

        _battle->addChild(cardButton, 5);
        _cardButtons.push_back(cardButton);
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
    if (!text.empty()) {
        Toast::show(this, text, 2.4f);
    }
}

void RoomScene::onCreateRoom() {
    _editingIp = false;
    _sentInitialHero = false;
    if (!_sync.host(9527)) {
        showMessage(_sync.message().empty() ? "创建房间失败，请检查端口。" : _sync.message());
    }
    refresh();
}

void RoomScene::onJoinRoom() {
    _editingIp = false;
    _sentInitialHero = false;
    if (_ip.empty()) {
        showMessage("请输入房主电脑的 IPv4 地址。");
        return;
    }
    if (!_sync.join(_ip, 9527)) {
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
        showMessage("请等待房主开始战斗。");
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

void RoomScene::onCardClicked(int handIndex) {
    // 本帧画面尚未更新时，旧的按钮不应再指向移位后的下一张卡。
    if (_lastRevision != _sync.state().revision || _sync.pending()) return;
    const int seat = _sync.seat();
    if (seat >= 0 && seat < 2 && handIndex >= 0 &&
        static_cast<std::size_t>(handIndex) <
            _sync.state().players[seat].hand.size()) {
        const net::HandCard& card = _sync.state().players[seat].hand[handIndex];
        if (_sync.state().players[seat].energy < card.cost) {
            showMessage("能量不足，无法打出「" + card.name + "」。");
            return;
        }
    }
    if (!_sync.play(handIndex, 0)) {
        showMessage(_sync.message().empty() ? "这张牌现在无法打出。" : _sync.message());
        return;
    }
}

void RoomScene::onEndTurn() {
    if (!_sync.endTurn()) {
        showMessage(_sync.message().empty() ? "现在无法结束回合。" : _sync.message());
        return;
    }
    refresh();
}

void RoomScene::onKeyReleased(EventKeyboard::KeyCode code) {
    const int key = static_cast<int>(code);
    if (_editingIp) {
        if (key == static_cast<int>(EventKeyboard::KeyCode::KEY_ESCAPE) ||
            key == static_cast<int>(EventKeyboard::KeyCode::KEY_ENTER) ||
            key == static_cast<int>(EventKeyboard::KeyCode::KEY_KP_ENTER)) {
            _editingIp = false;
            if (_ip.empty()) _ip = "127.0.0.1";
            _ipButton->setText("房主 IPv4  ·  " + _ip);
            return;
        }
        if (code == EventKeyboard::KeyCode::KEY_DELETE) {
            _ip.clear();
        } else if (key == static_cast<int>(EventKeyboard::KeyCode::KEY_BACKSPACE)) {
            if (!_ip.empty()) _ip.pop_back();
        } else if (key >= static_cast<int>(EventKeyboard::KeyCode::KEY_0) &&
                   key <= static_cast<int>(EventKeyboard::KeyCode::KEY_9)) {
            if (_ip.size() < 15) {
                _ip.push_back(static_cast<char>('0' + key -
                    static_cast<int>(EventKeyboard::KeyCode::KEY_0)));
            }
        } else if (key == static_cast<int>(EventKeyboard::KeyCode::KEY_PERIOD) &&
                   _ip.size() < 15) {
            _ip.push_back('.');
        }
        _ipButton->setText("正在输入  ·  " + _ip);
        return;
    }

    if (code == EventKeyboard::KeyCode::KEY_ESCAPE) {
        onBackToMenu();
    }
}
