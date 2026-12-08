/****************************************************************************
 模块：data
 负责人：B
 文件：RelicDatabase.h —— 遗物查表与创建
****************************************************************************/

#pragma once

#include <string>
#include <vector>

#include "data/RelicDef.h"

class Relic;

class RelicDatabase
{
public:
    static const std::vector<RelicDef>& all();
    static const RelicDef* find(const std::string& id);

    // 按 id 造遗物；找不到返回 nullptr，返回对象已 autorelease
    static Relic* createRelic(const std::string& id);
};
