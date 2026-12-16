/****************************************************************************
 文件：CardFactory.cpp
 负责人：B
 说明：卡牌工厂。

 现状：Card 由 A 实现，尚未落地，所以这里先返回 nullptr。
 TODO(B)：A 的 model/Card.h 完成后改为：

     #include "model/Card.h"
     #include "data/CardDatabase.h"

     Card* CardFactory::create(const std::string& id)
     {
         const CardDef* def = CardDatabase::find(id);
         if (def == nullptr) { return nullptr; }
         return Card::create(*def);      // A 的工厂方法按 def.type 造子类
     }
****************************************************************************/

#include "data/CardFactory.h"

Card* CardFactory::create(const std::string& id)
{
    (void)id;
    return nullptr;
}
