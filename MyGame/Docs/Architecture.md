# 杀戮尖塔 Demo · 整体架构与类设计

> 引擎：cocos2d-x 4.0（C++）  
> 工程根目录：`D:\CocosProjects\MyHomework`  
> 版本：v0.1（2026-12-06），只描述"单场战斗"垂直切片，不含地图与遗物系统  
> 配套：本文档中的所有文件名都必须在 `CMakeLists.txt` 的 `GAME_SOURCE` / `GAME_HEADER` 中登记，详见 §12。

---

## 1. 目标与约束

这个 Demo 要做的是一个能完整跑通一局的战斗切片：一名玩家、一副 10 张的初始牌组、一到两个敌人，玩家抽牌、出牌、结束回合，敌人按意图行动，直到有一方倒下。设计上要同时满足三件事。

第一，**逻辑与表现分离**。伤害怎么算、牌怎么抽、回合怎么流转，这些规则不能写在 `Node` 的子类里。战斗逻辑只依赖 `cocos2d::Ref` 的引用计数，不依赖 `Scene`、`Sprite`、`DrawNode`。这样规则可以脱离画面单独验证（M1 阶段就是纯日志跑通），以后换一套 UI 也不用动规则。

第二，**扩展靠加数据，而不是改代码**。加一张新卡，理想情况只往卡牌表里写一条 `CardDef`；加一个新敌人，只写一条 `EnemyDef`；加一个新 buff，才需要新增一个 `StatusEffect` 子类。这条约束直接决定了"卡牌用组合效果列表"而不是"一张卡一个类"。

第三，**作为程序设计范式课的大作业，设计模式要能指出来**。每个模式必须落在具体的类上、解决具体的问题；凡是"为了用模式而用模式"的地方，文档里会明确说明为什么不采用（见 §13 的取舍）。

技术约束来自项目现状：工程是 cocos2d-x 4.0 的默认模板，`Classes/` 下只有 `AppDelegate` 和 `HelloWorldScene`；美术资源全部用 `DrawNode` + `Label` 现场绘制，不依赖图片；中文文本需要自带一个中文字体文件（§9.3）。

---

## 2. 分层架构

整体分四层，依赖方向严格单向：**表现层 → 控制层 → 领域模型层**，数据层只被工厂和控制层读取。

```mermaid
flowchart TB
    subgraph View["表现层 · cocos2d::Node"]
        BS[BattleScene]
        HL[HandLayer]
        CV[CardView]
        EV[EntityView]
        HUD[HudLayer]
    end

    subgraph Ctrl["控制层 · 战斗门面"]
        B[Battle]
        TS[TurnState 家族]
        EVT[事件派发]
    end

    subgraph Domain["领域模型层 · cocos2d::Ref，不含 Node"]
        ENT[Entity / Player / Enemy]
        CARD[Card 家族]
        EFF[CardEffect 家族]
        ST[StatusEffect 家族]
        PILE[CardPile]
        INT[EnemyIntent 家族]
    end

    subgraph Data["数据层 · 纯数据"]
        CDB[CardDatabase]
        CF[CardFactory]
        EDB[EnemyDatabase]
    end

    BS --> B
    BS --> HL
    BS --> EV
    BS --> HUD
    HL --> CV
    CV -. 触摸回调 .-> BS
    B --> ENT
    B --> PILE
    B --> TS
    B --> EVT
    CARD --> EFF
    EFF --> B
    CF --> CDB
    CF --> CARD
    B --> CF
    B --> EDB
    EVT -. "事件（观察者）" .-> BS
```

**为什么控制层不直接调用 UI。** 如果 `Battle` 直接持有 `BattleScene*` 去刷新血条，那么规则层就反过来依赖了表现层，逻辑也就没法脱离画面运行；而且出牌一次会连续产生"伤害 → 护甲减少 → 单位死亡 → 战斗结束"多个状态变化，UI 需要一个固定的顺序去播动画。所以 `Battle` 只负责改数据、发事件（`EventDispatcher::dispatchCustomEvent`），`BattleScene` 订阅事件后再决定怎么演。这是本文档最重要的一个边界，后面所有类的职责划分都围绕它。

**所有状态修改必须经过 `Battle`。** `Entity::takeDamage` 是唯一真正扣血的函数，但它只被 `Battle::dealDamage` 调用；抽牌、加护甲、施加状态同理。这样"发出事件"只有一处入口，将来加遗物、成就、战斗统计都只需要在这一处挂观察者，而不用满工程找地方插代码。这就是门面模式（Facade）的实际价值。

---

## 3. 目录结构与类清单

### 3.1 目录结构

```
Classes/
├── AppDelegate.h / .cpp          已有。改设计分辨率与启动场景
├── HelloWorldScene.h / .cpp      已有。M0 完成后删除（记得同步 CMake）
├── Theme.h                       ★ 颜色、字号、尺寸、字体路径、绘制辅助函数
├── core/
│   ├── Random.h / .cpp           可复现的随机数（std::mt19937）
│   └── BattleEvents.h            事件名常量 + 事件载荷结构体
├── model/                        领域模型，不 include 任何 Node 头文件的"使用"
│   ├── Entity.h / .cpp
│   ├── Player.h / .cpp
│   ├── Enemy.h / .cpp
│   ├── StatusEffect.h / .cpp     含 5 个具体状态的实现
│   ├── Card.h / .cpp             含 AttackCard / SkillCard / PowerCard
│   ├── CardEffect.h / .cpp       含 5 个具体效果 + EffectFactory
│   ├── CardPile.h / .cpp
│   └── EnemyIntent.h / .cpp
├── data/
│   ├── CardDef.h                 卡牌数据结构 + EffectSpec
│   ├── CardDatabase.h / .cpp     卡牌表（M1 硬编码，M4 可选改 JSON）
│   ├── CardFactory.h / .cpp
│   ├── EnemyDef.h
│   └── EnemyDatabase.h / .cpp
├── battle/
│   ├── Battle.h / .cpp           战斗门面：回合、牌堆、结算入口
│   └── TurnState.h / .cpp        State 模式：玩家回合 / 敌人回合 / 结束
└── view/
    ├── BattleScene.h / .cpp      组装界面、订阅事件、分发输入
    ├── CardView.h / .cpp         单张卡的绘制与拖拽
    ├── HandLayer.h / .cpp        手牌扇形布局与动画
    ├── EntityView.h / .cpp       血条、护甲、状态图标、敌人意图
    └── HudLayer.h / .cpp         能量、牌堆计数、结束回合按钮
```

`CMakeLists.txt` 里已经有 `target_include_directories(${APP_NAME} PRIVATE Classes)`，所以子目录里的头文件直接用工程相对路径引用即可：`#include "model/Card.h"`、`#include "view/CardView.h"`。

### 3.2 类职责总表

| 类 | 文件 | 职责 | 生命周期 / 所有者 |
| --- | --- | --- | --- |
| `Entity` | `model/Entity.h` | 生命、护甲、状态集合的公共基类；伤害结算入口 | `Battle` 持有 |
| `Player` | `model/Player.h` | 玩家特有：能量 | `Battle` 持有 |
| `Enemy` | `model/Enemy.h` | 敌人特有：意图循环 | `Battle` 持有 |
| `StatusEffect` | `model/StatusEffect.h` | 状态基类；伤害修正钩子、回合末钩子 | `Entity` 持有（`cocos2d::Vector`） |
| `Card` | `model/Card.h` | 卡牌基类；打出流程模板 | `Battle` 的牌堆持有 |
| `CardEffect` | `model/CardEffect.h` | 单个效果（伤害 / 护甲 / 抽牌 …） | `Card` 持有 |
| `CardPile` | `model/CardPile.h` | 牌堆容器（抽牌堆 / 手牌 / 弃牌堆） | `Battle` 以值成员持有 |
| `EnemyIntent` | `model/EnemyIntent.h` | 敌人意图（攻击 / 防御 / 强化） | `Enemy` 持有 |
| `Battle` | `battle/Battle.h` | 战斗门面：状态机驱动、结算、事件派发 | `BattleScene` retain |
| `TurnState` | `battle/TurnState.h` | 回合阶段的多态行为 | `Battle` 以值成员持有 |
| `CardDef` | `data/CardDef.h` | 一张卡的静态数据 | `CardDatabase` 持有，卡内拷贝 |
| `CardDatabase` | `data/CardDatabase.h` | id → `CardDef` 查表 | 静态表，无实例 |
| `CardFactory` | `data/CardFactory.h` | 按 id / 类型构造具体卡牌子类 | 静态工厂 |
| `BattleScene` | `view/BattleScene.h` | 场景组装、输入分发、事件订阅 | 引擎持有 |
| `CardView` | `view/CardView.h` | 一张卡的显示与触摸 | `HandLayer` 子节点，非拥有模型 |
| `HandLayer` | `view/HandLayer.h` | 手牌布局、增删卡视图 | `BattleScene` 子节点 |
| `EntityView` | `view/EntityView.h` | 角色显示（血条、护甲、意图） | `BattleScene` 子节点，非拥有模型 |
| `HudLayer` | `view/HudLayer.h` | 能量、牌堆数、结束回合按钮 | `BattleScene` 子节点 |
| `Theme` | `Theme.h` | 视觉常量与绘制辅助 | 命名空间，无实例 |

---

## 4. 领域模型层

这一层是纯 C++ 的战斗规则。所有类继承 `cocos2d::Ref` 只是为了用它的引用计数，不使用任何渲染能力（`Entity.h` 里只出现 `cocos2d::Vector`、`cocos2d::Ref` 两个引擎类型）。

### 4.1 Entity：生命、护甲与状态

```cpp
// model/Entity.h
#pragma once
#include "cocos2d.h"
#include "model/StatusEffect.h"

class Entity : public cocos2d::Ref
{
public:
    bool isAlive() const { return _hp > 0; }
    int  getHp() const { return _hp; }
    int  getMaxHp() const { return _maxHp; }
    int  getBlock() const { return _block; }

    void addBlock(int amount);          // 护甲只受"敏捷"影响，由 Battle::gainBlock 调用
    void clearBlock() { _block = 0; }

    // 先经过出手方的"造成伤害"修正，再经过承伤方的"受到伤害"修正，最后扣护甲
    // 返回实际扣除的生命值。只允许 Battle::dealDamage 调用。
    int  takeDamage(int rawAmount, Entity* source);
    void heal(int amount);

    void addStatus(StatusType type, int stacks);
    int  getStatusStacks(StatusType type) const;
    const cocos2d::Vector<StatusEffect*>& getStatuses() const { return _statuses; }

    // 回合钩子，由 Battle 在对应时机调用
    virtual void onTurnStart();         // 清护甲
    virtual void onTurnEnd();           // 状态倒计时、中毒结算

    virtual std::string getName() const = 0;

protected:
    Entity() = default;
    virtual ~Entity();

    int _hp = 0;
    int _maxHp = 0;
    int _block = 0;
    cocos2d::Vector<StatusEffect*> _statuses;   // 内部 retain，析构时自动 release
};

// 伤害修正做成 Entity 的成员函数，内部按顺序遍历状态；新增状态只需新增子类
int  adjustOutgoingDamage(const Entity* source, int damage);
int  adjustIncomingDamage(const Entity* target, int damage);
```

伤害公式集中在两个自由函数里，顺序是**先加力量、再乘虚弱、再乘易伤、最后向下取整**：

```
final = raw + strength
if 攻击方有 Weak      → final = floor(final * 0.75)
if 承伤方有 Vulnerable → final = floor(final * 1.5)
护甲先吸收：blocked = min(block, final); block -= blocked; hp -= (final - blocked)
```

这个顺序和《杀戮尖塔》一致，也是很多同学容易写错的地方：如果先乘易伤再加力量，数值会对不上。建议在文档和代码注释里都写死这个顺序。

### 4.2 StatusEffect：策略模式

状态不是"一个名字 + 一个数字"，它还会改变伤害计算、在回合末触发。所以做成策略对象：

```cpp
// model/StatusEffect.h
enum class StatusType { Strength, Dexterity, Vulnerable, Weak, Poison };

class StatusEffect : public cocos2d::Ref
{
public:
    static StatusEffect* create(StatusType type, int stacks);   // 工厂：按标签造具体类

    virtual StatusType type() const = 0;
    virtual const char*  name() const = 0;
    virtual bool isDebuff() const = 0;

    // 钩子：默认什么都不做，子类按需覆盖
    virtual int  modifyOutgoingDamage(int damage, const Entity* owner) const { return damage; }
    virtual int  modifyIncomingDamage(int damage, const Entity* owner) const { return damage; }
    virtual void onTurnEnd(Entity* owner) {}
    virtual bool decaysOnTurnEnd() const { return true; }

    int  getStacks() const { return _stacks; }
    void setStacks(int value) { _stacks = value < 0 ? 0 : value; }
    void addStacks(int delta) { setStacks(_stacks + delta); }

protected:
    int _stacks = 0;
};
```

五个具体状态的语义：

| 状态 | 钩子 | 数值规则 | 是否回合末递减 |
| --- | --- | --- | --- |
| `StrengthEffect` | `modifyOutgoingDamage` | `damage + stacks` | 否 |
| `DexterityEffect` | 由 `Battle::gainBlock` 读取 | `block + stacks` | 否 |
| `VulnerableEffect` | `modifyIncomingDamage` | `floor(damage * 1.5)` | 是 |
| `WeakEffect` | `modifyOutgoingDamage` | `floor(damage * 0.75)` | 是 |
| `PoisonEffect` | `onTurnEnd` | 失去 `stacks` 点生命（无视护甲），然后 `-1` | 是（每回合 -1） |

`StatusEffect::create` 是工厂方法，`Entity::addStatus` 遇到同名状态就叠层而不是再挂一个对象：

```cpp
void Entity::addStatus(StatusType type, int stacks)
{
    for (auto* effect : _statuses)
    {
        if (effect->type() == type)
        {
            effect->addStacks(stacks);
            return;
        }
    }
    _statuses.pushBack(StatusEffect::create(type, stacks));
}
```

### 4.3 Card 与 CardEffect：组合优于继承

这里有一个必须讲清楚的取舍。有两种写法：

- **写法 A：一张卡一个类。** `StrikeCard`、`DefendCard`、`BashCard`…… 加 50 张卡就是 50 个类，每个类里只有几行数值，而且"造成 6 点伤害"这段逻辑会被复制 50 遍。
- **写法 B：卡是数据，效果是对象列表。** `Card` 只负责"能不能打、打完去哪"，一张卡的实际行为由它的 `effects` 列表决定。

Demo 采用 B。但**保留 Card 的三个子类**（`AttackCard` / `SkillCard` / `PowerCard`），因为它们有真正的行为差异：攻击牌必须指定目标、能力牌打出后不进入弃牌堆。这既避免了"一个类包打天下"，也避免了类爆炸——子类管"类型规则"，数据管"具体数值"。

```cpp
// model/Card.h
enum class CardType { Attack, Skill, Power };
enum class CardTarget { None, SingleEnemy };
enum class CardDestination { Discard, Exhaust, Power };

class Card : public cocos2d::Ref
{
public:
    static Card* create(const CardDef& def);    // 按 def.type 造具体子类（由 CardFactory 调用）

    const CardDef& getDef() const { return _def; }
    int  getCost() const { return _def.cost; }
    bool canPlay(const Battle& battle) const;   // 能量够、且满足目标要求

    // 模板方法：校验 → 扣能量 → 执行效果 → 通知 Battle 把牌移出
    // 固定流程写在基类，子类只覆盖 onResolve / getDestination
    bool play(Battle& battle, Entity* target);

protected:
    virtual void onResolve(Battle& battle, Entity* target);   // 默认：依次执行 effects
    virtual CardDestination getDestination() const;

    CardDef _def;
};
```

`onResolve` 的默认实现就是遍历效果列表：

```cpp
void Card::onResolve(Battle& battle, Entity* target)
{
    for (const auto& spec : _def.effects)
    {
        auto* effect = CardEffect::create(spec);   // 效果工厂
        effect->apply(battle, /*source*/ battle.getPlayer(), target);
    }
}
```

效果家族同样是策略模式，`CardEffect::create` 按 `EffectKind` 构造具体类：

| 效果类 | 字段 | 作用 |
| --- | --- | --- |
| `DamageEffect` | `amount`, `aoe` | 对单目标或全体造成伤害（走 `Battle::dealDamage`） |
| `BlockEffect` | `amount` | 给来源加护甲（走 `Battle::gainBlock`） |
| `DrawEffect` | `amount` | 抽牌（走 `Battle::drawCards`） |
| `EnergyEffect` | `amount` | 获得能量 |
| `ApplyStatusEffect` | `status`, `stacks`, `toSelf` | 给目标或自己施加状态 |

注意所有效果都不直接改 `Entity` 的私有数据，而是调用 `Battle` 的公开结算接口。这条纪律保证了 §2 说的"唯一变更入口"。

### 4.4 CardPile：带引用计数语义的容器

`CardPile` 不继承 `Ref`，它是一个值语义的容器，内部用 `cocos2d::Vector<Card*>` 管理卡牌的引用计数：

```cpp
// model/CardPile.h
class CardPile
{
public:
    void     pushTop(Card* card);           // pushBack，内部 retain
    Card*    popAt(ssize_t index);          // 取出并返回（见下方实现）
    void     pushCardsFrom(CardPile& other); // 把另一堆全部挪过来（洗牌用）
    void     shuffle(core::Random& rng);    // 手动 Fisher–Yates
    ssize_t  size() const { return _cards.size(); }
    bool     empty() const { return _cards.empty(); }
    Card*    at(ssize_t index) const { return _cards.at(index); }
    void     removeAt(ssize_t index);

private:
    cocos2d::Vector<Card*> _cards;   // 持有引用，析构时自动 release
};
```

`popAt` 是最容易写出悬空指针的地方，必须"先 retain 再移除，再交回自动释放池"：

```cpp
Card* CardPile::popAt(ssize_t index)
{
    CCASSERT(index >= 0 && index < _cards.size(), "CardPile::popAt 越界");
    Card* card = _cards.at(index);
    card->retain();        // 从容器移除时会 release，先加一防止被立即析构
    _cards.erase(index);   // Vector::erase 内部调用 release
    card->autorelease();   // 恢复 create() 的语义，调用方不必手动 release
    return card;
}
```

洗牌用 `cocos2d::Vector::swap(index, index)`，它只交换内部两个指针的位置，不碰引用计数：

```cpp
void CardPile::shuffle(core::Random& rng)
{
    for (ssize_t i = _cards.size() - 1; i > 0; --i)
    {
        ssize_t j = rng.nextInt(static_cast<int>(i) + 1);   // [0, i]
        _cards.swap(i, j);
    }
}
```

（`cocos2d::Vector` 内部就是 `std::vector<Card*>`，直接 `std::shuffle(_cards.begin(), _cards.end(), engine)` 也能用，只是把随机数引擎从 `core::Random` 里透出来会让「同一种子可复现」这件事散落在两处，不如统一走 `Random`。）

### 4.5 Enemy 与意图

敌人的"下回合要干什么"既是 AI，也是给玩家看的信息。做成策略对象后，`EntityView` 只需要问 `intent->describe()` 就能画出"攻击 12"，而不用关心它是什么类型：

```cpp
// model/EnemyIntent.h
enum class IntentKind { Attack, Defend, Buff, Unknown };

class EnemyIntent : public cocos2d::Ref
{
public:
    static EnemyIntent* create(const IntentSpec& spec);
    virtual void execute(Battle& battle, Enemy& self) = 0;
    virtual IntentKind kind() const = 0;
    virtual std::string describe() const = 0;    // "攻击 11" / "防御" / "力量 +3"
};
```

`AttackIntent` 支持多段伤害（`_damage × _hits`），为以后加"连续攻击"的敌人留了口子。`Enemy` 按 `EnemyDef.pattern` 循环产生意图：

```cpp
class Enemy : public Entity
{
public:
    static Enemy* create(const EnemyDef& def);

    void planNextIntent();                  // 走到 pattern 的下一项
    EnemyIntent* getIntent() const { return _intent; }
    void executeIntent(Battle& battle);

private:
    EnemyDef _def;
    size_t   _patternIndex = 0;
    EnemyIntent* _intent = nullptr;         // 持有引用
};
```

敌人的回合开始时不重新规划意图，而是在**它行动完之后**规划下一回合的意图，这样 UI 在玩家回合里始终能看到"敌人接下来要做什么"，和原作的体验一致。

---

## 5. 控制层：Battle 与 TurnState

### 5.1 Battle 的职责

`Battle` 是整场战斗的门面。它拥有玩家、敌人、三个牌堆、回合数、随机数发生器，并负责驱动状态机。

```cpp
// battle/Battle.h
class Battle : public cocos2d::Ref
{
public:
    static Battle* create(Player* player,
                          const std::vector<std::string>& enemyIds,
                          unsigned seed);
    bool init(Player* player, const std::vector<std::string>& enemyIds, unsigned seed);

    void start();                                       // 建抽牌堆、洗牌、进入玩家回合

    // ---- 玩家输入 ----
    bool tryPlayCard(Card* card, Entity* target);
    void endTurn();

    // ---- 结算入口（效果与状态只能通过这里改数据） ----
    void dealDamage(Entity* source, Entity* target, int amount);
    void gainBlock(Entity* target, int amount);
    void drawCards(int count);
    void discardHand();
    void gainEnergy(int amount);
    void applyStatus(Entity* target, StatusType type, int stacks);

    // ---- 查询（供 UI 与效果使用） ----
    Player*   getPlayer() const { return _player; }
    const cocos2d::Vector<Enemy*>& getEnemies() const { return _enemies; }
    CardPile& getDrawPile()    { return _drawPile; }
    CardPile& getDiscardPile() { return _discardPile; }
    CardPile& getHand()        { return _hand; }
    int  getTurnNumber() const { return _turn; }
    int  getEnergy() const;
    bool isPlayerTurn() const;
    bool isOver() const;
    bool isVictory() const;

    core::Random& getRandom() { return _random; }
    cocos2d::EventDispatcher* getEvents() const;

private:
    void changeState(TurnState* next);
    void checkBattleEnd();
    void cleanupDead();          // 回合结算结束后统一清理死亡单位

    Player* _player = nullptr;                       // retain 持有
    cocos2d::Vector<Enemy*> _enemies;                // Vector 自动 retain
    CardPile _drawPile, _discardPile, _hand;         // 值成员
    TurnState* _state = nullptr;                     // 指向下面三个成员之一
    PlayerTurnState _playerTurn;
    EnemyTurnState  _enemyTurn;
    BattleOverState _over;
    core::Random _random;
    int  _turn = 0;
    bool _victory = false;
};
```

这里有个细节值得在答辩时讲：`TurnState` 的三个实例是 `Battle` 的**值成员**，`_state` 只是一个裸指针在它们之间切换。这样既拿到了多态的好处，又完全避免了每回合 `new` 一个状态对象带来的内存问题——状态本身是无状态的，没必要反复构造。

### 5.2 回合状态机

```cpp
// battle/TurnState.h
class TurnState
{
public:
    virtual ~TurnState() = default;
    virtual const char* name() const = 0;
    virtual void onEnter(Battle& battle) = 0;
    virtual void onEndTurnRequested(Battle& battle) = 0;
    virtual bool acceptsCardPlay() const { return false; }
};

class PlayerTurnState : public TurnState
{
public:
    void onEnter(Battle& battle) override;
    void onEndTurnRequested(Battle& battle) override;
    bool acceptsCardPlay() const override { return true; }
};

class EnemyTurnState  : public TurnState { /* onEnter 里让每个敌人依次行动 */ };
class BattleOverState : public TurnState { /* 什么都不接受 */ };
```

一个回合的完整流程（这是实现时最容易漏步骤的地方，按这个顺序写就行）：

1. **玩家回合开始**：`_turn++` → 每个单位 `onTurnStart()`（清自己的护甲）→ 玩家能量回满 → 玩家状态钩子（中毒在回合末结算，这里不处理）→ 抽 5 张（抽牌堆空了就把弃牌堆洗回来）。
2. **玩家出牌**：任意顺序、受能量限制；每次出牌后检查敌人是否全灭。
3. **玩家结束回合**：手牌全部进弃牌堆 → 玩家 `onTurnEnd()`（易伤 / 虚弱 / 中毒结算）→ 切到 `EnemyTurnState`。
4. **敌人回合**：按顺序让每个敌人 `executeIntent()` → 该敌人 `onTurnEnd()` → 敌人结束后规划下一回合意图。

攻击意图里要重新计算伤害（力量、虚弱会变），所以 `AttackIntent::execute` 调用的是 `battle.dealDamage(self, target, self.getAttackDamage(_damage))`，而不是直接用定义里的原始数值。

### 5.3 事件与载荷

事件名统一放在 `core/BattleEvents.h`，避免到处写字符串字面量：

| 常量 | 载荷结构 | 触发时机 |
| --- | --- | --- |
| `kBattleStarted` | 无 | `start()` 之后 |
| `kTurnStarted` | `TurnEventData{ int turn; }` | 玩家回合开始 |
| `kCardDrawn` | `CardDrawnData{ Card* card; }` | 每抽一张 |
| `kCardPlayed` | `CardEventData{ Card* card; Entity* target; }` | 卡牌结算前 |
| `kCardResolved` | `CardEventData` | 卡牌移入弃牌堆 / 消耗 / 移除后 |
| `kDamageDealt` | `DamageEventData{ Entity* source; Entity* target; int raw; int dealt; }` | 每次伤害结算后 |
| `kBlockGained` | `EntityEventData{ Entity* target; int amount; }` | 加护甲 |
| `kStatusApplied` | `StatusEventData{ Entity* target; StatusType type; int stacks; }` | 施加状态 |
| `kEntityDied` | `EntityEventData{ Entity* entity; }` | 单位死亡（只标记，不立刻删除） |
| `kBattleEnded` | `BattleEndEventData{ bool victory; }` | 判定胜负 |
| `kLog` | `LogEventData{ const char* text; }` | 每次结算追加战斗日志 |

**载荷生命周期规则**：`dispatchCustomEvent(name, void* userData)` 是同步派发的，所以载荷可以放在栈上，但**订阅者只能在回调内部读取，不能保存指针**。需要一个字符串给 UI 长期显示时，必须自己 `std::string` 拷贝一份。

### 5.4 一次出牌的完整时序

这张图是 M1 和 M2 的对接点：逻辑层走左边，表现层走右边，两者只通过"返回值 + 事件"通信。实现时按这个顺序写，基本不会出现"牌打出去了但血条没变"这类问题。

```mermaid
sequenceDiagram
    autonumber
    participant V as CardView
    participant S as BattleScene
    participant B as Battle
    participant C as Card
    participant E as CardEffect
    participant T as 目标Entity

    V->>S: onPlayed(cardView)
    S->>B: tryPlayCard(card, target)
    B->>B: 校验回合阶段与 canPlay
    B->>B: 扣除能量，卡牌离开手牌
    B->>C: play(battle, target)
    C->>E: 依次 apply(battle, source, target)
    E->>B: dealDamage(source, target, amount)
    B->>T: takeDamage(raw, source)
    T-->>B: 返回实际伤害
    B-->>S: 派发 kDamageDealt
    S->>S: 飘字、刷新血条
    C-->>B: 返回
    B->>B: 卡牌进入弃牌堆
    B-->>S: 派发 kCardResolved
```

注意第 10 步和第 14 步的事件是**同步**发生的：`dealDamage` 返回时，`BattleScene` 已经刷新过血条了。如果以后改成分帧播放动画，需要把事件改成入队，而不是在回调里直接加 `DelayTime`——否则同一个 `CardEffect` 里的两段伤害会各延迟一次，看起来像卡顿。

---

## 6. 数据层

### 6.1 CardDef

```cpp
// data/CardDef.h
enum class EffectKind { Damage, DamageAll, Block, Draw, GainEnergy, ApplyStatusSelf, ApplyStatusTarget };

struct EffectSpec
{
    EffectKind  kind        = EffectKind::Damage;
    int         amount      = 0;
    StatusType  status      = StatusType::Strength;
    int         statusStacks = 0;
};

struct CardDef
{
    std::string  id;
    std::string  name;
    std::string  description;
    CardType     type      = CardType::Attack;
    CardTarget   target    = CardTarget::None;
    int          cost      = 1;
    bool         exhaust   = false;
    std::vector<EffectSpec> effects;
    cocos2d::Color3B frameColor = cocos2d::Color3B::WHITE;   // 占位卡面的主色
};
```

描述文本（`description`）先直接写在数据里。M4 如果想做"力量变化时描述跟着变"，再引入占位符替换（`{damage}` → 实际数值），不要一开始就把简单问题复杂化。

### 6.2 CardDatabase 与 CardFactory

`CardDatabase` 就是一个静态查表，不需要实例，也不需要单例：

```cpp
class CardDatabase
{
public:
    static const CardDef* find(const std::string& id);
    static const std::vector<CardDef>& all();
};
```

实现里用函数内静态局部变量保证只初始化一次（C++11 起线程安全）：

```cpp
const std::vector<CardDef>& CardDatabase::all()
{
    static const std::vector<CardDef> table = {
        // id, 名字, 描述, 类型, 目标, 费用, 消耗, 效果, 主色
        { "strike", "打击", "造成 6 点伤害。", CardType::Attack, CardTarget::SingleEnemy, 1, false,
          { { EffectKind::Damage, 6 } }, Color3B(150, 60, 60) },
        { "defend", "防御", "获得 5 点护甲。", CardType::Skill, CardTarget::None, 1, false,
          { { EffectKind::Block, 5 } }, Color3B(60, 90, 140) },
        { "bash", "痛击", "造成 8 点伤害，施加 2 层易伤。", CardType::Attack, CardTarget::SingleEnemy, 2, false,
          { { EffectKind::Damage, 8 },
            { EffectKind::ApplyStatusTarget, 0, StatusType::Vulnerable, 2 } },
          Color3B(170, 90, 50) },
        // ...
    };
    return table;
}
```

`CardFactory::create(id)` 查表后用 `new (std::nothrow)` + `init` + `autorelease` 构造具体子类。M4 若改成 JSON，只需要替换 `CardDatabase::all()` 的初始化方式（`FileUtils::getInstance()->getStringFromFile` + 引擎自带的 `rapidjson`），`CardFactory` 与 `Battle` 一行都不用改——这就是把数据层单独抽出来的收益。

### 6.3 EnemyDef

```cpp
struct IntentSpec
{
    IntentKind  kind       = IntentKind::Attack;
    int         amount     = 0;
    int         hits       = 1;
    StatusType  status     = StatusType::Strength;
    int         statusStacks = 0;
};

struct EnemyDef
{
    std::string id;
    std::string name;
    int maxHp = 40;
    std::vector<IntentSpec> pattern;   // 循环执行
    cocos2d::Color3B bodyColor = cocos2d::Color3B::WHITE;
};
```

---

## 7. 表现层

表现层只做三件事：把模型画出来、把玩家输入翻译成控制层调用、把控制层发来的事件演成动画。它**不判断规则**——比如"能量够不够"由 `Battle::tryPlayCard` 返回结果，`CardView` 只负责把牌弹回去。

### 7.1 BattleScene：组装与订阅

```cpp
// view/BattleScene.h
class BattleScene : public cocos2d::Scene
{
public:
    CREATE_FUNC(BattleScene);
    virtual bool init() override;
    virtual void onExit() override;
    virtual ~BattleScene();

private:
    void buildBackground(float offsetX);
    void subscribeBattleEvents();
    void refreshEntityViews();
    void showDamagePopup(Entity* target, int amount);
    void onCardPlayed(CardView* view);
    void onEndTurn();

    Battle* _battle = nullptr;                                  // retain 持有
    HandLayer* _hand = nullptr;
    HudLayer* _hud = nullptr;
    EntityView* _playerView = nullptr;
    std::vector<EntityView*> _entityViews;                      // 子节点，不 retain
    cocos2d::Vector<cocos2d::EventListenerCustom*> _listeners;   // 退出时统一移除
};
```

`init()` 的关键顺序是：建玩家 → 建 `Battle`（并 `retain`，因为 Scene 不是它的父节点）→ 建视图 → 订阅事件 → 最后才 `_battle->start()`。如果先 `start()` 再订阅，第一批"抽牌"事件就收不到了，手牌会是空的。这是实际写的时候一定会踩的坑。

```cpp
bool BattleScene::init()
{
    if (!Scene::init()) { return false; }

    auto visible = Director::getInstance()->getVisibleSize();
    float offsetX = (visible.width - Theme::kDesignWidth) * 0.5f;   // 宽屏居中偏移

    buildBackground(offsetX);

    auto player = Player::create(Theme::kPlayerMaxHp);
    _battle = Battle::create(player, { "jaw_worm" }, /*seed*/ 2024u);
    CCASSERT(_battle != nullptr, "Battle 创建失败");
    _battle->retain();

    _playerView = EntityView::create(player, /*isEnemy*/ false);
    _playerView->setPosition(cocos2d::Vec2(offsetX + 330.f, 470.f));
    addChild(_playerView, 2);

    // 敌人视图按 id 建，数量与 Battle 里一致
    for (auto* enemy : _battle->getEnemies())
    {
        auto* view = EntityView::create(enemy, /*isEnemy*/ true);
        view->setPosition(cocos2d::Vec2(offsetX + 1480.f, 520.f));
        addChild(view, 2);
        _entityViews.push_back(view);
    }

    _hand = HandLayer::create();
    _hand->setPosition(cocos2d::Vec2(visible.width * 0.5f, Theme::kHandY));
    addChild(_hand, 10);

    _hud = HudLayer::create(_battle);
    addChild(_hud, 20);

    subscribeBattleEvents();
    _battle->start();          // 必须最后调用
    return true;
}
```

事件订阅用 `addCustomEventListener`，每个事件返回一个 `EventListenerCustom*`，存起来在 `onExit` 里统一移除：

```cpp
void BattleScene::subscribeBattleEvents()
{
    auto* dispatcher = Director::getInstance()->getEventDispatcher();

    _listeners.pushBack(dispatcher->addCustomEventListener(
        BattleEvents::kCardDrawn,
        [this](cocos2d::EventCustom* event)
        {
            auto* data = static_cast<CardDrawnData*>(event->getUserData());
            _hand->addCard(data->card);          // HandLayer 内部创建 CardView
        }));

    _listeners.pushBack(dispatcher->addCustomEventListener(
        BattleEvents::kDamageDealt,
        [this](cocos2d::EventCustom* event)
        {
            auto* data = static_cast<DamageEventData*>(event->getUserData());
            showDamagePopup(data->target, data->dealt);
            refreshEntityViews();
        }));

    // kBlockGained / kStatusApplied / kEntityDied / kBattleEnded 同理
}
```

### 7.2 CardView：绘制与拖拽

卡面完全由 `DrawNode` + `Label` 拼出来，不依赖任何图片。占位阶段先用直角矩形，等有素材了只需要把 `buildBody()` 里的 `DrawNode` 换成 `Sprite`，其他代码不动。

```cpp
bool CardView::init(Card* card)
{
    if (!Node::init()) { return false; }
    CCASSERT(card != nullptr, "CardView 不能绑定空卡牌");
    _card = card;

    setContentSize(cocos2d::Size(Theme::kCardWidth, Theme::kCardHeight));
    setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
    buildBody();

    auto listener = cocos2d::EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);      // 避免事件穿透到手牌层
    listener->onTouchBegan = CC_CALLBACK_2(CardView::onTouchBegan, this);
    listener->onTouchMoved = CC_CALLBACK_2(CardView::onTouchMoved, this);
    listener->onTouchEnded = CC_CALLBACK_2(CardView::onTouchEnded, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
    return true;
}
```

触摸判定要用节点局部坐标，不能直接拿世界坐标和自己的包围盒比较：

```cpp
bool CardView::onTouchBegan(cocos2d::Touch* touch, cocos2d::Event*)
{
    auto local = convertToNodeSpace(touch->getLocation());
    auto rect = cocos2d::Rect(-Theme::kCardWidth * 0.5f, -Theme::kCardHeight * 0.5f,
                              Theme::kCardWidth, Theme::kCardHeight);
    if (!rect.containsPoint(local)) { return false; }

    _dragging = true;
    _restPos = getPosition();
    setLocalZOrder(getLocalZOrder() + 100);   // 拖起来时盖住相邻的牌
    return true;
}

void CardView::onTouchMoved(cocos2d::Touch* touch, cocos2d::Event*)
{
    if (_dragging) { setPosition(getPosition() + touch->getDelta()); }
}

void CardView::onTouchEnded(cocos2d::Touch*, cocos2d::Event*)
{
    if (!_dragging) { return; }
    _dragging = false;

    if (getPosition().y - _restPos.y > 120.f && onPlayed)
    {
        onPlayed(this);       // 回调给 BattleScene，由它决定打不打、打谁
        return;
    }
    runAction(cocos2d::EaseSineOut::create(cocos2d::MoveTo::create(0.15f, _restPos)));
}
```

`onPlayed` 只是 `std::function<void(CardView*)>`，`CardView` 不持有场景、不持有 `Battle`，这是视图层保持"可丢弃"的关键。

### 7.3 HandLayer：扇形布局

手牌用叠放 + 微旋转近似扇形，间距随张数自动收缩。布局逻辑只有一处（`relayout`），增删牌、出牌弹回、洗牌后重排都调它：

```cpp
// view/HandLayer.h
class HandLayer : public cocos2d::Node
{
public:
    CREATE_FUNC(HandLayer);

    void addCard(Card* card);          // 内部 new CardView，并播放抽牌动画
    void removeCard(CardView* view);   // 出牌 / 弃牌时移除
    void relayout(bool animated);      // 所有布局变化的唯一入口

private:
    std::vector<CardView*> _views;     // 子节点，不 retain
};
```

```cpp
void HandLayer::relayout(bool animated)
{
    const int count = static_cast<int>(_views.size());
    if (count == 0) { return; }

    const float step   = Theme::kCardWidth * 0.72f;        // 叠放间距
    const float total  = (count - 1) * step;
    const float radius = 900.f;                            // 弧半径，越大越平

    for (int i = 0; i < count; ++i)
    {
        float x     = -total * 0.5f + i * step;
        float angle = (i - (count - 1) * 0.5f) * 4.f;      // 每张差 4 度
        float y     = -(x * x) / (2.f * radius);           // 用抛物线近似圆弧

        auto* view = _views[i];
        view->stopAllActions();
        if (animated)
        {
            view->runAction(cocos2d::EaseSineOut::create(
                cocos2d::MoveTo::create(0.18f, cocos2d::Vec2(x, y))));
        }
        else
        {
            view->setPosition(cocos2d::Vec2(x, y));
        }
        view->setRotation(angle);
        view->setLocalZOrder(i);
    }
}
```

手牌超过 10 张时只压间距、不换行（原作也是这样），靠 `step` 收缩保证不超出屏幕。

### 7.4 EntityView：血条、护甲与意图

`EntityView` 在构造时就知道自己是玩家还是敌人（传一个 `bool isEnemy`，避免用 `dynamic_cast` 依赖 RTTI）：

```cpp
class EntityView : public cocos2d::Node
{
public:
    static EntityView* create(Entity* entity, bool isEnemy);
    bool init(Entity* entity, bool isEnemy);
    void refresh();                    // 唯一刷新入口
private:
    Entity* _entity = nullptr;         // 非拥有，所有者是 Battle
    bool _isEnemy = false;
    cocos2d::DrawNode* _hpFill = nullptr;
    cocos2d::Label* _hpText = nullptr;
    cocos2d::Node* _blockBadge = nullptr;
    cocos2d::Label* _intentLabel = nullptr;
};
```
`refresh()` 是唯一的刷新入口，所有事件回调最后都汇总到它：

```cpp
void EntityView::refresh()
{
    if (_entity == nullptr) { return; }

    // 血条
    const float ratio = _entity->getMaxHp() > 0
        ? static_cast<float>(_entity->getHp()) / _entity->getMaxHp() : 0.f;
    _hpFill->clear();
    _hpFill->drawSolidRect(cocos2d::Vec2(-_barWidth * 0.5f, 0.f),
                           cocos2d::Vec2(-_barWidth * 0.5f + _barWidth * ratio, _barHeight),
                           Theme::kHpRed);
    _hpText->setString(cocos2d::StringUtils::format("%d / %d",
                       _entity->getHp(), _entity->getMaxHp()));

    // 护甲：0 时隐藏
    _blockBadge->setVisible(_entity->getBlock() > 0);
    _blockText->setString(cocos2d::StringUtils::format("%d", _entity->getBlock()));

    // 敌人意图
    if (_isEnemy && _intentLabel != nullptr)
    {
        auto* enemy = static_cast<Enemy*>(_entity);
        if (auto* intent = enemy->getIntent())
        {
            _intentLabel->setString(intent->describe());
            _intentLabel->setTextColor(colorForIntent(intent->kind()));
        }
    }
}
```

状态图标（"易伤 2"）直接遍历 `_entity->getStatuses()` 生成小标签，图标数量变化时重建即可——状态最多五六种，重建比做增量更新简单得多。

### 7.5 HudLayer：能量、牌堆与结束回合

`HudLayer` 每帧不需要更新，只在事件后调用 `refresh()`。它需要一个指向 `Battle` 的弱引用才能读能量和牌堆数量：

```cpp
class HudLayer : public cocos2d::Node
{
public:
    static HudLayer* create(Battle* battle);   // 自定义 create，需要 Battle 才能读数据
    void refresh();

    std::function<void()> onEndTurn;           // 按钮回调，由 BattleScene 注入
private:
    Battle* _battle = nullptr;                 // 非拥有
};
```

能量球用 `DrawNode` 画圆，牌堆计数用标签，结束回合按钮用 `MenuItemLabel`（不依赖图片）：

```cpp
auto* endTurnLabel = Theme::label("结束回合", 32);
auto* endTurnItem  = cocos2d::MenuItemLabel::create(
    endTurnLabel,
    [this](cocos2d::Ref*) { if (onEndTurn) { onEndTurn(); } });
endTurnItem->setPosition(cocos2d::Vec2(1720.f, 210.f));
auto* menu = cocos2d::Menu::create(endTurnItem, nullptr);
menu->setPosition(cocos2d::Vec2::ZERO);
addChild(menu, 1);
```

`HudLayer` 在玩家回合结束后要把按钮置灰（`endTurnItem->setEnabled(false)`），否则玩家可能在敌人回合里连点，把状态机推乱。这类"输入闸门"应该在 UI 层做一次，在 `Battle::endTurn` 里再判断一次 `isPlayerTurn()`，双保险。

### 7.6 动画与时序

v1 的事件处理是"即时演"：伤害飘字、血条变化、卡牌飞入弃牌堆各自播放，互不等待。这样做实现快，但连续两次伤害时两个飘字会重叠。

如果 M3 之后觉得表现太乱，再引入**事件队列**：`Battle` 在结算时把事件压进 `std::vector<PendingEvent>`，`BattleScene` 每 0.25 秒取一条播放。接口很小：

```cpp
// Battle 里增加
const std::vector<PendingEvent>& getPendingEvents() const;
void  consumePendingEvents();      // 表现层播完后调用
bool  isResolving() const;         // 正在结算时禁止出牌
```

这属于"表现层调度"，不影响规则层，所以可以最后再加。

---

## 8. 设计模式对照

### 8.1 类关系总图

```mermaid
classDiagram
    class Ref
    class Entity {
        <<abstract>>
        #int _hp
        #int _maxHp
        #int _block
        +isAlive() bool
        +takeDamage(raw, source) int
        +addBlock(amount)
        +addStatus(type, stacks)
        +onTurnStart()
        +onTurnEnd()
    }
    class Player {
        +gainEnergy(n)
        +spendEnergy(n) bool
    }
    class Enemy {
        +planNextIntent()
        +executeIntent(battle)
    }
    class StatusEffect {
        <<abstract>>
        +modifyOutgoingDamage(damage) int
        +modifyIncomingDamage(damage) int
        +onTurnEnd(owner)
    }
    class Card {
        <<abstract>>
        +canPlay(battle) bool
        +play(battle, target) bool
    }
    class CardEffect {
        <<abstract>>
        +apply(battle, source, target)
    }
    class CardPile {
        +pushTop(card)
        +popAt(index) Card
        +shuffle(rng)
    }
    class EnemyIntent {
        <<abstract>>
        +execute(battle, self)
        +describe() string
    }
    class Battle {
        +start()
        +tryPlayCard(card, target) bool
        +endTurn()
        +dealDamage(source, target, amount)
        +drawCards(n)
    }
    class TurnState {
        <<abstract>>
        +onEnter(battle)
        +onEndTurnRequested(battle)
    }
    class CardDef
    class CardDatabase
    class CardFactory
    class BattleScene

    Ref <|-- Entity
    Ref <|-- Card
    Ref <|-- CardEffect
    Ref <|-- StatusEffect
    Ref <|-- EnemyIntent
    Ref <|-- Battle
    Entity <|-- Player
    Entity <|-- Enemy
    Card <|-- AttackCard
    Card <|-- SkillCard
    Card <|-- PowerCard
    Entity "1" *-- "0..*" StatusEffect : 持有
    Card "1" *-- "1..*" CardEffect : 组合
    Enemy "1" o-- "1" EnemyIntent : 当前意图
    CardPile o-- "0..*" Card : 容器
    Battle o-- CardPile : 三个牌堆
    Battle --> TurnState : 驱动
    CardEffect ..> Battle : 通过门面结算
    CardFactory ..> Card : 创建
    CardFactory ..> CardDatabase : 查表
    BattleScene --> Battle : 调用 / 订阅事件
```

### 8.2 模式落点

| 模式 | 落点 | 解决什么问题 | 不这么写的后果 |
| --- | --- | --- | --- |
| 工厂方法 | `StatusEffect::create`、`CardEffect::create`、`CardFactory::create` | 调用方只提供"标签 + 数值"，不关心具体子类 | 构造逻辑散落成 `switch`，每加一种类型要改多处 |
| 策略 | `StatusEffect`、`CardEffect`、`EnemyIntent` | 行为和数值可替换（易伤是一种"承伤策略"） | 伤害公式里写满 `if (hasVulnerable)`，加一个 buff 改一次公式 |
| 状态 | `TurnState` 家族 | 回合阶段行为不同，非法输入要拒绝 | 一堆 `bool _isPlayerTurn / _isResolving / _isOver` 互相嵌套 |
| 观察者 | `EventDispatcher` 自定义事件 | 规则层通知 UI，但不认识 UI | `Battle` 直接持有 `BattleScene`，逻辑无法脱离画面测试 |
| 模板方法 | `Card::play` | 出牌流程固定：校验 → 扣能量 → 执行 → 移堆 | 50 张卡各写一遍流程，总有人漏扣能量 |
| 门面 | `Battle` | 表现层只需要少量接口，状态修改集中一处 | UI 直接改 `Entity` 的血量和牌堆，事件到处发 |
| 组合 | `Card._def.effects` 列表 | 一张卡由多个效果拼成（伤害 + 易伤） | 组合卡要单独写类，卡牌类数量爆炸 |
| 单例 | **不使用** | `CardDatabase` 是无状态只读表，静态函数足够 | 引入全局可变状态，测试和初始化顺序都变复杂 |

答辩时可以补一句：这里刻意没有给 `Battle` 做单例。单例适合"全局唯一且需要跨模块访问"的对象，而 `Battle` 的生命周期就跟着 `BattleScene` 走，做成单例反而制造了生命周期混乱——这属于典型的"知道模式但不用"。

---

## 9. 分辨率、坐标与字体

### 9.1 设计分辨率：1920 × 1200 + FIXED_HEIGHT

模板原来是 480×320，做卡牌游戏太小。选择 1920×1200 的理由有三条：宽高比 16:10 与你的 2560×1600 显示器完全一致，大屏上是 1.333 倍的整数比缩放；开发窗口用 1600×1000 时正好完整显示 1920×1200 设计区（没有多出或裁掉的宽度），布局所见即所得；1080p 屏幕上是 0.9 倍缩小，文字依然清晰。

`ResolutionPolicy::FIXED_HEIGHT` 的机制是"高度固定为设计高度，宽度按屏幕比例反算"。引擎在 `GLView::updateDesignResolutionSize` 里会改写 `_designResolutionSize.width`，所以实际可见宽度会随屏幕变化：

| 运行环境 | 缩放比例 | `getVisibleSize()` |
| --- | --- | --- |
| 2560×1600 全屏 | 1.333 | 1920 × 1200（正好） |
| 1920×1080 全屏 | 0.900 | 2134 × 1200（左右多出 214） |
| 1600×1000 默认窗口 | 0.833 | 1920 × 1200（正好） |
| 1366×768 全屏 | 0.640 | 2134 × 1200 |

由此得到一条布局纪律：**高度可以写死（永远是 1200），宽度永远用 `visibleSize.width` 现算**。不要假设宽度是 1920。

`AppDelegate.cpp` 需要改三处：

```cpp
static cocos2d::Size designResolutionSize = cocos2d::Size(1920, 1200);

glview = GLViewImpl::createWithRect("MyHomework",
             cocos2d::Rect(0, 0, 1600, 1000));       // 窗口默认 1600×1000，1080p 屏幕也放得下

glview->setDesignResolutionSize(designResolutionSize.width,
                                designResolutionSize.height,
                                ResolutionPolicy::FIXED_HEIGHT);
```

模板里那三段 `frameSize.height > mediumResolutionSize.height` 的 `setContentScaleFactor` 判断可以整段删掉：那是为"多套分辨率的图片资源"准备的，本项目全是矢量绘制，没有资源集要切换，保持 `contentScaleFactor = 1.0` 即可。

启动场景从 `HelloWorld::createScene()` 改成 `BattleScene::create()`（M0 阶段可以先用一个只显示标题的空场景，验证分辨率与字体）。

> 备选：如果你的显示器是唯一目标平台，也可以把设计分辨率设成 2560×1600，大屏上 1:1、1080p 上 0.675 缩小，文字最锐利。代价是所有尺寸常量要按 2560 宽重新排一遍。本期先用 1920×1200 保持通用。

### 9.2 坐标与布局约定

cocos2d 的坐标原点在**左下角**，`getVisibleOrigin()` 在 FIXED_HEIGHT 下始终是 `(0, 0)`。UI 一律用 `setAnchorPoint` 定位，不靠 `contentSize` 推算：

| 元素 | 位置（设计坐标） | 说明 |
| --- | --- | --- |
| HUD 顶栏 | `y = 1140` | 能量、牌堆计数、回合数 |
| 玩家 | `(offsetX + 330, 470)` | 左侧，血条在角色上方 |
| 敌人 | `(offsetX + 1480, 520)` | 右侧，意图标签在头顶 |
| 手牌 | `y = 170` | 水平居中，用 `visibleSize.width * 0.5f` |
| 结束回合 | `(offsetX + 1720, 210)` | 右下 |
| 战斗日志 | 左上，`(offsetX + 60, 1000)` | 可选，M3 |

`offsetX = (visibleSize.width - 1920) * 0.5f` 是宽屏居中量。定义在 `BattleScene` 里，往下传给各个视图的初始位置即可（视图本身不需要知道屏幕多宽）。

视觉常量全部集中在 `Theme.h`，改配色、改卡牌尺寸只动这一个文件：

```cpp
// Theme.h —— 头文件里只放常量与 inline 小函数，不产生需要链接的符号
#pragma once
#include "cocos2d.h"

namespace Theme
{
    constexpr float kDesignWidth  = 1920.f;
    constexpr float kDesignHeight = 1200.f;

    constexpr float kCardWidth   = 220.f;
    constexpr float kCardHeight  = 300.f;
    constexpr float kHandY       = 170.f;
    constexpr int   kPlayerMaxHp = 80;

    // Color4F 给 DrawNode，Color3B 给 Label
    static const cocos2d::Color4F kCardBody  (0.16f, 0.15f, 0.20f, 1.f);
    static const cocos2d::Color4F kCardBorder(0.85f, 0.78f, 0.55f, 1.f);
    static const cocos2d::Color4F kHpRed     (0.80f, 0.25f, 0.22f, 1.f);
    static const cocos2d::Color3B kTextLight (235, 230, 220);
    static const cocos2d::Color3B kTextDim   (160, 155, 145);

    const char* const kFontPath = "fonts/NotoSansSC-Regular.ttf";

    inline cocos2d::Color4F toColor4F(const cocos2d::Color3B& c, float a = 1.f)
    {
        return cocos2d::Color4F(c.r / 255.f, c.g / 255.f, c.b / 255.f, a);
    }

    inline cocos2d::Label* label(const std::string& text, float size,
                                 const cocos2d::Color3B& color = kTextLight)
    {
        auto* l = cocos2d::Label::createWithTTF(text, kFontPath, size);
        l->setTextColor(color);
        return l;
    }
}
```

> `static const` 的 `Color4F` 在每个 `.cpp` 里各有一份副本，对 Demo 这点体量没有影响；如果以后常量变多，可以升级成 C++17 的 `inline constexpr` 变量，整个工程共享一份。

### 9.3 字体：必须自带一个中文字体

模板自带的 `fonts/arial.ttf` 和 `Marker Felt.ttf` 都**不含中文字形**。直接用 `Label::createWithTTF("打击", "fonts/arial.ttf", 32)` 会显示成方框或者干脆空白。`Label::createWithSystemFont("微软雅黑", ...)` 在桌面端也不能指望：cocos2d-x 4.0 在 Windows 上没有完整的系统字体枚举与回退，换台机器或换平台就可能失效。

所以：把一个中文 TTF 放进 `Resources/fonts/`，并在 `Theme.h` 里只保留一个路径常量：

```cpp
const char* const kFontPath = "fonts/NotoSansSC-Regular.ttf";
```

推荐 Noto Sans SC、思源黑体或阿里巴巴普惠体（都可免费商用）。完整字体通常 10–20 MB，建议用 `fonttools` 做子集化，只保留 ASCII、标点和常用汉字，通常能压到 1–2 MB。验证方法很简单：跑起来看"打击"两个字是否正常，出现方框就是字体缺字。

临时方案：M1 阶段卡牌名先用英文（Strike / Defend / Bash），把逻辑跑通，再做字体。

---

## 10. 内存管理规范

cocos2d-x 用引用计数，规则不多，但违反任何一条都会变成偶发崩溃。下面几条是必须遵守的。

**规则 1：凡是 `Ref` 子类，一律用 `create()` 构造。** `create()` 内部 `new` 之后会 `autorelease()`，交给自动释放池，不用手动 `delete`。需要带参数的构造就自己写一个同名的静态 `create`：

```cpp
Enemy* Enemy::create(const EnemyDef& def)
{
    auto* enemy = new (std::nothrow) Enemy();
    if (enemy != nullptr && enemy->init(def))
    {
        enemy->autorelease();
        return enemy;
    }
    CC_SAFE_DELETE(enemy);
    return nullptr;
}
```

**规则 2：持有 `Ref` 对象用 `cocos2d::Vector`，不要用裸 `std::vector`。**

```cpp
std::vector<Card*> hand;        // 错：不 retain，自动释放池一清就悬空
cocos2d::Vector<Card*> hand;    // 对：pushBack 内部 retain，析构时 release
```

**规则 3：跨容器搬运必须先 retain。** 从 `CardPile` 取出一张牌再放进另一个堆，中间有一个引用计数可能归零的瞬间，`popAt` 的写法见 §4.4。

**规则 4：不要用 `std::shared_ptr` 管理 `Ref` 子类。** 两套引用计数会互相打架，`shared_ptr` 析构时又调一次 `release`，等于双重释放。项目里统一用 `Ref` 的计数，`std::shared_ptr` 只在纯 C++ 结构（比如 `std::vector<int>`、配置对象）上用。

**规则 5：视图与模型之间只能是单向的弱引用。** `CardView` 存 `Card*` 但不 `retain`，`EntityView` 存 `Entity*` 也不 `retain`。模型的所有权在 `Battle`，视图只是"看"它。反过来 `Battle` 也绝不可以持有任何 `Node*`。

**规则 6：事件监听必须在 `onExit` 里移除。** `EventDispatcher` 是全局单例，它 retain 了监听器，而监听器的 lambda 里捕获了 `this`。场景销毁后事件还在派发，就变成野指针崩：

```cpp
void BattleScene::onExit()
{
    auto* dispatcher = Director::getInstance()->getEventDispatcher();
    for (auto* listener : _listeners)
    {
        dispatcher->removeEventListener(listener);
    }
    _listeners.clear();
    Scene::onExit();
}
```

**规则 7：延时回调用 `Node::scheduleOnce`，不要用 `std::thread` 或自己写定时器。**

```cpp
this->scheduleOnce([this](float dt) { this->refreshEntityViews(); }, 0.2f, "refresh_entity");
```

`Node` 销毁时引擎会自动取消挂在它身上的调度器；自己起的线程既不能碰 UI，也不会自动停。

**规则 8：死亡单位只标记、不立即删除。** `Entity` 血量归零时可能正在被 `Battle` 遍历、被效果引用、被视图绘制。正确做法是把它留在容器里，回合结算完再统一清理：

```cpp
void Battle::cleanupDead()
{
    for (ssize_t i = _enemies.size() - 1; i >= 0; --i)
    {
        if (!_enemies.at(i)->isAlive())
        {
            _enemies.erase(i);   // Vector 负责 release
        }
    }
}
```

**析构顺序**：`BattleScene` 析构时先由 `~BattleScene()` 释放 `_battle`，然后才轮到 `Node` 基类析构子节点。所以 `EntityView` / `CardView` 的析构函数里**绝对不能访问 `_entity` / `_card`**（此时模型可能已经被释放）。视图的清理逻辑放在 `onExit()` 里，并且只做 UI 相关的事情。

---

## 11. 数值设计（v1）

### 11.1 玩家

| 属性 | 数值 |
| --- | --- |
| 初始 / 最大生命 | 80 |
| 每回合能量 | 3 / 3 |
| 每回合抽牌 | 5 |
| 手牌上限 | 10（超出则不再抽） |

### 11.2 初始牌组（10 张）

| 卡牌 | id | 类型 | 费用 | 效果 | 数量 |
| --- | --- | --- | --- | --- | --- |
| 打击 | `strike` | 攻击 | 1 | 造成 6 点伤害 | 5 |
| 防御 | `defend` | 技能 | 1 | 获得 5 点护甲 | 4 |
| 痛击 | `bash` | 攻击 | 2 | 造成 8 点伤害，施加 2 层易伤 | 1 |

### 11.3 敌人

| 敌人 | id | 生命 | 意图循环 |
| --- | --- | --- | --- |
| 颚虫 | `jaw_worm` | 42 | 猛咬（攻击 11）→ 拍击（攻击 7 + 护甲 5）→ 蓄力（力量 +3）→ 循环 |
| 邪教徒 | `cultist` | 48 | 仪式（力量 +3）→ 猛击（攻击 6）→ 猛击（攻击 6）→ 循环 |

v1 只放一个颚虫，第二个敌人用来验证"敌人列表"不是硬编码的。

### 11.4 伤害与护甲

```
1. 基础伤害来自卡牌或意图
2. 加上攻击方的力量          final = base + strength
3. 攻击方有虚弱              final = floor(final * 0.75)
4. 承伤方有易伤              final = floor(final * 1.5)
5. 护甲先吸收              blocked = min(block, final)
6. 剩余扣血                hp -= (final - blocked)
7. 格挡在拥有者回合开始时清零（不跨回合保留）
```

中毒是例外：`PoisonEffect` 在回合末直接扣血，不经过护甲，也不受力量和易伤影响。

### 11.5 胜负判定

每次伤害结算后检查：敌人全部死亡 → 胜利；玩家死亡 → 失败。判定后进入 `BattleOverState`，之后所有 `tryPlayCard` 与 `endTurn` 都应返回 `false`，UI 弹出结算面板。

---

## 12. 分阶段实施路线

每个阶段都有可运行的验收点，不要一次把 20 多个文件全写完再编译——那种做法在 cocos2d-x 里通常是几百个链接错误一起出现。

### M0 · 工程准备（约半天）

改动：`AppDelegate.cpp` 改分辨率与窗口、删掉 `setContentScaleFactor` 分支、启动场景改成 `BattleScene`；新增 `Theme.h`、`view/BattleScene.h/.cpp`（只画背景、标题和一张静态占位卡）；`Resources/fonts/` 放入中文字体；删除 `HelloWorldScene.h/.cpp`。

新增文件：

```
Classes/Theme.h
Classes/view/BattleScene.h
Classes/view/BattleScene.cpp
```

`CMakeLists.txt` 改动（这一步不做就是链接错误）：

```cmake
list(APPEND GAME_SOURCE
     Classes/AppDelegate.cpp
     Classes/view/BattleScene.cpp
     )
list(APPEND GAME_HEADER
     Classes/AppDelegate.h
     Classes/Theme.h
     Classes/view/BattleScene.h
     )
```

原 `CMakeLists.txt` 里 `Classes/HelloWorldScene.cpp` 和 `Classes/HelloWorldScene.h` 两行要一并删掉，否则文件删了、CMake 还在引用，configure 阶段就报找不到源文件。

验收：1600×1000 窗口打开，背景正常，中文标题不乱码，一张占位卡显示在屏幕下方居中。

### M1 · 纯逻辑战斗（1–2 天）

改动：`core/Random`、`model/*`、`data/*`、`battle/*` 全部写完；`BattleScene::init()` 里用 `CCLOG` 打一场模拟战斗（抽 5 张 → 依次打出打击 → 结束回合 → 敌人行动），验证数值。

新增文件：

```
Classes/core/Random.h / .cpp
Classes/core/BattleEvents.h
Classes/model/Entity.h / .cpp
Classes/model/Player.h / .cpp
Classes/model/Enemy.h / .cpp
Classes/model/StatusEffect.h / .cpp
Classes/model/Card.h / .cpp
Classes/model/CardEffect.h / .cpp
Classes/model/CardPile.h / .cpp
Classes/model/EnemyIntent.h / .cpp
Classes/data/CardDef.h
Classes/data/CardDatabase.h / .cpp
Classes/data/CardFactory.h / .cpp
Classes/data/EnemyDef.h
Classes/data/EnemyDatabase.h / .cpp
Classes/battle/Battle.h / .cpp
Classes/battle/TurnState.h / .cpp
```

验收：控制台连续跑 3 个回合，伤害数字和"6 → 易伤后 9 → 再加力量"这类组合能对上；同一随机种子每次运行结果一致。

### M2 · 卡牌 UI 与交互（2–3 天）

新增：`view/CardView`、`view/HandLayer`、`view/EntityView`、`view/HudLayer`，在 `BattleScene` 里接上事件。

验收：能用手牌打完一场；能量不够时牌变灰且拖不出去；拖到一半松手会弹回；结束回合按钮在敌人回合不可点。

### M3 · 意图、状态机与结算表现（约 2 天）

新增：敌人意图气泡、伤害飘字、死亡淡出、胜负面板；`TurnState` 接上事件（`kTurnStarted` 刷新 HUD）。可选引入 §7.6 的事件队列。

验收：完整一局，敌人意图显示与实际伤害一致，胜利/失败都有明确的结束画面。

### M4 · 数据驱动与扩展验证（约 1 天，选做）

改动：`CardDatabase` 改为读 JSON（`FileUtils::getInstance()->getStringFromFile` + 引擎自带 `rapidjson`）；新增 5–10 张卡、第二个敌人；加一个最简单的遗物（订阅 `kDamageDealt`，验证观察者模式）。

验收：加卡只改 JSON，不改任何 `.cpp`（除了可能加新 `EffectKind`）。

**每新增一个 `.cpp` 都要在 `CMakeLists.txt` 的 `GAME_SOURCE` 里加一行；`.h` 加到 `GAME_HEADER`。** 新增目录不需要在 CMake 里声明，但文件必须逐个列出。

---

## 13. 已知取舍

**为什么卡牌不全部数据驱动。** 纯数据驱动（只有 `CardDef`、没有 `AttackCard` 等子类）也行，但"攻击牌必须选目标"、"能力牌打出后不进弃牌堆"这类规则就只能塞进 `CardDef` 的布尔字段，再加特殊分支。保留三个子类，把"类型规则"放在类型上、把"数值"放在数据里，边界更清楚，也能在答辩时说清"什么该用继承、什么该用组合"。

**为什么用同步事件而不是消息队列。** 事件同步派发，调试时调用栈是连续的，出问题好定位；代价是动画只能即时播放。事件队列放到 M3 之后，属于表现层的优化，不影响规则层。

**为什么 v1 不做地图和遗物。** 单场战斗已经能覆盖"抽象、多态、模式、内存管理"所有考点；地图是流程层，遗物是观察者的应用，都属于加分项而不是必选项。事件表里预留了 `kDamageDealt`，做遗物时不用改任何现有类。

**为什么不用 `dynamic_cast` 区分敌我。** 视图在构造时就知道自己是玩家还是敌人，传一个 `bool` 即可。依赖 RTTI 会让"这个类到底是什么"变成运行时问题，而它本来是编译期就确定的。

**为什么 `CardPile` 不继承 `Ref`。** 它没有需要跨模块共享的身份，就是 `Battle` 里的三个值成员；做成 `Ref` 反而要处理 `retain/release`，没有收益。

---

## 附录 A · 命名与代码风格

沿用现有工程文件的风格：4 空格缩进、大括号换行（Allman）、`USING_NS_CC;` 只在 `.cpp` 里用。

| 类别 | 规则 | 示例 |
| --- | --- | --- |
| 类 / 结构体 | 大驼峰 | `BattleScene`、`CardDef` |
| 函数 / 成员函数 | 小驼峰 | `tryPlayCard`、`getHand` |
| 成员变量 | 下划线 + 小驼峰 | `_drawPile`、`_state` |
| 常量 | `k` + 大驼峰 | `kCardWidth`、`kDamageDealt` |
| 文件名 | 与类名一致 | `CardView.h` / `CardView.cpp` |
| 断言 | `CCASSERT` | `CCASSERT(index >= 0, "越界")` |

所有判空都写 `nullptr`，不用 `NULL`；`auto` 只用于类型明显的局部变量（`auto* view = ...`），接口和成员变量写完整类型。

## 附录 B · 一页速查

- 改数值：`CardDatabase::all()` 与 `EnemyDatabase::all()`
- 加一种新卡：先在 `CardDef` 的 `effects` 里拼，不够再在 `CardEffect` 加子类 + 工厂分支
- 加一种 buff：`StatusEffect` 新增子类，在 `StatusEffect::create` 的 `switch` 里注册
- 改回合流程：只动 `TurnState` 三个类的 `onEnter` / `onEndTurnRequested`
- UI 不刷新：先查 `BattleScene::subscribeBattleEvents` 有没有订阅对应事件，再查 `refresh()` 有没有被调用
- 崩溃在事件回调里：九成是 `onExit` 忘记移除监听，或者载荷指针被存下来用了
- 新增文件后链接报错：`CMakeLists.txt` 少登记了 `.cpp`
- 中文变方框：`Theme::kFontPath` 指向的字体不含中文

