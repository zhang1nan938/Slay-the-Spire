#pragma once
#include "battle/EntityDefinition.h"

namespace content {

inline battle::EntityDefinition getPlayerDefinition()
{
    return {"hero", "Hero", 30};
}

inline battle::EntityDefinition getEnemyDefinition()
{
    return {"slime", "Slime", 20};
}

} // namespace content