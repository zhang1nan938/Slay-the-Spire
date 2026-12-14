#pragma once

#include "battle/Card.h"
#include <string>
#include <vector>

namespace content {

// B maintains the definitions returned by this function. IDs must be unique.
const std::vector<battle::Card>& getAllCards();

// Returns nullptr if the ID does not exist. The returned card is read-only.
const battle::Card* findCard(const std::string& cardId);

} // namespace content
