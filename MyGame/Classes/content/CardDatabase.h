#pragma once

#include "battle/Card.h"
#include <string>
#include <vector>

namespace content {

// B maintains the definitions returned by this function. IDs must be unique.
const std::vector<battle::Card>& getAllCards();

// Returns nullptr if the ID does not exist. The returned card is read-only.
const battle::Card* findCard(const std::string& cardId);

// 该牌是否有升级数据（休息处“锻造”只能选择可升级的牌）。
bool isCardUpgradable(const battle::Card& card);
bool isCardUpgradable(const std::string& cardId);

} // namespace content
