#pragma once

#include <string>
#include <vector>

#include "battle/Battle.h"
#include "scene/BaseScene.h"
#include "ui/EntityView.h"

class BattleHud;
class BattleLogView;
class CardView;

/// 战斗场景：接 A 的 battle::Battle，负责卡面、手牌、敌人意图、回合动画与结算。
class BattleScene : public BaseScene {
public:
    static cocos2d::Scene* createScene(const std::string& characterId);

    bool init() override;

private:
    void buildBackground();
    bool startModel();
    void buildViews();
    void buildHud();
    void buildTopBar();

    void refresh();
    void rebuildHand();
    void layoutHand();
    void syncEnemyViews();
    void setEnemyIntents();

    void onCardClicked(int handIndex);
    void onEnemyClicked(int enemyIndex);
    void playCard(int handIndex, int targetIndex);
    void onEndTurn();
    void resolveEnemyTurn();
    void checkResult();
    void showResult(bool won);
    void showReward();
    void appendLog(const std::string& text);

    EntityViewData makePlayerData() const;
    EntityViewData makeEnemyData(std::size_t index) const;

    battle::Battle _battle;
    battle::RunState _run;
    std::string _characterId;

    EntityView* _playerView = nullptr;
    std::vector<EntityView*> _enemyViews;
    BattleHud* _hud = nullptr;
    BattleLogView* _logView = nullptr;
    cocos2d::Node* _handLayer = nullptr;
    std::vector<CardView*> _handViews;

    int _selectedHand = -1;
    bool _resolving = false;
    bool _resultShown = false;
};
