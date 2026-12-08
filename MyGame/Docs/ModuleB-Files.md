# B 模块逐文件说明

> 配套：`Docs/ModuleB.md`（交接清单）、`Docs/Architecture.md`（整体架构）  
> 范围：`Classes/model/`（6 组，12 个文件）与 `Classes/data/`（19 个文件）  
> 每个文件都按「作用 → 里面有什么 → 你需要做什么 → 谁在用」说明。

---

## 0. 先看整体：这些类是怎么串起来的

```
选角色     CharacterDatabase::createPlayer("ironclad")
           └─ Player::create(def) → Ironclad（或 Silent）

进战斗     EnemyDatabase::createEnemy("jaw_worm")
           └─ Enemy::init → planNextIntent → EnemyIntent::create
              （之后每个敌人回合：executeIntent → onTurnEnd → planNextIntent）

出牌       CardFactory::create("strike")  ← 等 A 的 Card
           └─ Card::play（A 的实现）
              └─ CardEffect::apply（A 的实现）
                 └─ Battle::dealDamage（A 的实现）
                    └─ Entity::takeDamage（B，已实现）

回合结束   Entity::onTurnEnd → StatusEffect::onTurnEnd（中毒）→ 状态 -1 层

战后奖励   RewardPool::roll(3, rng)  → 三选一，结果进 RunState（A）

地图       MapDatabase::chapterOne() → C 的 MapScene 画节点
```

一句话记法：**B 负责"世界里有什么"（角色/敌人/卡/遗物/地图数据）和"这些实体怎么活着"（血量、护甲、状态、意图）；A 负责"回合怎么转、牌怎么打、伤害怎么发事件"。**

---

## 1. 模型层 `Classes/model`

### `model/Entity.h`

**作用**：玩家和敌人的公共基类。只放双方都有的东西：生命、护甲、状态集合，以及由它们推导出的数值修正。

**里面有什么**：

- `class Entity : public cocos2d::Ref`
- 数据成员：`int _hp`、`int _maxHp`、`int _block`、`cocos2d::Vector<StatusEffect*> _statuses`
- 查询：`isAlive()`、`getHp()`、`getMaxHp()`、`getBlock()`
- 护甲：`addBlock(int)`、`clearBlock()`
- 生命：`takeDamage(int raw, Entity* source)`、`loseHp(int)`、`heal(int)`
- 状态：`addStatus(StatusType, int)`、`getStatusStacks(StatusType)`、`hasStatus(StatusType)`、`getStatuses()`
- 数值修正：`calculateOutgoingDamage()`、`calculateIncomingDamage()`、`calculateBlockGained()`
- 回合钩子：`virtual onTurnStart()`、`virtual onTurnEnd()`
- 纯虚：`virtual std::string getName() const = 0`
- 构造函数是 `protected`（Entity 是抽象类，不能直接实例化），析构函数 `public virtual`

**你需要做什么**：**不需要再实现**，全部可用。以后要加"护甲穿透""伤害减免"这类通用属性，可以在这里加虚函数；但不要往 Entity 里塞"金币""牌组"这种只属于玩家的东西，那些属于 `Player` 或 A 的 `RunState`。

**谁在用**：A（Battle 调用 `takeDamage` / `onTurnStart` / `onTurnEnd`，读 hp、block、状态），C（EntityView 显示血条与状态图标）。

---

### `model/Entity.cpp`

**作用**：上面那些函数的实现，是整个 B 模块最核心的算法文件。

**里面有什么**：

- `takeDamage` 四步：出手方修正 → 承伤方修正 → 护甲吸收 → 扣血，返回实际掉血值
- `loseHp`：无视护甲扣血（给中毒用）
- `heal`：不超过最大生命
- `addBlock`：只加数值，敏捷由 Battle 在调用前处理
- `addStatus`：同名叠层；层数 ≤0 时从容器移除；新状态才创建对象
- `getStatusStacks` / `hasStatus`：遍历状态集合
- `calculateOutgoingDamage`：写死顺序 `{Strength, Weak}` 依次调用状态钩子
- `calculateIncomingDamage`：`{Vulnerable}`
- `calculateBlockGained`：`{Dexterity}`
- `onTurnStart`：清空护甲
- `onTurnEnd`：先让每个状态结算（中毒扣血），再倒序递减层数并移除归零的

**你需要做什么**：**不需要再实现**。如果要调整公式（比如加"伤害下限 0"之外的规则），只改这里，别在 CardEffect 或 Relic 里另写一份。

**谁在用**：所有人，间接。

---

### `model/StatusEffect.h`

**作用**：状态的抽象与五种具体状态；同时定义 `StatusType` 枚举（数据层也会用到）。

**里面有什么**：

- `enum class StatusType { Strength, Dexterity, Vulnerable, Weak, Poison }`
- `class StatusEffect : public cocos2d::Ref`
  - `static StatusEffect* create(StatusType, int stacks)`：工厂
  - `static const char* nameOf(StatusType)`：中文名（意图描述会用到）
  - 纯虚：`type()`、`name()`、`isDebuff()`
  - 可覆盖：`modifyOutgoingDamage`、`modifyIncomingDamage`、`modifyBlockGained`、`onTurnEnd`、`decaysOnTurnEnd`
  - 层数：`getStacks`、`setStacks`、`addStacks`
- 五个子类：`StrengthEffect`、`DexterityEffect`、`VulnerableEffect`、`WeakEffect`、`PoisonEffect`

**你需要做什么**：**不需要再实现**。以后加新状态（比如"荆棘：受到攻击时反伤"）时：

1. 在 `StatusType` 加一项；
2. 加一个子类，重写需要的行为；
3. 在 `StatusEffect::create` 的 `switch` 里加 `case`；
4. 想清楚它属于"加法"还是"乘法"，决定要不要进 Entity 里的固定顺序数组。

**谁在用**：Entity（持有与遍历）、C（显示状态层数）、CardDef（效果里指定 `StatusType`）。

---

### `model/StatusEffect.cpp`

**作用**：状态工厂与数值计算。

**里面有什么**：

- `create`：`switch` 造子类 → 设层数 → `autorelease`
- `nameOf`：类型 → 中文名
- `setStacks`（不允许负数）、`addStacks`
- `StrengthEffect::modifyOutgoingDamage`：`damage + _stacks`
- `DexterityEffect::modifyBlockGained`：`block + _stacks`
- `VulnerableEffect::modifyIncomingDamage`：`(damage * 3) / 2`（×1.5 的整数写法）
- `WeakEffect::modifyOutgoingDamage`：`(damage * 3) / 4`（×0.75）
- `PoisonEffect::onTurnEnd`：`owner->loseHp(_stacks)`

**你需要做什么**：一处 TODO —— 中毒目前直接扣血，没有走 Battle，所以不会发事件、不会进战斗日志。等 A 提供"无视护甲的伤害结算入口"后改成走 Battle（文件里 TODO 注释写了目标写法）。其余已完成。

**谁在用**：Entity。

---

### `model/Player.h`

**作用**：玩家实体。在 Entity 之上加能量与角色信息；两个角色子类表达专属机制。

**里面有什么**：

- `class Player : public Entity`
  - `static create(const CharacterDef&)`、`init(const CharacterDef&)`
  - 能量：`getEnergy`、`getMaxEnergy`、`gainEnergy`、`spendEnergy`（不足返回 false 且不扣）、`resetEnergy`
  - 角色：`getCharacterId`、`getCharacterDef`
  - `onTurnStart()` 重写：回能量 + 清护甲；`getName()` 重写
  - 成员：`CharacterDef _characterDef`、`int _energy`、`int _maxEnergy = 3`
- `class Ironclad : public Player`：重写 `onTurnStart` 保留一半护甲
- `class Silent : public Player`：重写 `onTurnStart`，目前内容与基类一致，留作扩展点

**你需要做什么**：**不需要再实现**。如果静默猎手要一个"回合开始施加中毒"之类的被动，加在这里；如果某个机制需要响应"出牌"而不是"回合开始"，就得新增虚函数 `onCardPlayed(...)`，并让 A 在 `Card::play` 里调用——这是跨模块改动，先和 A 说。

**谁在用**：A（Battle 持有 Player、扣能量）、C（选人界面显示角色）。

---

### `model/Player.cpp`

**作用**：创建、能量管理、角色回合钩子。

**里面有什么**：

- `Player::create`：按 `def.kind` `switch` 出 `Ironclad` / `Silent`，`init` 成功后 `autorelease`
- `Player::init`：设置 `_characterDef`、`_maxHp/_hp`、能量 3/3
- `gainEnergy`（不超上限）、`spendEnergy`（不足返回 false）、`resetEnergy`
- `Player::onTurnStart`：`resetEnergy()` + `Entity::onTurnStart()`（清护甲）
- `getName`：返回角色名
- `Ironclad::onTurnStart`：先算 `(_block + 1) / 2`，走基类流程，再把保留值加回去
- `Silent::onTurnStart`：直接调基类

**你需要做什么**：**不需要再实现**。注意能量上限目前写死 3，如果以后遗物要加能量，得加 `setMaxEnergy`（现在没有这个接口）。

**谁在用**：CharacterDatabase、A。

---

### `model/Enemy.h`

**作用**：敌人实体 = Entity + 意图循环 + 首领二阶段。

**里面有什么**：

- `static create(const EnemyDef&)`、`init`
- `getDef()`：返回配置
- `planNextIntent(const Entity* player)`：规划下一回合意图
- `getIntent()`：当前意图（UI 读它来显示）
- `executeIntent(Battle&)`：执行当前意图
- `isPhaseTwo()`
- 私有：`currentPattern()`（普通/二阶段循环）、`updatePhase()`（按血量切换）
- 成员：`EnemyDef _def`、`size_t _patternIndex`、`bool _phaseTwo`、`EnemyIntent* _intent`

**你需要做什么**：**不需要再实现**。加新敌人不用改这个类，只加数据；只有"全新的行为"（比如每回合自动回血）才需要在这里加。

**谁在用**：A（敌人回合驱动）、C（显示敌人与意图）。

---

### `model/Enemy.cpp`

**作用**：敌人生成、意图推进、阶段切换。

**里面有什么**：

- `create` / `init`：设血量，**入场立刻 `planNextIntent(nullptr)`**，保证玩家第一回合就能看到意图
- 析构：`CC_SAFE_RELEASE_NULL(_intent)`
- `currentPattern`：二阶段且二阶段数据非空时返回二阶段，否则普通
- `updatePhase`：血量比例 ≤ `phaseThreshold` 时切一次，`_patternIndex` 归零
- `planNextIntent`：取当前循环的下一项 → `EnemyIntent::create(spec, this)` → **retain**（create 返回的是 autorelease 对象）
- `executeIntent`：目前是空的 TODO

**你需要做什么**：打开 `executeIntent`，等 A 的 `Battle::getPlayer()` 到位后，把 `_intent->execute(battle, *this)` 接上（注释里写了完整思路）。

**谁在用**：A。

---

### `model/EnemyIntent.h`

**作用**：把"敌人下一步做什么"做成策略对象。UI 不需要知道具体类型，调 `describe()` 就行。

**里面有什么**：

- 基类 `EnemyIntent : Ref`
  - `static create(const IntentSpec&, const Entity* self)`
  - `kind()`、`describe(const Entity* target)`、`previewDamage(const Entity* target)`、`execute(Battle&, Enemy&)`
- `AttackIntent`：`_damage`、`_hits`、`_self`
- `DefendIntent`：`_block`、`_self`
- `BuffIntent`：`_status`、`_stacks`
- `ConditionalIntent`：`_threshold`、`_baseDamage`、`_altDamage`、`_hits`、`_self`，私有 `targetIsGuarded(target)`

**你需要做什么**：**不需要再实现**。加新意图（如"攻击并中毒"）就加一个子类，在 `EnemyIntent::create` 加 `case`，并在 `IntentSpec` 里补字段。

**谁在用**：Enemy；C 通过 `getIntent()->describe(player)` 显示。

---

### `model/EnemyIntent.cpp`

**作用**：意图工厂、显示文本、伤害预览；执行部分空着。

**里面有什么**：

- `EnemyIntent::create`：按 `IntentKind` 造四个子类
- `AttackIntent::previewDamage`：先算出手段（力量/虚弱），再算承伤段（易伤）
- `AttackIntent::describe`：单段 `"攻击 11"`，多段 `"攻击 6×3"`
- `DefendIntent::describe`：带敏捷修正的 `"防御 5"`
- `BuffIntent::describe`：`"力量 +3"`
- `ConditionalIntent::targetIsGuarded`：`target->getBlock() >= _threshold`
- `ConditionalIntent::describe`：满足条件显示 `"破防 9"`，否则 `"攻击 6"`
- 四个 `execute`：全部 TODO，依赖 A 的 Battle

**你需要做什么**：四个 `execute`。参考注释里的写法；关键点：**传基础伤害给 `Battle::dealDamage`**，不要在意图里再乘一次力量/虚弱，否则会重复计算。

**谁在用**：Enemy、C。

---

### `model/Relic.h`

**作用**：遗物抽象与三件具体遗物；三个钩子对应作业要求的三个触发时机。

**里面有什么**：

- 基类 `Relic : Ref`：`create`、`init`、`getDef`
  - `onBattleStart(Battle&, Player&)`、`onCardPlayed(Battle&, Player&, Card*)`、`onTurnEnd(Battle&, Player&)`
  - 默认实现是空的（参数用 `(void)` 消警告）
- `BurningBloodRelic`：只重写 `onBattleStart`
- `ShurikenRelic`：重写 `onBattleStart`（计数清零）与 `onCardPlayed`，成员 `int _attackCount`
- `ScholarsNotesRelic`：重写 `onTurnEnd`

**你需要做什么**：**不需要再实现**（逻辑在 cpp）。加遗物时在这里加子类。

**谁在用**：A（Battle 按顺序调钩子）、C（遗物栏显示）。

---

### `model/Relic.cpp`

**作用**：遗物工厂与触发逻辑。

**里面有什么**：

- `Relic::create`：按 `RelicKind` 造子类
- `BurningBloodRelic::onBattleStart`：`owner.heal(_def.value)` + `CCLOG`
- `ShurikenRelic::onBattleStart`：`_attackCount = 0`
- `ShurikenRelic::onCardPlayed`：TODO（要判断卡牌类型）
- `ScholarsNotesRelic::onTurnEnd`：TODO（要查手牌是否为空）

**你需要做什么**：

- 手里剑：等 A 的 `Card::getDef()`，判断 `type == CardType::Attack`，计数满 `_def.value` 时 `battle.applyStatus(&owner, StatusType::Strength, 1)`。记得防 `_def.value == 0` 除零。
- 学者的笔记：等 A 的 `Battle::getHand()` / `drawCards()`，手牌为空时抽牌。注意抽牌可能再次触发遗物，要靠 Battle 的防重入标志，不要在遗物里递归。

**谁在用**：A。

---

## 2. 数据层 `Classes/data`

### `data/CardDef.h`

**作用**：一张卡的全部静态数据；同时定义卡牌相关的枚举。

**里面有什么**：

- `enum class CardType { Attack, Skill, Power }`
- `enum class CardTarget { None, SingleEnemy }`
- `enum class CardRarity { Starter, Common, Uncommon, Rare }`
- `enum class EffectKind`：`Damage`、`DamageAll`、`Block`、`Draw`、`GainEnergy`、`ApplyStatusSelf`、`ApplyStatusTarget`、`DetonatePoison`
- `struct EffectSpec { kind, amount, status, statusStacks }`
- `struct CardDef { id, name, description, type, target, rarity, cost, exhaust, effects, frameColor }`

**你需要做什么**：**不需要再实现**。新增效果类型 = 这里加枚举 + A 在 `CardEffect` 工厂里实现；B 不写效果行为。

**谁在用**：CardDatabase、A 的 Card、C 的卡面。

---

### `data/CardDatabase.h` / `data/CardDatabase.cpp`

**作用**：卡牌表与查询。

**里面有什么**：

- `all()`：返回整张表（函数内 static，只初始化一次）
- `find(id)`：按 id 查，找不到返回 `nullptr`
- `findMany(ids)`：批量查（展开初始牌组用），找不到会打 `CCLOG` 便于发现拼写错误
- 当前 8 张卡：
  - 初始：`strike`（6 伤）、`defend`（5 护甲）、`bash`（8 伤 + 2 易伤）
  - 静默猎手：`poison_stab`（4 伤 + 3 中毒）、`detonate`（引爆）
  - 奖励：`iron_wave`（5 伤 + 5 护甲）、`cleave`（群体 8）、`shrug_it_off`（8 护甲 + 抽 1）

**你需要做什么**：补到 25–30 张（15 张通用 + 每角色 5 张专属），并保证 `CharacterDef.startingDeck` 里用到的 id 都存在。加卡只改表，不写代码。

**谁在用**：CardFactory、RewardPool、C、A 的 RunState。

---

### `data/CardFactory.h` / `data/CardFactory.cpp`

**作用**：`id` → `Card*` 的薄壳工厂；`Card` 本身是 A 的类。

**里面有什么**：

- 头文件只有 `class Card;` 前向声明和 `static Card* create(const std::string&)`
- cpp 现在直接 `return nullptr;`，注释里写了 A 完成后要改成"查表 + `Card::create(*def)`"

**你需要做什么**：等 A 的 `Card::create` 落地后打开 TODO。**在此之前任何地方调用它都会拿到空指针**，A 的 `RunState` 建初始牌组时要注意。

**谁在用**：A（RunState 组牌组、奖励加牌）。

---

### `data/EnemyDef.h`

**作用**：敌人在数据层能表达的全部内容。

**里面有什么**：

- `enum class IntentKind { Attack, Defend, Buff, Conditional }`
- `struct IntentSpec`：`kind`、`amount`、`hits`、`status`、`statusStacks`、`conditionBlock`、`conditionAmount`
- `struct EnemyDef`：`id`、`name`、`maxHp`、`pattern`、`phaseThreshold`、`phaseTwoPattern`、`bodyColor`

**你需要做什么**：**不需要再实现**。目前一个意图只能有一个效果；要"攻击 + 获得护甲"得扩展这个结构（例如加 `block` 字段），并同步改 A 的 execute。

**谁在用**：EnemyDatabase、Enemy、EnemyIntent。

---

### `data/EnemyDatabase.h` / `data/EnemyDatabase.cpp`

**作用**：敌人表与创建。

**里面有什么**：

- `all()` / `find(id)` / `createEnemy(id)`
- 匿名命名空间里的构造小工具：`makeAttack`、`makeDefend`、`makeBuff`、`makeConditional`（避免在表里写一长串位置参数）
- 三个敌人：
  - `jaw_worm` 颚虫 42 血：攻击 11 → 攻击 7 → 力量 +3
  - `cultist` 邪教徒 48 血：力量 +3 → 攻击 6 → 条件意图（玩家护甲 ≥10 时破防 9）
  - `hexaghost` 六火守卫 140 血：攻击 8 / 防御 12；50% 血以下切二阶段（6×3 / 12）

**你需要做什么**：数值平衡；可加精英敌人。改数据不改代码。

**谁在用**：A（战斗开始按 id 造敌人）、C（显示名字）。

---

### `data/RelicDef.h`

**作用**：遗物的静态数据。

**里面有什么**：

- `enum class RelicTrigger { BattleStart, CardPlayed, TurnEnd }`
- `enum class RelicKind { BurningBlood, Shuriken, ScholarsNotes }`
- `struct RelicDef { id, name, description, kind, trigger, value, color }`

**你需要做什么**：**不需要再实现**。加遗物时：枚举加一项 → 表里加一条 → `Relic::create` 加 `case` → 写子类。

**谁在用**：RelicDatabase、Relic、C。

---

### `data/RelicDatabase.h` / `data/RelicDatabase.cpp`

**作用**：遗物表与创建。

**里面有什么**：

- `all()` / `find(id)` / `createRelic(id)`
- 三条数据：燃烧之血（回复 6）、手里剑（每 3 张攻击牌 +1 力量）、学者的笔记（手牌空时抽 1）

**你需要做什么**：**不需要再实现**。

**谁在用**：A（RunState 初始遗物、宝箱奖励）、C（遗物栏）。

---

### `data/CharacterDef.h`

**作用**：可玩角色的静态配置。

**里面有什么**：

- `enum class CharacterKind { Ironclad, Silent }`
- `struct CharacterDef { id, name, description, kind, maxHp, startingDeck, startingRelicId, themeColor }`
- `startingDeck` 是 `std::vector<std::string>`，重复 id 表示多张

**你需要做什么**：**不需要再实现**。加角色时这里加枚举值。

**谁在用**：CharacterDatabase、Player。

---

### `data/CharacterDatabase.h` / `data/CharacterDatabase.cpp`

**作用**：角色表与创建。

**里面有什么**：

- `all()` / `find(id)` / `createPlayer(id)`
- 两个角色：
  - `ironclad` 铁甲战士，80 血，初始 5 打击 / 4 防御 / 1 痛击，遗物燃烧之血
  - `silent` 静默猎手，70 血，初始 5 打击 / 3 防御 / 1 毒刃 / 1 引爆，遗物学者的笔记

**你需要做什么**：**不需要再实现**。新角色若要新机制，需要在 `Player::create` 里加 case。

**谁在用**：C（选人界面）、A（开局创建）。

---

### `data/MapDef.h`

**作用**：一章地图的纯数据结构。

**里面有什么**：

- `enum class MapNodeType { Battle, Elite, Rest, Treasure, Boss }`
- `struct MapNodeDef { id, type, next, position }`
- `struct MapDef { chapterName, startNodeId, nodes }`

**你需要做什么**：**不需要再实现**。

**谁在用**：MapDatabase、C 的 MapScene。

---

### `data/MapDatabase.h` / `data/MapDatabase.cpp`

**作用**：第一章地图数据（15 个节点，含分支、精英、休息、宝箱、首领）。

**里面有什么**：

- `static const MapDef& chapterOne()`
- 内部用 lambda 做静态初始化（因为 `MapDef` 里有 vector，用立即执行的 lambda 最直观）
- 节点坐标直接是 1920×1200 设计分辨率下的位置

**你需要做什么**：**不需要再实现**。要加长章节就继续加节点并更新 `next`；也可以做随机地图生成（进阶加分项，注意保证连通性）。

**谁在用**：C 的 MapScene、A 的 RunState（记录走到哪）。

---

### `data/RewardPool.h` / `data/RewardPool.cpp`

**作用**：战后奖励抽卡。

**里面有什么**：

- `roll(count, rng)`：从 Common 及以上抽
- `rollByRarity(count, minRarity, rng)`：按最低稀有度抽
- 实现：筛掉 `Starter` → 稀有度过滤 → `std::shuffle` → 截断到 count

**你需要做什么**：**不需要再实现**。注意 rng 由调用方持有（A 的 RunState），这样"同一种子复现同一组奖励"只有一处控制。

**谁在用**：C 的 RewardScene（显示三选一）、A（把选中的卡进牌组）。

---

## 3. 文件之间的依赖（谁 include 谁）

| 文件 | 依赖 | 说明 |
| --- | --- | --- |
| `Entity.h` | `StatusEffect.h` | 持有 `Vector<StatusEffect*>`，需要完整类型 |
| `StatusEffect.h` | 只有 `cocos2d.h`（Entity 用前向声明） | 避免与 Entity.h 循环 include |
| `Player.h` | `Entity.h`、`data/CharacterDef.h` | 角色配置是数据 |
| `Enemy.h` | `Entity.h`、`data/EnemyDef.h`；`EnemyIntent` 前向声明 | 意图只在 cpp 里创建 |
| `EnemyIntent.h` | `data/EnemyDef.h` | 需要 `IntentSpec`、`IntentKind` |
| `Relic.h` | `data/RelicDef.h`；Battle/Player/Card 前向声明 | 钩子只用引用 |
| `CardDef.h` | `StatusEffect.h` | 只为拿 `StatusType` |
| `EnemyDef.h` | `StatusEffect.h` | `IntentSpec` 里要 `StatusType` |
| 各 `*Database.cpp` | 对应 `Def` + 对应模型头 | 创建对象需要完整类型 |
| `CardFactory.h` | `class Card;` 前向声明 | Card 是 A 的，不能 include 未存在的文件 |

注意 `data/*.h` 里出现了对 `model/StatusEffect.h` 的依赖（为了 `StatusType`）。这是有意的取巧：两个枚举放在一起比新建一个 `Types.h` 更省事，且不引入任何行为依赖。如果以后觉得别扭，可以把它抽成 `data/CommonTypes.h`。

---

## 4. 还需要实现什么（按能否立刻开工排序）

| 优先级 | 事项 | 位置 | 依赖 | 完成标准 |
| --- | --- | --- | --- | --- |
| 1 | 卡表扩到 25–30 张 | `CardDatabase.cpp` | 无 | `findMany` 不报 warn；每张卡描述与效果一致 |
| 2 | 数值与内容校对 | `EnemyDatabase.cpp`、`RelicDatabase.cpp` | 无 | 每个机制有可复现演示步骤 |
| 3 | 四个意图 `execute` | `EnemyIntent.cpp` | A：`Battle::getPlayer/dealDamage/gainBlock/applyStatus` | 敌人回合玩家掉血、敌人加护甲、力量叠层、条件触发正确 |
| 4 | `Enemy::executeIntent` 接上意图 | `Enemy.cpp` | 同上 | 调用链 `executeIntent → intent->execute` 通 |
| 5 | 手里剑 | `Relic.cpp` | A：`Card::getDef` | 第 3、6、9 张攻击牌各 +1 力量 |
| 6 | 学者的笔记 | `Relic.cpp` | A：`Battle::getHand/drawCards` | 空手牌回合末抽 1 |
| 7 | `CardFactory` | `CardFactory.cpp` | A：`Card::create` | 能按 id 造出卡，RunState 可组牌组 |
| 8 | 中毒走 Battle | `StatusEffect.cpp`（可选） | A：无视护甲伤害入口 | 中毒伤害进战斗日志、有飘字 |
| 9 | 复合意图（攻击 + 护甲） | `EnemyDef.h` + A 的 execute（可选） | 无 | 颚虫"拍击"能同时打 7 加 5 护甲 |

---

## 5. 几个容易误解的点

**"B 是不是要写卡片类？"** 不是。`Card` 和 `CardEffect` 是 A 的类；B 只提供 `CardDef` 数据、`CardDatabase` 表和 `CardFactory` 这个壳。B 的卡牌工作 = 往表里填数据。

**"为什么 `Enemy::planNextIntent` 在 `init` 里就调了一次？"** 因为玩家第一回合要能看到敌人下一步做什么。如果等到敌人行动完才规划，第一回合界面会是空的。

**"为什么 `_intent` 要手动 retain？"** `EnemyIntent::create` 返回的是 autorelease 对象，`Enemy` 要跨帧持有它，必须 retain；析构时 release。同理，`Entity::_statuses` 用 `cocos2d::Vector` 就是为了自动处理这件事。

**"为什么 `describe` 要接受 target？"** 因为攻击预览要把玩家的易伤算进去。如果只显示基础值，玩家看到 11、实际掉 16，会被当成 bug。

**"为什么状态的修正顺序写死在 Entity 里，而不是各自说了算？"** 如果按状态加入容器的顺序算，"先挂虚弱再挂力量"会得到 `6×0.75+3=7`，而正确顺序是 `(6+3)×0.75=6`。固定顺序保证同一套数值永远算出同一结果。

**"为什么 `CardFactory::create` 空着也能编译？"** 因为返回类型 `Card*` 只用前向声明就够了，函数体不访问 Card 的成员。这是"接口先行"的具体做法：A 还没写 Card，B 的模块照样能编译、能提交。

**"为什么数据层不写 getter/setter？"** `struct` 就是公开数据，加一堆 getter 没有收益。行为写在 model 层，数据保持"看一眼就知道全部内容"。
