# 内容扩展的接口与分工总结（B 给 A / C 看）

> 版本：v1.0（2026-12-14）  
> 作者：B  
> 目的：B 接下来要设计奶龙的蓝卡/金卡、遗物、敌人；先把"谁提供什么、谁缺什么、现在各自该做什么"对齐，避免返工。  
> 说明：本文只写接口和分工，具体卡牌/遗物/敌人的数值与机制由 B 设计确认后再给，不在本文里。

---

## 1. 当前代码现状（已核对）

### 1.1 卡牌与结算（A 的 `Classes/battle/`）

- `Card.h`：字段齐全（`id/name/cost/damage/block/description/type/target/rarity/retain/exhaust/effects/upgradedCost/upgradedRetain/upgradedEffects`）。
- 现有**效果词表**（`EffectKind`）：`Damage`、`DamageAll`、`Block`、`Draw`、`GainEnergy`、`ApplyStatus`、`EnterStance`、`ExitStance`。
- 现有**条件**（`EffectCondition`）：`TargetIntentAttack`、`TargetIntentNotAttack`、`InStanceCalm`。
- 现有**重复方式**（`RepeatMode`）：`Once`、`Times`、`PerEnemy`。
- 现有**目标**（`CardTarget`）：`None`、`Self`、`SingleEnemy`、`AllEnemies`、`RandomEnemy`。
- 现有**状态**（`StatusKind`）：`Vulnerable`、`Weak`、`Strength`、`Dexterity`、`Poison`。
- `Battle` 已支持：多敌人、手牌/抽牌堆/弃牌堆/消耗堆、能量、姿态（平静退出 +2、愤怒 ×2）、格挡、保留、消耗、按敌人数重复、随机目标、条件效果、`BattleObserver` 事件、`writeBackToRun`。
- **升级尚未执行**：`upgradedCost / upgradedEffects / upgradedRetain` 只是存了数据，`effectiveEffects()` 仍只取 `effects`，出牌仍用 `card.cost`。
- **旧接口** `CardEffect.h` 里的 `playCard(card, player, enemy, energy)` 是早期单敌人版本，新 UI 不要用它，统一走 `Battle::playCardFromHand()`。

### 1.2 内容数据（B 的 `Classes/content/`）

| 文件 | 现状 |
| --- | --- |
| `CardDatabase.cpp` | 13 条定义：`strike`、`defend`、`calm`、`wrath`、`milk_egg_card`、`milk_gloom`、`milk_combo`、`milk_laugh`、`glance`、`meditate`、`prostration`、`crescendo`、`prayer` |
| `CharacterDefinition.h` | 只有 `getMilkDragonDefinition()`（奶龙，70 血、12 张初始牌、遗物 `milk_egg`）；**目前没有任何代码调用它**，`HelloWorldScene` 是手写 `RunState` |
| `RelicDefinition.h` | 只有 `milk_egg`；`RelicTrigger` 有三档（BattleStart / CardPlayed / PlayerTurnEnd），但 `RelicEffectKind` 只有 `AddCardToHand / GainEnergy / GainBlock`，没有 `description` 字段 |
| `EntityDatabase.h` | 占位：`getPlayerDefinition()` 30 血、`getEnemyDefinition()` 20 血 slime，**没有意图数据** |

### 1.3 战斗里的两个硬编码（阻塞 B）

1. `Battle::start()` 里遗物校验写死 `if (id != "milk_egg") return false;`，其他遗物会被拒绝；`CardPlayed`、`PlayerTurnEnd` 两个触发时机没有分发。
2. 敌人意图只能由外部调 `Battle::setEnemyIntent(index, attacking, damage)` 手动设置，`runEnemyTurn()` 只会执行单次攻击；没有多段、加护甲、加状态、条件意图、首领二阶段，也没有查询当前意图的接口给 UI。

### 1.4 UI（C 的 `Classes/scene/`、`Classes/ui/`）

- 已有：主菜单、第一章地图（`MainMenuScene`、`MapScene`、`MapNodeView`、`MapViewData`、`SceneRouter`、`ui/Theme`、`ui/Art`、`ui/UiButton`、`ui/Toast`）。
- **没有战斗界面**（没有 BattleScene），场景代码目前**没有引用任何 `battle/` 或 `content/` 的头文件**。
- `SceneRouter` 只有 `gotoMainMenu()`、`gotoMap()`；地图上的战斗节点点击后不会进入战斗。
- 设计分辨率：1280×720 + `SHOW_ALL`（C 后续会把窗口放大到 1920×1080，设计分辨率不变）。

### 1.5 不参与编译的文件

`Classes/model/`、`Classes/data/` 是 B 早期的独立设计，**没有登记进 CMakeLists，不参与编译**；当前唯一生效的卡牌/战斗是 `Classes/battle/` + `Classes/content/`。以后请以这两处为准，避免出现两套 Card、两套 Entity。

---

## 2. B 会提供给 A / C 的内容（数据契约）

B 负责填 `Classes/content/` 下的数据；**设计稿会先发给 A/C 确认，再写入代码**。

| 数据 | 文件 | B 提供什么 | 谁使用 |
| --- | --- | --- | --- |
| 卡牌 | `content/CardDatabase.cpp` | 每张牌的 `id`、`name`、`description`、`cost`、`type`、`target`、`rarity`、`retain`、`exhaust`、`effects`（及升级预留） | A 结算；C 显示卡面 |
| 角色 | `content/CharacterDefinition.h` | `id`、`name`、`maxHealth`、`startingDeck`、`startingRelics` | A 建 `RunState`/`Battle`；C 选人界面 |
| 遗物 | `content/RelicDefinition.h` | `id`、`name`、描述、触发时机、效果参数 | A 执行；C 遗物栏 |
| 敌人 | `content/EntityDatabase.h`（待扩展） | `id`、`name`、`maxHealth`、意图循环、阶段数据 | A 执行；C 显示血条/意图 |
| 奖励 | 待定（见 §4） | 奖励池按稀有度抽取（B 提供池子/稀有度分布，A 或 C 调用） | C 奖励界面；A 写回 `RunState` |

**B 的交付约定：**

- 所有 `id` 稳定、唯一，界面和存档只认 `id`，不认中文名；
- 所有卡牌/遗物/敌人都会写中文 `description`，C 直接显示，不需要在 UI 里硬编码文案；
- 需要 A 新增效果/条件时，B 先给"效果需求表"，A 确认后再写进 `CardDatabase.cpp`。

---

## 3. B 需要 A 提供的引擎接口（按优先级）

### P0-1 遗物系统通用化（阻塞：B 的另外两件遗物）

现状：`Battle` 只认 `milk_egg`，只在战斗开始加了牌。需要：

1. `Battle::start` 不再写死 `milk_egg`，按 `id` 查 `RelicDefinition`；未知 id 才拒绝。
2. 三个触发时机都要真正分发：`BattleStart`、`CardPlayed`（需要把打出的 `Card` 传给遗物，才能判断类型）、`PlayerTurnEnd`（需要能读取手牌）。
3. `RelicEffectKind` 需要能表达 B 的遗物效果。建议至少补：`Draw`、`ApplyStatus`（指定 `StatusKind`/层数）、`Heal`（如需要）；可复用现有 `GainBlock`、`GainEnergy`、`AddCardToHand`。
4. 需要"每 N 次触发一次"的计数器（例如"每打出第 3 张攻击牌"）和"手牌为空"这类条件；建议 `RelicEffect` 增加 `everyN`、`requireEmptyHand` 字段，`Battle` 维护 `relicCounters_`。
5. 需要给 C 提供遗物的当前列表（`RunState.relicIds` 已有，Battle 可加 `getRelicIds()`）。

### P0-2 敌人意图数据与执行（阻塞：B 的 2 普通 + 1 首领）

现状：`EntityDefinition` 只有 `id/name/maxHealth`；意图靠 `setEnemyIntent` 手动设置，只会单次攻击。需要 A 先定结构，B 再填数据。建议方向（具体字段可商量）：

```cpp
enum class EnemyIntentKind { Attack, Defend, Buff, Conditional };

struct EnemyIntentSpec {
    EnemyIntentKind kind = EnemyIntentKind::Attack;
    int damage = 0;
    int hits = 1;
    int block = 0;
    battle::StatusKind status = battle::StatusKind::Strength;
    int stacks = 0;
    // 条件意图：玩家护甲达到阈值时改用另一组数值
    int conditionPlayerBlock = 0;
    int altDamage = 0;
};

struct EnemyDefinition {
    std::string id;
    std::string name;
    int maxHealth = 0;
    std::vector<EnemyIntentSpec> pattern;      // 循环
    float phaseTwoThreshold = 0.f;             // >0 才启用二阶段
    std::vector<EnemyIntentSpec> phaseTwoPattern;
};
```

需要 `Battle` 做到：

1. 按 `pattern` 循环规划下一回合意图（在敌人行动后/回合结束时推进）；
2. 执行攻击（含多段）、加护甲、加状态、条件意图；支持"攻击 + 护甲"这种一次多效果；
3. 首领血量跨过阈值时切换二阶段（只切一次）；
4. 把当前意图暴露给 C（至少：类型、数值、描述文本），替换现在的 `intentAttack/attackDamage` 手填方式。

### P0-3 卡牌效果词表扩展（阻塞：B 的蓝卡/金卡）

当前词表见 §1.1。B 设计蓝金卡时，**凡是超出下面范围的都会先列出来给 A**：

- 新效果（例如"把一张牌加入手牌"需要 `EffectSpec.cardId` 字段，目前 `EffectSpec` 没有字符串字段）；
- 新条件（例如"在愤怒中"这类姿态条件目前只有 `InStanceCalm`）；
- 新的目标/重复方式。

流程：B 给设计表 → A 回复"哪些现有字段能表达、哪些需要新增枚举/字段" → A 实现 → B 填数据。请不要让 B 用现有字段硬凑语义不对的效果。

### P0-4 升级执行（如果本期做升级）

现在 `upgradedCost / upgradedEffects / upgradedRetain` 只是数据，出牌不生效。如果本期要支持升级，需要 A 在结算时按"这张牌是否已升级"取对应费用/效果/保留；数据 B 已经预留，不用改表结构。**是否本期做，请 A/C 确认。**

### P1-1 奖励与稀有度

`CardRarity` 字段已有，但没有按稀有度抽奖励的接口。需要（A 或 C 实现都可以，建议放 `content` 由 B 提供池子）：

- `rollRewardCards(count, minRarity, rng)` 之类的接口；
- 奖励选中后把卡 `id` 加进 `RunState.deckCardIds`。

### P1-2 战斗与 `RunState` 的连接

- `CharacterDefinition` 目前没人调用：请 A（或 C）在开始游戏时用 `getMilkDragonDefinition()` 生成 `RunState`（角色 id、最大生命、初始牌组、遗物），替换 `HelloWorldScene` 里的手写版本。
- 战斗结束 `writeBackToRun()` 已有，奖励加牌后需要把新牌组写回 `RunState`。

### P1-3 给 C 的战斗查询与事件

`Battle` 已有 `getPlayer()/getEnemies()/getTurnState()/getCardPile()/getStance()/getResult()/isFinished()` 和 `BattleObserver`（`BattleStarted/HandChanged/PlayerChanged/EnemyChanged/TurnChanged/BattleFinished`）。C 做战斗界面时如果还需要更细的事件（如"某张牌结算完成""姿态变化""敌人意图变化"），请 A/C 直接对齐，尽量只增不改。

---

## 4. B 需要 C 提供 / 确认的东西

1. **战斗界面（BattleScene）**：目前完全没有。C 需要新建并读取 `Battle` 的查询接口、订阅 `BattleObserver`。界面至少要显示：手牌（费用/名称/描述/类型/是否保留）、能量、当前姿态、抽牌堆/弃牌堆数量、每个敌人的生命/护甲/状态/意图、遗物栏、结束回合按钮、选择目标的方式。
2. **卡面需要哪些字段**：除了 `name/cost/description`，是否还要 `type`（攻击/技能/能力）配色、`rarity` 配色、`retain/exhaust` 标记、升级后描述？B 可以在 `Card` 里把这些文本都填好，C 只负责排版。
3. **卡牌框尺寸与稀有度颜色**：在 1280×720 下卡牌宽高、手牌间距、稀有度（Starter/Common/Uncommon/Rare）对应的颜色，由 C 定，B 的卡牌数据不依赖这些。
4. **遗物栏字段**：C 需要 `RelicDefinition` 增加 `description`（以及是否需要 `icon` 或颜色）吗？请 C 给一个字段清单，B 来填。
5. **敌人意图的显示文本**：例如"攻击 11""防御 12""力量 +3""破防 9"——由 A 的意图数据提供结构化数值、B 提供中文名，C 拼文本，还是 A 直接给 `describe()`？请确认由谁负责。
6. **奖励界面与选人界面**：C 需要 `CardDatabase` 按稀有度查询、`CharacterDefinition` 读取角色信息；奖励三选一是否由 C 做界面、B 提供池子？
7. **地图到战斗的跳转**：`SceneRouter` 目前只有 `gotoMainMenu/gotoMap`，请 C 增加"进入战斗"的入口，并确认战斗需要哪些参数（敌人 id 列表等）。

---

## 5. 现在 A / C 分别该做什么（按优先级）

### A 现在做

1. **遗物通用分发**：去掉 `milk_egg` 硬编码；三档触发；补 `Draw/ApplyStatus` 等效果、`everyN` 计数、手牌判空、`CardPlayed` 传卡牌上下文。（阻塞 B 的 2 件遗物）
2. **敌人意图数据与执行**：定 `EnemyDefinition/EnemyIntentSpec` 结构；实现意图规划、执行（多段/护甲/状态/条件/二阶段）和意图查询。（阻塞 B 的 2 普通 + 1 首领）
3. **核对卡牌效果词表**：B 的蓝金卡设计表发来后，明确哪些能用现有 `EffectKind/EffectCondition` 表达，哪些需要新增（如 `AddCardToHand`、`InStanceWrath`、`cardId` 字段），并实现。
4. **（若本期做）升级执行**：按 `upgraded` 取费用/效果/保留。
5. **奖励接口**：按 `CardRarity` 抽奖励牌，和 C 的奖励界面衔接。
6. 保持 `Battle` 公共查询和 `BattleObserver` 稳定，供 C 接战斗界面。

### C 现在做

1. **BattleScene（战斗界面）**：手牌、能量、姿态、敌人血条/护甲/状态/意图、遗物栏、结束回合、选目标出牌；订阅 `BattleObserver` 刷新。
2. **SceneRouter 增加进入战斗**，把地图上的战斗节点点击接到 `BattleScene`。
3. **选人界面（奶龙）** 和 **战后奖励三选一**（读 `CharacterDefinition` / `CardDatabase`）。
4. 给 B 一份"UI 需要的数据字段清单"：卡面、遗物、敌人意图分别需要哪些字段/文案/图标，以及 1280×720 下的卡牌尺寸与稀有度配色。
5. 确认设计分辨率：窗口放大到 1920×1080 时，设计分辨率保持 1280×720 不变（只改窗口尺寸），避免现有 UI 坐标全部乘系数。

### B 现在做

1. 由 B 本人完成奶龙蓝卡/金卡、遗物、敌人的数值与机制设计；
2. 设计表先发 A/C 确认（效果能不能表达、UI 需要什么字段），确认后再写入 `content/`；
3. 给 A 一份"需要新增的效果/条件"清单，给 C 一份"卡牌/遗物/敌人文本与 id 清单"；
4. 第二角色暂缓，等奶龙收尾后再定。

---

## 6. 需要 A / C 回复的确认项

| # | 问题 | 需要谁回答 |
| --- | --- | --- |
| 1 | 遗物效果/计数器/手牌判空的字段方案是否接受？`RelicDefinition` 是否加 `description`？ | A |
| 2 | 敌人意图的数据结构（`EnemyDefinition/EnemyIntentSpec`）是否按 §3 的方向做？是否支持一次多效果？ | A |
| 3 | 卡牌效果词表扩展的流程是否同意？B 给表后多久能加好？ | A |
| 4 | 升级系统本期做不做？ | A + C |
| 5 | 奖励抽卡（按稀有度）由 A 还是 C 实现？ | A + C |
| 6 | 战斗界面需要哪些字段、卡牌尺寸与稀有度颜色、意图文本由谁拼？ | C |
| 7 | 战斗结束后的 RunState 写回与奖励加牌由谁接？ | A + C |
| 8 | 第二个角色什么时候开始设计？ | 全组 |

---

## 7. 一句话版本

- **B 给 A/C**：稳定的 `id`、卡牌/角色/遗物/敌人的数据与中文描述（先设计表，确认后写入 `content/`）。
- **A 给 B**：遗物三档分发与效果、敌人意图数据结构与执行、卡牌效果词表扩展、升级执行、奖励抽卡接口。
- **C 给 B**：战斗界面（目前没有）、卡面/遗物/意图需要的数据字段清单、奖励与选人界面、地图进战斗的入口。
- **现在最急的三件事**：A 做遗物分发和敌人意图；C 做 BattleScene 并接地图战斗节点；B 完成蓝金卡/遗物/敌人的设计表并发给 A/C 确认。
