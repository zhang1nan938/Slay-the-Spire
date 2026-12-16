# 角色设计：奶龙（Milk Dragon）

> 版本：v0.1（2026-12-09）  
> 负责人：B（角色 / 卡牌 / 遗物数据）  
> 状态：**设计稿**。A 当前的 `battle::Card`（id/name/cost/damage/block）无法表达本角色的机制，需先按 §6 扩展接口再写数据。  
> 参考：`Docs/A_B卡牌接口说明.md`（A 提供）、`Docs/Architecture.md`（整体架构）

---

## 1. 角色概览

| 项目 | 内容 |
| --- | --- |
| 角色 id | `milk_dragon` |
| 名称 | 奶龙 |
| 初始生命 | 70 |
| 初始遗物 | 奶蛋（`milk_egg`） |
| 初始牌组 | 12 张：5 打击、5 防御、1 平静、1 愤怒 |
| 核心机制 | 姿态切换（平静 / 愤怒） |
| 设计参考 | 《杀戮尖塔》观者（Watcher）的 Calm / Wrath |

> 说明：需求原文写的是"初始 12 张手牌"，按牌组理解——战斗开始时抽 5 张，牌组是 12 张。

---

## 2. 姿态规则（必须先定死，A 的结算要按这个实现）

### 2.1 状态

| 姿态 | 效果 |
| --- | --- |
| 无 | 无修正 |
| 平静 Calm | 退出平静时，获得 **2 点能量** |
| 愤怒 Wrath | 在愤怒中，造成的伤害 ×2，受到的伤害 ×2 |

### 2.2 进入与退出

1. 进入任意姿态时，若当前已在某个姿态，**先退出当前姿态**（触发退出效果），再进入新姿态。
2. 即使进入的是当前同名姿态，也按"先退出、再进入"处理（所以平静中再打平静，会先拿 2 点能量再回到平静）。
3. 退出平静：立即 +2 能量。退出愤怒：无额外效果。
4. 退出姿态不会清除已有的格挡、状态层数。

### 2.3 伤害结算顺序

```
基础伤害
  + 攻击方力量
  × 攻击方虚弱（0.75）
  × 目标易伤（1.5）
  × 攻击方愤怒（2.0，造成伤害时）
  × 目标愤怒（2.0，受到伤害时，仅玩家有）
  → 向下取整 → 先扣护甲 → 再扣生命
```

格挡不受愤怒影响。整数运算写法：×2 直接用 `*2`，×1.5 用 `*3/2`，×0.75 用 `*3/4`。

所有倍率按顺序乘完后**只向下取整一次**，不要每一步分别取整（A 2026-12-14 确认）。

### 2.4 与卡牌的交互

- 平静中打出"奶龙大笑"：出牌开始时判断一次是否在平静，两个效果（退出平静、抽 3 张）**共用这次判断**；退出平静按 §2.2 同样 +2 能量。
- 愤怒牌（"愤怒"）先结算伤害、再进入愤怒，所以本次伤害**不吃** ×2；只有在愤怒中打出的下一次攻击才翻倍。
- 姿态本身不限制出牌，卡片是否可用只看能量和文字条件。

---

## 3. 卡表

### 3.1 初始牌（沿用全局定义）

按你的选择，奶龙直接使用全局的 `strike` / `defend`，基础数值为 A 示例里的 6 / 5，不新建 5 点伤害的版本。

| id | 名称 | 类型 | 目标 | 费用 | 基础效果 | 升级 | 稀有度 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `strike` | 打击 | 攻击 | 单体 | 1 | 造成 6 点伤害 | 全局统一（暂记 9） | Starter |
| `defend` | 防御 | 技能 | 无 | 1 | 获得 5 点护甲 | 全局统一（暂记 8） | Starter |

> 注意：这与最初设定的"打击 5/升级 9、防御 5/升级 8"不同。既然选了沿用全局数值，基础值就按 6/5；升级值需要全组统一（升级他人也会用到同一张卡）。当前 A 的测试按 `strike` 6 写，不能改成 5。

### 3.2 角色初始专属牌

| id | 名称 | 类型 | 目标 | 费用 | 基础效果 | 升级 | 稀有度 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `calm` | 平静 | 技能 | 无 | 2 | 获得 8 点护甲，进入平静 | 费用 1 | Starter |
| `wrath` | 愤怒 | 攻击 | 单体 | 2 | 造成 9 点伤害，进入愤怒 | 费用 1 | Starter |

### 3.3 奖励牌（白卡，全部 Common）

| id | 名称 | 类型 | 目标 | 费用 | 基础效果 | 升级 | 标志 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `milk_gloom` | 奶龙忧郁 | 技能 | 无 | 2 | 获得 12 点护甲 | 护甲 16 | 保留 |
| `milk_combo` | 奶龙连击 | 攻击 | 随机敌人 | 1 | 随机对敌人造成 3 点伤害，共 3 次 | 4 次 | — |
| `milk_laugh` | 奶龙大笑 | 技能 | 无 | 1 | 若在平静：退出平静并抽 3 张牌 | 获得"保留" | — |
| `glance` | 惊鸿一瞥 | 攻击 | 全体 | 1 | 每个敌人触发一次"对全体造成 10 点伤害" | 12 点 | — |
| `meditate` | 沉思 | 技能 | 无 | 1 | 进入平静 | 费用 0 | 保留、消耗 |
| `prostration` | 五体投地 | 攻击 | 单体 | 1 | 造成 5 点伤害、获得 5 点护甲；目标意图为攻击则施加 1 层虚弱，否则施加 1 层易伤 | 伤害/护甲 7 | — |
| `crescendo` | 渐强 | 技能 | 无 | 1 | 进入愤怒 | 费用 0 | 保留、消耗 |
| `prayer` | 祈祷 | 技能 | 全体 | 1 | 所有敌人获得 1 层易伤和 1 层虚弱 | 2 层 | — |

### 3.4 专属生成牌（不进奖励池）

| id | 名称 | 类型 | 目标 | 费用 | 效果 | 标志 |
| --- | --- | --- | --- | --- | --- | --- |
| `milk_egg_card` | 奶蛋 | 技能 | 无 | 0 | 获得 1 点能量 | 保留 |

> 打出的奶蛋会进弃牌堆；"保留"只在没打出的情况下生效。奶蛋是 0 费获得 1 能量，**每打出一次净增加 1 点能量**（A 2026-12-14 确认；此前的"净收益为 0"写法作废）。

### 3.5 关于"惊鸿一瞥"的结算

你确认的口径是：**1 费，每个敌人各触发一次"对全体 10 点"**。

- 1 个敌人：全体（只有它）受 10 点，结算 1 次。
- 2 个敌人：结算 2 次，每个敌人各受 20 点。
- 0 个敌人：不结算。

重复次数取**出牌开始时存活敌人的数量**；每一轮只对仍然存活的敌人结算，中途死亡的不再计入（A 2026-12-14 确认）。升级后每次的数值从 10 变 12。

---

## 4. 遗物：奶蛋（`milk_egg`）

| 项目 | 内容 |
| --- | --- |
| id | `milk_egg` |
| 名称 | 奶蛋 |
| 触发时机 | 战斗开始（BattleStart） |
| 效果 | 向手牌加入 1 张 `milk_egg_card` |
| 触发顺序 | 在初始抽牌之后（这样奶蛋不会被算进起手 5 张） |

> 若手牌已满 10 张，加入的牌进入弃牌堆；战斗开始时手牌为空，实际不会触发。规则写清楚是为了以后遗物组合。

---

## 5. 初始牌组展开

```text
strike × 5
defend × 5
calm   × 1
wrath  × 1
```

共 12 张。角色选择界面显示"生命 70 / 初始遗物 奶蛋 / 核心机制 姿态切换"。

---

## 6. 需要 A 扩展的接口（关键）

当前 `battle::Card` 只有 `id/name/cost/damage/block`，`playCard()` 只结算伤害和防御，且只支持一个敌人。奶龙至少需要下面这些。建议保持"全组唯一 Card"，在它上面做**增量扩展**，不要另起一套。

### 6.1 Card 结构

```cpp
enum class CardType   { Attack, Skill, Power };
enum class CardTarget { None, SingleEnemy, AllEnemies, RandomEnemy };
enum class CardRarity { Starter, Common, Uncommon, Rare };
enum class StanceKind { None, Calm, Wrath };

enum class EffectKind
{
    Damage, DamageAll, Block, Draw, GainEnergy,
    ApplyStatus, EnterStance, ExitStance,
};

enum class StatusKind { Vulnerable, Weak, Strength, Dexterity, Poison };

// 效果条件：五体投地 / 大笑需要
enum class EffectCondition
{
    None,
    TargetIntentAttack,     // 目标意图是攻击
    TargetIntentNotAttack,  // 目标意图不是攻击
    InStanceCalm,           // 自己处于平静
};

// 重复方式：连击 / 惊鸿一瞥需要
enum class RepeatMode { Once, Times, PerEnemy };

struct EffectSpec
{
    EffectKind      kind        = EffectKind::Damage;
    int             amount      = 0;
    int             times       = 1;                     // RepeatMode::Times 时用
    StatusKind      status      = StatusKind::Vulnerable;
    int             statusStacks = 0;
    StanceKind      stance      = StanceKind::None;
    EffectCondition condition   = EffectCondition::None;
    RepeatMode      repeat      = RepeatMode::Once;
    CardTarget      target      = CardTarget::None;      // 覆盖卡牌默认目标
};

struct Card
{
    std::string id;
    std::string name;
    std::string description;
    int cost = 0;
    CardType   type   = CardType::Attack;
    CardTarget target = CardTarget::None;
    CardRarity rarity = CardRarity::Common;
    bool retain  = false;
    bool exhaust = false;
    std::vector<EffectSpec> effects;

    // 升级预留：本期只存数据，不结算
    int  upgradedCost = -1;                 // -1 表示费用不变
    bool upgradedRetain = false;
    std::vector<EffectSpec> upgradedEffects;

    // 兼容 A 现有字段：effects 为空时，按 damage/block 结算
    int damage = 0;
    int block  = 0;
};
```

### 6.2 战斗状态与出牌

A 现在的签名 `playCard(card, player, enemy, energy)` 只够单敌人、单效果。建议改成：

```cpp
struct BattleState
{
    Player  player;                 // 建议直接复用 B 的 Entity/Player，而不是另造 Combatant
    std::vector<Enemy> enemies;     // Enemy 里有意图、状态
    int energy = 3;
    StanceKind stance = StanceKind::None;
    std::vector<Card> hand, drawPile, discardPile, exhaustPile;
    std::vector<Relic> relics;
    std::mt19937 rng;               // 随机目标、洗牌
};

PlayCardResult playCard(const Card& card, BattleState& battle, int targetIndex);
```

`playCard` 需要按顺序完成：

1. 校验（能量、目标、是否已结束）；
2. 扣能量；
3. 遍历 `effects`，按 `condition` / `repeat` / `target` 结算；
4. 结算姿态（进入/退出，平静退出 +2 能量）；
5. 把牌移入弃牌堆 / 消耗堆（`exhaust`）。

### 6.3 需要新增的函数

| 函数 | 用途 | 谁用 |
| --- | --- | --- |
| `enterStance(BattleState&, StanceKind)` | 进入姿态（先退出旧姿态） | 平静 / 愤怒 / 沉思 / 渐强 |
| `exitStance(BattleState&)` | 退出姿态，平静时 +2 能量 | 大笑 / 进入新姿态时 |
| `drawCards(BattleState&, int)` | 抽牌，抽牌堆空时洗弃牌堆 | 大笑 |
| `addCardToHand(BattleState&, const Card&)` | 战斗开始加奶蛋 | 奶蛋遗物 |
| `isEnemyAttacking(const BattleState&, int)` | 读目标意图 | 五体投地 |
| `computeDamage(source, target, base)` | 统一伤害公式（含姿态、状态） | Damage / DamageAll |
| `playCard` 内随机目标 | `RandomEnemy` 每次命中随机选活着的敌人 | 奶龙连击 |

### 6.4 回合与手牌（当前完全没有）

A 的说明里写了"尚未包含抽牌、弃牌和回合流程"，但奶龙依赖它们：

- 回合结束：手牌中的**非保留**牌进弃牌堆，保留牌留在手里；
- 回合开始：护甲清零（按当前规则）、能量回满、抽 5；
- 消耗牌：打出后进消耗堆，本场不再出现；
- 洗牌：抽牌堆空时把弃牌堆放回并洗匀。

这些不做，平静/愤怒以外的牌（大笑、沉思、渐强、奶蛋）都无法正常工作。

### 6.5 与 B 现有类的关系

B 已经有 `Entity`（生命/护甲/状态）、`Player`（能量）、`Enemy`（意图）、`StatusEffect`（易伤/虚弱/力量/敏捷/中毒）、`Relic`（三个触发时机）。建议 A 的 `BattleState` **直接使用这些类**，而不是另写 `Combatant`，否则状态、意图、遗物要维护两套。奶龙需要的姿态可以直接作为 `Player` 的一个字段：

```cpp
// model/Player.h（B 负责）
StanceKind getStance() const;
void setStance(StanceKind stance);
```

伤害公式里的愤怒修正加在 `Entity::calculateOutgoingDamage` / `calculateIncomingDamage`，与现有状态顺序保持 §2.3 的定义。

---

## 7. 数据落点（接口扩展完成后）

| 数据 | 文件 | 负责人 |
| --- | --- | --- |
| 卡牌表（含奶龙 12 张 + 生成牌） | `Classes/content/CardDatabase.cpp` | B |
| 角色（70 血、初始牌组、初始遗物） | `Classes/data/CharacterDatabase.cpp` | B |
| 遗物奶蛋 | `Classes/model/Relic.cpp` + `data/RelicDatabase.cpp` | B |
| 姿态状态与伤害修正 | `Classes/model/Player` / `Entity` | B |
| 结算、手牌、回合流程 | `Classes/battle/CardEffect.cpp` / `Battle` | A |
| 姿态/能量/手牌 UI | `view/` 与场景 | C |

---

## 8. 待确认事项

1. **大笑在非平静时**：仍然可以打出（扣 1 费、无效果），还是要求必须处于平静才能打？当前设计按"可打出、无效果"。
2. **大笑退出平静是否给 2 点能量**：按 §2.2，任何退出平静都给 +2 能量，所以大笑会同时回 2 能量并抽 3 张。若你觉得太强，可以改成"大笑退出平静不给能量"。
3. **打击/防御的升级值**：现在基础沿用全局 6/5，升级值（9/8）需要 A 在全局卡表里统一，会影响所有角色。
4. **奶蛋遗物是否算作业要求的 3 件遗物之一**：它覆盖"战斗开始"时机，如果算，另外两件要覆盖出牌和回合结束。
5. **手牌上限**：加入奶蛋时若超过 10 张怎么处理（当前按进入弃牌堆）。
6. **惊鸿一瞥的稀有度**：按"白卡"暂定 Common。

---

## 9. 建议实施顺序

1. A 按 §6 扩展 `Card` 与 `BattleState`，先支持 `Damage / DamageAll / Block / ApplyStatus` 和姿态；
2. B 补 `content/CardDatabase` 中奶龙的 12 张牌（先只填基础值），并在 `CharacterDatabase` 注册角色、在 `RelicDatabase` 注册奶蛋；
3. A 补手牌/抽弃/回合结束与保留、消耗，打通"奶蛋加入手牌 → 打出 → 抽牌 → 结算"；
4. C 加姿态指示、能量、意图、保留标记；
5. 最后再加升级（数据字段已预留，不用改表结构）。

在此之前，奶龙只能停留在数据表层面，无法真正战斗——因为姿态、手牌、意图、状态四套系统在 A 的当前接口里都还没有。建议把这份文档直接发给 A，先在群里把 §6 的字段和 §8 的问题定下来，再各自动手。
