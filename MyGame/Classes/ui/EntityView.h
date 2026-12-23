#pragma once

#include <string>
#include <vector>

#include "battle/Card.h"
#include "cocos2d.h"

struct StatusView {
    battle::StatusKind kind = battle::StatusKind::Vulnerable;
    int stacks = 0;
};

struct IntentView {
    bool valid = false;
    bool attacking = true;
    int damage = 0;
    std::string text;
};

struct EntityViewData {
    std::string name;
    int health = 0;
    int maxHealth = 0;
    int block = 0;
    std::vector<StatusView> statuses;
    IntentView intent;
    battle::StanceKind stance = battle::StanceKind::None;
    bool alive = true;
};

/// 战斗中的一个角色：立绘 + 血条 + 护甲 + 状态 + 敌人意图 / 玩家姿态。
class EntityView : public cocos2d::Node {
public:
    static EntityView* create(const std::string& portraitPath,
                              const std::string& name,
                              float spriteHeight,
                              bool isPlayer);

    void setData(const EntityViewData& data);
    void playHit();
    void playAttackLunge();

    /// 供场景做点选判定（返回世界坐标包围盒）
    cocos2d::Rect worldBounds() const;

private:
    bool init(const std::string& portraitPath, const std::string& name,
              float spriteHeight, bool isPlayer);
    void redrawHp();
    void redrawStatus();

    bool _isPlayer = false;
    float _spriteHeight = 220.0f;

    cocos2d::Sprite* _portrait = nullptr;
    cocos2d::Label* _nameLabel = nullptr;
    cocos2d::DrawNode* _hpBar = nullptr;
    cocos2d::Label* _hpText = nullptr;
    cocos2d::DrawNode* _blockIcon = nullptr;
    cocos2d::Label* _blockText = nullptr;
    cocos2d::Label* _statusLabel = nullptr;

    cocos2d::Node* _intentBubble = nullptr;
    cocos2d::Sprite* _intentIcon = nullptr;
    cocos2d::Label* _intentLabel = nullptr;

    cocos2d::Node* _stanceBadge = nullptr;
    cocos2d::Label* _stanceLabel = nullptr;

    EntityViewData _data;
    float _hpBarY = 0.0f;
};
