# B 模块交接说明（角色 / 敌人 / 遗物 / 数据）

> 负责人：B  
> 日期：2026-12-07  
> 范围：`Classes/model` 与 `Classes/data` 两个目录  
> 编译状态：用引擎真实头文件做过 `g++ -fsyntax-only -Wall -Wextra` 检查，**0 error / 0 warning**（Linux 沙箱里通过 shim 头绕开了 OpenGL，Windows 上正常 CMake 构建即可）  
> 逐文件说明见 `Docs/ModuleB-Files.md`

---

## 1. 文件清单与完成度

### 模型层 `Classes/model/`

| 文件 | 内容 | 状态 |
| --- | --- | --- |
| `Entity.h/.cpp` | 生命、护甲、状态集合；伤害/治疗/状态叠层；回合钩子 | **已实现**，A 可直接联调 |
| `StatusEffect.h/.cpp` | 状态基类 + 力量/敏捷/易伤/虚弱/中毒 | **已实现**，含固定结算顺序 |
| `Player.h/.cpp` | 能量、`Ironclad` 保留护甲、`Silent` 预留钩子 | **已实现** |
| `Enemy.h/.cpp` | 敌人实体、意图循环、首领二阶段切换 | 规划已实现；`executeIntent` 待 A 接口 |
| `EnemyIntent.h/.cpp` | 攻击/防御/增益/条件意图，描述与伤害预览 | 描述与预览已实现；`execute` 待 A 接口 |
| `Relic.h/.cpp` | 遗物基类 + 燃烧之血/手里剑/学者的笔记 | 燃烧之血已实现；另两件待 A 接口 |

### 数据层 `Classes/data/`

| 文件 | 内容 | 状态 |
| --- | --- | --- |
| `CardDef.h` | 卡牌、效果、稀有度的数据结构 | **已完成** |
| `CardDatabase.h/.cpp` | 8 张卡（3 初始 + 5 奖励） | 可用；待补齐到 25–30 张 |
| `CardFactory.h/.cpp` | 按 id 造 `Card` | **空实现**，等 A 的 `Card::create` |
| `EnemyDef.h` / `EnemyDatabase.h/.cpp` | 2 普通敌人 + 1 首领（六火守卫） | **已完成** |
| `RelicDef.h` / `RelicDatabase.h/.cpp` | 3 件遗物，覆盖三个触发时机 | **已完成** |
| `CharacterDef.h` / `CharacterDatabase.h/.cpp` | 铁甲战士、静默猎手 + 初始牌组 | **已完成** |
| `MapDef.h` / `MapDatabase.h/.cpp` | 第一章 15 个节点的分支地图 | **已完成** |
| `RewardPool.h/.cpp` | 战后奖励按稀有度抽 3 张 | **已完成** |

---

## 2. 已实现的规则（答辩可讲）

**伤害顺序**（`Entity::takeDamage`）：力量加法 → 虚弱 ×0.75 → 易伤 ×1.5 → 护甲吸收 → 扣血。三个乘法都用整数运算（`(d*3)/2`、`(d*3)/4`），避免浮点取整差异。

**状态的固定顺序**：`Entity::calculateOutgoingDamage` 里写死遍历顺序（力量→虚弱），不依赖状态在容器里的插入顺序。否则"先挂虚弱再挂力量"会算出不同结果。

**护甲清除**：默认在 `Entity::onTurnStart` 清零；`Ironclad::onTurnStart` 保留一半（向上取整）。A 的回合流程只要调 `player->onTurnStart()`，角色差异自动生效。

**状态递减**：`Entity::onTurnEnd` 先让每个状态结算（中毒扣血），再统一 -1 层并移除归零的状态；力量/敏捷 `decaysOnTurnEnd()` 返回 false，永久保留。

**首领二阶段**：`Enemy::planNextIntent` 检查 `phaseThreshold`，切到 `phaseTwoPattern` 时重置循环下标，只切一次。

**条件意图**：`ConditionalIntent` 在描述、预览、执行三个环节都用同一套 `targetIsGuarded()` 判断，保证"UI 显示的 == 实际执行的"。

---

## 3. 待办（按依赖排好序，A 的接口一到位就能填）

| # | 待办 | 依赖 | 位置 |
| --- | --- | --- | --- |
| 1 | 四个 `execute` 打开：攻击/防御/增益/条件意图 | `Battle::getPlayer()`、`dealDamage()`、`gainBlock()`、`applyStatus()` | `EnemyIntent.cpp` 四个 TODO |
| 2 | `Enemy::executeIntent` 委托给意图 | 同上 | `Enemy.cpp` |
| 3 | 手里剑计数触发 | `Card::getDef().type` | `Relic.cpp` |
| 4 | 学者的笔记抽牌 | `Battle::getHand()`、`drawCards()` | `Relic.cpp` |
| 5 | `CardFactory` 查表 + 创建 | `Card::create(const CardDef&)` | `CardFactory.cpp` |
| 6 | 引爆效果实现 | A 在 `CardEffect` 工厂注册 `EffectKind::DetonatePoison` | `CardEffect.cpp`（A 的文件） |
| 7 | 卡表补齐到 25–30 张 | 无 | `CardDatabase.cpp` |
| 8 | 复合意图（攻击 + 护甲） | 无（改 `IntentSpec`） | 可选 |

`CardFactory::create` 现在返回 `nullptr`，**在 A 完成 `Card` 之前，任何地方都不要调用它**，否则战斗会静默拿不到牌。这一点要和 A、C 都说一声。

---

## 4. 对其他人的接口约定

**需要 A 提供**（按优先级）：

```cpp
// battle/Battle.h
Player* getPlayer() const;
void dealDamage(Entity* source, Entity* target, int amount);
void gainBlock(Entity* target, int amount);
void applyStatus(Entity* target, StatusType type, int stacks);
void drawCards(int count);
CardPile& getHand();          // 供"学者的笔记"判断手牌是否为空

// model/Card.h
static Card* create(const CardDef& def);
```

另外需要 A 在 `CardEffect` 工厂里实现 `EffectKind::DetonatePoison`（消耗目标全部中毒层数、造成等量伤害并清空）。

**提供给 C 使用**：

- 显示角色：`Entity::getHp() / getMaxHp() / getBlock() / getStatuses()`
- 显示意图：`Enemy::getIntent()->describe(player)`、`previewDamage(player)`
- 卡面：`CardDatabase::find(id)` 返回的 `CardDef`（名字、描述、费用、主色）
- 选人界面：`CharacterDatabase::all()`
- 地图：`MapDatabase::chapterOne()`（节点坐标直接用）
- 遗物栏：`RelicDatabase::find(id)`

**给 A 的提醒**：

- 敌人回合调用顺序建议：`enemy->executeIntent(battle)` → `enemy->onTurnEnd()` → `enemy->planNextIntent(player)`；
- 玩家回合开始调用 `player->onTurnStart()`，结束调用 `player->onTurnEnd()`；
- `Entity::takeDamage` 内部已经算了力量/虚弱/易伤，**`Battle::dealDamage` 不要再乘一遍**。

---

## 5. 自测建议（不依赖 UI）

在 A 的 `Battle` 完成前，可以先写一个临时的 `TestsScene` 或直接用一个 `main` 函数（Windows 下也可以先写在 `HelloWorldScene` 里）验证：

1. **伤害公式**：`strike` 打无状态敌人 = 6；敌人挂 2 层易伤 = 9；攻击者 3 力量 = 9；再挂虚弱 = 6（`(6+3)*0.75=6.75→6`）。
2. **护甲**：`addBlock(5)` 后挨 7 点伤害 → 掉 2 血、护甲归零；`onTurnStart` 后护甲为 0。
3. **铁甲战士**：`addBlock(9)` 后 `onTurnStart()` → 护甲 = 5（向上取整）。
4. **中毒**：挂 3 层，跑两次 `onTurnEnd` → 依次掉 3、2 血，层数归零后移除。
5. **意图描述**：`jaw_worm` 第一个意图应显示"攻击 11"；`cultist` 在玩家 `addBlock(12)` 后应显示"破防 9"。
6. **数据表**：`CardDatabase::findMany` 对不存在的 id 会打 `CCLOG`，把角色初始牌组跑一遍能查出拼写错误。
7. **地图**：`MapDatabase::chapterOne().nodes.size() == 15`，且 `next` 里的 id 都存在。

---

## 6. 必须登记到 CMakeLists.txt 的文件

**每新增一个 `.cpp` 都要加一行**，否则 configure 或链接阶段会报错。把下面两段合并进现有的 `list(APPEND GAME_SOURCE ...)` 和 `list(APPEND GAME_HEADER ...)`：

```cmake
list(APPEND GAME_SOURCE
     # ---- B 模块：model ----
     Classes/model/Entity.cpp
     Classes/model/StatusEffect.cpp
     Classes/model/Player.cpp
     Classes/model/Enemy.cpp
     Classes/model/EnemyIntent.cpp
     Classes/model/Relic.cpp

     # ---- B 模块：data ----
     Classes/data/CardDatabase.cpp
     Classes/data/CardFactory.cpp
     Classes/data/EnemyDatabase.cpp
     Classes/data/RelicDatabase.cpp
     Classes/data/CharacterDatabase.cpp
     Classes/data/MapDatabase.cpp
     Classes/data/RewardPool.cpp
     )

list(APPEND GAME_HEADER
     # ---- B 模块：model ----
     Classes/model/Entity.h
     Classes/model/StatusEffect.h
     Classes/model/Player.h
     Classes/model/Enemy.h
     Classes/model/EnemyIntent.h
     Classes/model/Relic.h

     # ---- B 模块：data ----
     Classes/data/CardDef.h
     Classes/data/CardDatabase.h
     Classes/data/CardFactory.h
     Classes/data/EnemyDef.h
     Classes/data/EnemyDatabase.h
     Classes/data/RelicDef.h
     Classes/data/RelicDatabase.h
     Classes/data/CharacterDef.h
     Classes/data/CharacterDatabase.h
     Classes/data/MapDef.h
     Classes/data/MapDatabase.h
     Classes/data/RewardPool.h
     )
```

改完 CMake 记得重新生成 VS 工程（否则新文件不会出现在解决方案里）。
