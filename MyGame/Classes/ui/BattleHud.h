#pragma once

#include <functional>
#include <string>
#include <vector>

#include "battle/Card.h"
#include "cocos2d.h"

class UiButton;

/// 战斗 HUD：能量球、牌堆计数、结束回合、回合数、姿态、遗物栏。
class BattleHud : public cocos2d::Node {
public:
    static BattleHud* create(const std::function<void()>& onEndTurn,
                             const std::function<void()>& onToggleLog);

    void setEnergy(int energy, int maxEnergy);
    void setPiles(int drawCount, int discardCount);
    void setRound(int round);
    void setStance(battle::StanceKind stance);
    void setRelics(const std::vector<std::string>& relicIds);
    void setPlayerTurn(bool playerTurn);
    void setMantra(int current, int total);
    void setPowers(const std::vector<std::string>& powers);
    void setPendingDeath(bool pending);

private:
    bool init(const std::function<void()>& onEndTurn,
              const std::function<void()>& onToggleLog);
    void redrawEnergy();

    cocos2d::DrawNode* _energyOrb = nullptr;
    cocos2d::Label* _energyLabel = nullptr;
    cocos2d::Label* _drawLabel = nullptr;
    cocos2d::Label* _discardLabel = nullptr;
    cocos2d::Label* _roundLabel = nullptr;
    cocos2d::Node* _stanceBadge = nullptr;
    cocos2d::Label* _stanceLabel = nullptr;
    cocos2d::Node* _relicBar = nullptr;
    cocos2d::Label* _relicLabel = nullptr;
    cocos2d::Label* _mantraLabel = nullptr;
    cocos2d::Label* _powersLabel = nullptr;
    cocos2d::Label* _deathLabel = nullptr;
    UiButton* _endTurnButton = nullptr;

    int _energy = 0;
    int _maxEnergy = 3;
};
