#pragma once

#include <string>
#include <vector>

#include "network/BattleSync.h"
#include "scene/BaseScene.h"

class UiButton;

/**
 * 局域网双人房间和合作战斗界面。
 *
 * 网络收发由 BattleSync 在主线程逐帧轮询。这个场景只显示快照并提交
 * 玩家指令，因此房间页和战斗页使用同一套权威状态。
 */
class RoomScene : public BaseScene {
public:
    CREATE_FUNC(RoomScene);

    static cocos2d::Scene* createScene();
    bool init() override;
    void update(float delta) override;

private:
    void buildBackground();
    void buildHeader();
    void buildLobby();
    void buildBattle();
    void refresh();
    void refreshCards();
    void refreshLinkStatus();
    void showMessage(const std::string& text);

    void onCreateRoom();
    void onJoinRoom();
    void onSelectHero(int hero);
    void onToggleReady();
    void onStartBattle();
    void onLeaveRoom();
    void onBackToMenu();
    void onCardClicked(int handIndex);
    void onEndTurn();
    void onKeyReleased(cocos2d::EventKeyboard::KeyCode code);

    net::BattleSync _sync;
    std::string _ip = "127.0.0.1";
    std::string _lastMessage;
    int _selectedHero = 0;
    int _lastRevision = -1;
    net::Link _lastLink;
    bool _editingIp = false;
    bool _sentInitialHero = false;
    bool _lastPending = false;

    cocos2d::Node* _lobby = nullptr;
    cocos2d::Node* _battle = nullptr;
    cocos2d::Label* _linkLabel = nullptr;
    cocos2d::Label* _messageLabel = nullptr;
    cocos2d::Label* _handHint = nullptr;
    cocos2d::DrawNode* _healthBars = nullptr;
    cocos2d::Label* _result = nullptr;
    cocos2d::Label* _summary = nullptr;
    cocos2d::Label* _seatLabels[2] = {nullptr, nullptr};
    cocos2d::Label* _heroLabels[2] = {nullptr, nullptr};
    cocos2d::Label* _enemyLabel = nullptr;
    cocos2d::Label* _enemyStatusLabel = nullptr;
    cocos2d::Label* _turnLabel = nullptr;
    cocos2d::Label* _playerLabels[2] = {nullptr, nullptr};
    cocos2d::Label* _logLabel = nullptr;

    UiButton* _ipButton = nullptr;
    UiButton* _createButton = nullptr;
    UiButton* _joinButton = nullptr;
    UiButton* _heroButtons[2] = {nullptr, nullptr};
    UiButton* _readyButton = nullptr;
    UiButton* _startButton = nullptr;
    UiButton* _leaveButton = nullptr;
    UiButton* _endTurnButton = nullptr;
    std::vector<UiButton*> _cardButtons;
};
