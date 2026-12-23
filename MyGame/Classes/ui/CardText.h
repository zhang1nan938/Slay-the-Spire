#pragma once

#include <string>

#include "battle/Card.h"

/// 把 battle::Card 的数值翻译成卡面描述；B 以后在 Card::description 里填了就优先用。
namespace CardText {

std::string describe(const battle::Card& card);

/// 这张牌是否需要先选一个敌人
bool needsTarget(const battle::Card& card);

std::string typeName(battle::CardType type);
std::string stanceName(battle::StanceKind stance);
std::string statusName(battle::StatusKind status);

}  // namespace CardText
