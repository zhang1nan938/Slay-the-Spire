# A 和 B 共用的卡牌接口

B 负责定义一张牌是什么，A 负责执行这张牌。卡牌统一使用 battle::Card，双方不要再各自定义另一个 Card。

## 文件归属

| 文件 | 负责人 | 用途 |
| --- | --- | --- |
| Classes/battle/Card.h | A 和 B 共同约定，由 A 维护 | 唯一的卡牌字段定义 |
| Classes/battle/CardEffect.h / .cpp | A | 校验、能量消耗、伤害和防御结算 |
| Classes/content/CardDatabase.h | A 和 B 共用 | 约定获取卡牌的函数名 |
| Classes/content/CardDatabase.cpp | B | 填写和新增卡牌数据 |
| tests/CardEffectTest.cpp | A | 验证规则和卡牌数据 |

## 字段必须统一

| 名称 | 类型 | 含义 |
| --- | --- | --- |
| id | std::string | 稳定且唯一的编号，例如 strike。界面和存档用它查找牌 |
| name | std::string | 显示名称，不用它判断是哪张牌 |
| cost | int | 一次出牌消耗的能量，允许为 0 |
| damage | int | 对敌人造成的原始伤害，先扣敌人防御，剩余部分扣生命 |
| block | int | 给自己增加的防御，可以累加 |

所有数值必须大于等于 0。id 和 name 不能为空。当前支持伤害和防御，至少一个效果大于 0。

角色继续使用现有字段 health（生命）和 block（防御）。防御可以抵消伤害，生命最低为 0。该接口不自动执行回合开始时的防御清零。

示例牌 strike 对应牌A，伤害为 6；defend 对应牌B，防御为 5。示例暂定两张牌都消耗 1 能量，这只是演示值，可以由 B 修改。修改已有样例牌数值时，A 同步调整对应测试的预期值。

## B 怎么新增一张牌

在 Classes/content/CardDatabase.cpp 的 cards 列表中新增一行，例如：

    {"heavy_strike", "Heavy Strike", 2, 10, 0}

表示消耗 2 能量，造成 10 点伤害。编号不能和其他牌重复。B 不需要在卡牌数据里写扣血或扣能量的代码。

如果不习惯大括号里的顺序，也可以先构造一个 Card：

    battle::Card card;
    card.id = "heavy_strike";
    card.name = "Heavy Strike";
    card.cost = 2;
    card.damage = 10;
    card.block = 0;

随后将这个定义加入 getAllCards() 返回的牌表；只在别处创建局部变量不会自动加入牌表。

## A 或界面成员怎么使用

在需要出牌的场景文件中包含：

    #include "battle/CardEffect.h"
    #include "content/CardDatabase.h"

战斗开始时创建并保存状态。例如这些可以作为战斗场景的成员：

    battle::Combatant player{20};
    battle::Combatant enemy{20};
    int energy = 3;

点击牌A时调用：

    const battle::Card* card = content::findCard("strike");
    if (card != nullptr) {
        const battle::PlayCardResult result =
            battle::playCard(*card, player, enemy, energy);
        if (result == battle::PlayCardResult::Success) {
            // 从 player.health、player.block、enemy.health、enemy.block、energy 刷新界面。
            // 再由手牌管理代码移除或弃置刚才打出的那一张牌。
        }
    }

点击牌B时，把查找编号改成 defend。以后 B 新增的牌也走同一个 playCard() 接口，无需为每张牌另写一个出牌函数。

player、enemy 和 energy 应保存在战斗状态中，不要每点击一次卡牌就重新初始化，否则生命和能量会被重置。energy 要用独立变量，不要传 player.health 等字段来充当能量。

## 出牌结果

| 结果 | 含义 | 数值变化 |
| --- | --- | --- |
| Success | 成功出牌 | 扣除 cost，并结算所有效果 |
| NotEnoughEnergy | 能量不足 | 不改变生命、防御和能量 |
| InvalidCard | 卡牌定义不符合上述规则 | 不改变生命、防御和能量 |
| InvalidState | 角色已死亡、状态数值非法、双方是同一个对象或防御数值超出 int 范围 | 不改变生命、防御和能量 |

findCard() 返回 nullptr 表示编号不存在，应先处理这个情况再出牌。getAllCards() 返回的牌表只读；改玩家状态不会改动卡牌定义。

## 当前接入范围

这是一份可编译的卡牌数据和规则接口。默认 HelloWorld 场景尚未接入出牌按钮，也尚未包含抽牌、弃牌和回合流程。场景成员按上面的调用方式接入。

如果 B 要新增抽牌、中毒、攻击自己等新效果，先和 A 一起扩展 Card.h 和结算逻辑，再提交新牌，不要自行发明另一套 damage 或 block 字段。

原来的 playCardA()、playCardB() 继续可用，但它们是早期的固定效果示例，不处理能量。新接入统一调用 playCard()，同一次出牌只调用一次结算，避免重复伤害或重复扣费。

## 验证和交接

在 VS Code 执行任务 Test card effects，会编译并执行测试。测试覆盖牌表编号、伤害、防御、组合效果、能量消耗、无效数据和旧函数兼容。

需要逐行调试时，选择调试配置 Debug CardEffectTests，给 CardEffect.cpp 内 playCard() 函数打断点，再按 F5。测试会调用该函数；默认游戏场景暂时不会调用它。

B 提交 CardDatabase.cpp；A 提交共享头文件、结算代码和构建配置。首次接入时把这些相关文件一起同步给队友。双方同时改共享头文件时，先商量字段，再合并提交。
