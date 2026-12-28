#pragma once

#include <string>
#include <vector>

#include "network/BattleSync.h"
#include "scene/BaseScene.h"

class BattleHud;
class BattleLogView;
class CardView;
class EntityView;
class MapNodeView;
class UiButton;

/**
 * 局域网双人房间、地图、战斗、奖励与休息界面。
 *
 * 网络收发由 BattleSync 在主线程逐帧轮询。这个场景只显示快照并提交
 * 玩家指令，因此房间、地图、战斗和奖励使用同一套权威状态。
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
    void buildMapView();
    void buildBattle();
    void buildRewardView();
    void refresh();
    void refreshMap();
    void refreshRewards();
    void refreshBattle();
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
    void onMapNodeClicked(int nodeId);
    void onCardClicked(int handIndex);
    void onEnemyClicked(int enemyIndex);
    void onEndTurn();
    void onContinueRoom();
    void onChooseCardReward(int index);
    void onSkipCardReward();
    void onChooseRelicReward(int index);
    void onKeyReleased(cocos2d::EventKeyboard::KeyCode code);

    net::BattleSync _sync;
    std::string _ip = "127.0.0.1";
    std::string _port = "9527";
    std::string _lastMessage;
    int _selectedHero = 0;
    int _lastRevision = -1;
    net::Link _lastLink;
    bool _editingIp = false;
    bool _editingPort = false;
    bool _sentInitialHero = false;
    bool _lastPending = false;
    int _selectedHand = -1;
    float _mapScrollY = 0.0f;

    cocos2d::Node* _lobby = nullptr;
    cocos2d::Node* _mapView = nullptr;
    cocos2d::Node* _battle = nullptr;
    cocos2d::Node* _rewardView = nullptr;
    cocos2d::Node* _mapScrollLayer = nullptr;
    cocos2d::Node* _rewardContent = nullptr;
    cocos2d::Node* _enemyLayer = nullptr;
    cocos2d::Label* _linkLabel = nullptr;
    cocos2d::Label* _messageLabel = nullptr;
    cocos2d::Label* _mapInfoLabel = nullptr;
    cocos2d::Label* _handHint = nullptr;
    cocos2d::Label* _result = nullptr;
    cocos2d::Label* _summary = nullptr;
    cocos2d::Label* _seatLabels[2] = {nullptr, nullptr};
    cocos2d::Label* _heroLabels[2] = {nullptr, nullptr};
    cocos2d::Label* _enemyStatusLabel = nullptr;
    cocos2d::Label* _turnLabel = nullptr;
    cocos2d::Label* _playerLabels[2] = {nullptr, nullptr};
    cocos2d::Label* _logLabel = nullptr;
    cocos2d::Label* _campaignLabel = nullptr;
    cocos2d::Label* _rewardTitle = nullptr;
    cocos2d::Label* _rewardSubtitle = nullptr;

    UiButton* _ipButton = nullptr;
    UiButton* _portButton = nullptr;
    UiButton* _createButton = nullptr;
    UiButton* _joinButton = nullptr;
    UiButton* _heroButtons[2] = {nullptr, nullptr};
    UiButton* _readyButton = nullptr;
    UiButton* _startButton = nullptr;
    UiButton* _leaveButton = nullptr;
    UiButton* _endTurnButton = nullptr;
    std::vector<UiButton*> _campaignButtons;
    std::vector<UiButton*> _mapButtons;
    std::vector<cocos2d::Node*> _headerNodes;
    BattleHud* _hud = nullptr;
    BattleLogView* _logView = nullptr;
    std::vector<MapNodeView*> _mapNodeViews;
    std::vector<CardView*> _handViews;
    std::vector<CardView*> _rewardCardViews;
    std::vector<EntityView*> _enemyViews;
    EntityView* _playerViews[2] = {nullptr, nullptr};
    int _playerViewHero[2] = {-1, -1};
    cocos2d::Sprite* _playerPortraits[2] = {nullptr, nullptr};
};
