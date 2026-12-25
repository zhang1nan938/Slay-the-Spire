#include "ui/BattleHud.h"

#include <algorithm>

#include "ui/Theme.h"
#include "ui/UiButton.h"

USING_NS_CC;

BattleHud* BattleHud::create(const std::function<void()>& onEndTurn,
                             const std::function<void()>& onToggleLog) {
    BattleHud* hud = new (std::nothrow) BattleHud();
    if (hud != nullptr && hud->init(onEndTurn, onToggleLog)) {
        hud->autorelease();
        return hud;
    }
    CC_SAFE_DELETE(hud);
    return nullptr;
}

bool BattleHud::init(const std::function<void()>& onEndTurn,
                     const std::function<void()>& onToggleLog) {
    if (!Node::init()) return false;

    // 能量球
    _energyOrb = DrawNode::create();
    addChild(_energyOrb, 1);
    _energyLabel = Theme::label("3", 30.0f, Color4F(0.10f, 0.08f, 0.05f, 1.0f));
    _energyLabel->setPosition(Vec2(88.0f, 98.0f));
    addChild(_energyLabel, 2);

    Label* energyCaption = Theme::label("能量", 12.0f, Theme::TEXT_DIM);
    energyCaption->setPosition(Vec2(88.0f, 46.0f));
    addChild(energyCaption, 2);

    // 抽牌堆
    DrawNode* drawPile = DrawNode::create();
    Theme::drawRoundedRect(drawPile, Rect(30.0f, 218.0f, 52.0f, 66.0f), 7.0f,
                           Color4F(0.10f, 0.11f, 0.14f, 1.0f));
    Theme::drawRoundedBorder(drawPile, Rect(30.0f, 218.0f, 52.0f, 66.0f), 7.0f,
                             Color4F(0.36f, 0.38f, 0.44f, 1.0f), 1.0f);
    for (int i = 0; i < 3; ++i) {
        drawPile->drawLine(Vec2(40.0f, 232.0f + i * 12.0f), Vec2(72.0f, 232.0f + i * 12.0f),
                           Color4F(0.45f, 0.47f, 0.54f, 1.0f));
    }
    addChild(drawPile, 1);

    _drawLabel = Theme::label("0", 13.0f, Theme::TEXT_MAIN);
    _drawLabel->setPosition(Vec2(56.0f, 202.0f));
    addChild(_drawLabel, 2);

    // 弃牌堆
    DrawNode* discardPile = DrawNode::create();
    Theme::drawRoundedRect(discardPile, Rect(1198.0f, 218.0f, 52.0f, 66.0f), 7.0f,
                           Color4F(0.10f, 0.11f, 0.14f, 1.0f));
    Theme::drawRoundedBorder(discardPile, Rect(1198.0f, 218.0f, 52.0f, 66.0f), 7.0f,
                             Color4F(0.36f, 0.38f, 0.44f, 1.0f), 1.0f);
    for (int i = 0; i < 3; ++i) {
        discardPile->drawLine(Vec2(1208.0f, 232.0f + i * 12.0f),
                              Vec2(1240.0f, 232.0f + i * 12.0f),
                              Color4F(0.45f, 0.47f, 0.54f, 1.0f));
    }
    addChild(discardPile, 1);

    _discardLabel = Theme::label("0", 13.0f, Theme::TEXT_MAIN);
    _discardLabel->setPosition(Vec2(1224.0f, 202.0f));
    addChild(_discardLabel, 2);

    // 回合
    _roundLabel = Theme::label("回合 1", 16.0f, Theme::TEXT_DIM);
    _roundLabel->setPosition(Vec2(640.0f, 690.0f));
    addChild(_roundLabel, 2);

    // 姿态
    _stanceBadge = Node::create();
    DrawNode* stanceBg = DrawNode::create();
    Theme::drawRoundedRect(stanceBg, Rect(-76.0f, -17.0f, 152.0f, 34.0f), 17.0f,
                           Color4F(0.07f, 0.08f, 0.11f, 0.9f));
    _stanceBadge->addChild(stanceBg, 0);
    _stanceLabel = Theme::label("平静", 14.0f, Theme::TEXT_MAIN);
    _stanceBadge->addChild(_stanceLabel, 1);
    _stanceBadge->setPosition(Vec2(640.0f, 656.0f));
    _stanceBadge->setVisible(false);
    addChild(_stanceBadge, 2);

    // 真言 / 能力 / 下回合死亡
    _mantraLabel = Theme::label("", 13.0f, Theme::GOLD_LIGHT);
    _mantraLabel->setPosition(Vec2(640.0f, 630.0f));
    _mantraLabel->setVisible(false);
    addChild(_mantraLabel, 2);

    _powersLabel = Theme::label("", 12.0f, Color4F(0.72f, 0.84f, 1.0f, 0.95f));
    _powersLabel->setPosition(Vec2(640.0f, 608.0f));
    _powersLabel->setWidth(620.0f);
    _powersLabel->setAlignment(TextHAlignment::CENTER);
    _powersLabel->setVisible(false);
    addChild(_powersLabel, 2);

    _deathLabel = Theme::label("下回合死亡", 15.0f, Theme::DANGER);
    _deathLabel->setPosition(Vec2(640.0f, 584.0f));
    _deathLabel->setVisible(false);
    addChild(_deathLabel, 3);

    // 遗物
    _relicBar = Node::create();
    Label* relicCaption = Theme::label("遗物", 12.0f, Theme::TEXT_DIM);
    relicCaption->setPosition(Vec2(0.0f, 0.0f));
    _relicBar->addChild(relicCaption, 1);
    _relicLabel = Theme::label("", 12.0f, Theme::GOLD_LIGHT);
    _relicLabel->setPosition(Vec2(0.0f, -16.0f));
    _relicBar->addChild(_relicLabel, 1);
    _relicBar->setPosition(Vec2(150.0f, 690.0f));
    addChild(_relicBar, 2);

    // 结束回合
    _endTurnButton = UiButton::create("结束回合", Size(170.0f, 54.0f),
                                      UiButton::Style::Primary, onEndTurn);
    _endTurnButton->setPosition(Vec2(1160.0f, 92.0f));
    addChild(_endTurnButton, 3);

    UiButton* logButton = UiButton::create("日志", Size(88.0f, 32.0f),
                                           UiButton::Style::Ghost, onToggleLog);
    logButton->setPosition(Vec2(1210.0f, 690.0f));
    addChild(logButton, 3);

    redrawEnergy();
    return true;
}

void BattleHud::setEnergy(int energy, int maxEnergy) {
    _energy = energy;
    _maxEnergy = std::max(1, maxEnergy);
    redrawEnergy();
}

void BattleHud::redrawEnergy() {
    if (_energyOrb == nullptr) return;
    _energyOrb->clear();
    _energyOrb->drawSolidCircle(Vec2(88.0f, 98.0f), 46.0f, 0.0f, 48,
                                Color4F(0.04f, 0.04f, 0.05f, 1.0f));
    _energyOrb->drawSolidCircle(Vec2(88.0f, 98.0f), 41.0f, 0.0f, 48,
                                Color4F(0.85f, 0.66f, 0.34f, 1.0f));
    _energyOrb->drawSolidCircle(Vec2(88.0f, 98.0f), 36.0f, 0.0f, 48,
                                Color4F(0.95f, 0.82f, 0.52f, 1.0f));
    if (_energyLabel != nullptr) {
        _energyLabel->setString(std::to_string(_energy));
    }
}

void BattleHud::setPiles(int drawCount, int discardCount) {
    if (_drawLabel) _drawLabel->setString(std::to_string(drawCount));
    if (_discardLabel) _discardLabel->setString(std::to_string(discardCount));
}

void BattleHud::setRound(int round) {
    if (_roundLabel) _roundLabel->setString("回合 " + std::to_string(round));
}

void BattleHud::setStance(battle::StanceKind stance) {
    if (_stanceBadge == nullptr) return;
    if (stance == battle::StanceKind::None) {
        _stanceBadge->setVisible(false);
        return;
    }
    _stanceBadge->setVisible(true);
    if (stance == battle::StanceKind::Divinity) {
        _stanceLabel->setString("神格 · 伤害 ×3");
        _stanceLabel->setColor(Color3B(255, 222, 140));
    } else if (stance == battle::StanceKind::Wrath) {
        _stanceLabel->setString("愤怒 · 伤害 ×2");
        _stanceLabel->setColor(Color3B(255, 140, 100));
    } else {
        _stanceLabel->setString("平静");
        _stanceLabel->setColor(Color3B(150, 210, 255));
    }
}

void BattleHud::setRelics(const std::vector<std::string>& relicIds) {
    if (_relicLabel == nullptr) return;
    std::string text;
    for (size_t i = 0; i < relicIds.size(); ++i) {
        if (i > 0) text += "、";
        if (relicIds[i] == "milk_egg") text += "奶蛋";
        else if (relicIds[i] == "milk_locket") text += "奶龙吊坠";
        else if (relicIds[i] == "letter_opener") text += "信封刀";
        else if (relicIds[i] == "orichalcum") text += "奥利哈刚";
        else text += relicIds[i];
    }
    _relicLabel->setString(text);
}

void BattleHud::setMantra(int current, int total) {
    if (_mantraLabel == nullptr) return;
    if (current <= 0 && total <= 0) {
        _mantraLabel->setVisible(false);
        return;
    }
    _mantraLabel->setVisible(true);
    _mantraLabel->setString("真言 " + std::to_string(current) + "/10（累计 " +
                            std::to_string(total) + "）");
}

void BattleHud::setPowers(const std::vector<std::string>& powers) {
    if (_powersLabel == nullptr) return;
    if (powers.empty()) {
        _powersLabel->setVisible(false);
        return;
    }
    std::string text = "能力：";
    for (size_t i = 0; i < powers.size(); ++i) {
        if (i > 0) text += " · ";
        const std::string& id = powers[i];
        if (id == "dragon_form") text += "真龙形态";
        else if (id == "devotion") text += "虔信";
        else if (id == "milk_descend") text += "奶龙下山";
        else if (id == "mental_fortress") text += "心灵壁垒";
        else text += id;
    }
    _powersLabel->setVisible(true);
    _powersLabel->setString(text);
}

void BattleHud::setPendingDeath(bool pending) {
    if (_deathLabel != nullptr) _deathLabel->setVisible(pending);
}

void BattleHud::setPlayerTurn(bool playerTurn) {
    if (_endTurnButton != nullptr) {
        _endTurnButton->setEnabled(playerTurn);
    }
}
