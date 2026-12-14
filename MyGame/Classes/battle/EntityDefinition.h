//
#pragma once
#include <string>

namespace battle {

struct EntityDefinition {
    std::string id;
    std::string name;
    int maxHealth = 0;
};

} // namespace battle