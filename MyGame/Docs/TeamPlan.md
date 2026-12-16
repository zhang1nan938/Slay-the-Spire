# 四人分工与协作手册

> 项目：联机卡组构筑冒险（参考《杀戮尖塔》）· C++ / cocos2d-x 4.0  
> 仓库：https://github.com/zhang1nan938/Slay-the-Spire  
> 版本：v0.1（2026-12-07）  
> 配套文档：`Docs/Architecture.md`（战斗切片的类设计）。本文档把范围扩大到作业要求的完整功能，并给出四人分工与 Git 流程。

---

## 0. 分工速览

| 成员 | 方向 | 一句话职责 | 主要产物 |
| --- | --- | --- | --- |
| A | 战斗规则引擎 | 回合、能量、牌堆、伤害/护甲/中毒的结算顺序、事件派发、跨战斗状态 | `Battle`、`TurnState`、`Card`、`CardEffect`、`CardPile`、`RunState`、单元测试 |
| B | 角色 / 敌人 / 遗物 / 内容 | 2 个角色、2 普通敌人 + 1 首领、3 件遗物、卡牌表与奖励池、地图数据 | `Entity`、`StatusEffect`、`EnemyIntent`、`Relic`、`CardDatabase` 等 |
| C | UI 与场景流程 | 从主菜单到结算的全部画面与交互反馈 | 战斗界面 5 个类 + 6 个场景 + `Theme` |
| D | 工程基建 / 联机 / 文档 | 仓库与构建、测试框架、局域网联机、README 与答辩材料 | `.gitignore`、CMake、`NetworkTransport`、`RoomScene`、`README.md` |

分配原则：A 需要最懂 C++ 与设计模式（规则最集中，答辩被问得最多）；B 要有耐心做内容与数值；C 需要审美和交互感；D 要细心，且愿意啃网络这块硬骨头。**四个方向工作量大致相当，不存在"打杂"的那一个。**

---

## 1. 作业要求 → 模块对照

这张表用来验收：每条要求都能指到具体的类和负责人，答辩时按这张表讲。

| 作业要求 | 由谁实现 | 落点 |
| --- | --- | --- |
| 1. 2 个可玩角色 + 独立初始牌组 + 专属机制 | B（机制接口在 A） | `CharacterDatabase`、`Player` 子类、`Entity::onTurnStart` 钩子 |
| 2. 抽牌堆 / 手牌 / 弃牌堆 / 能量 / 洗牌 / 目标校验 | A（界面反馈在 C） | `CardPile`、`Battle::tryPlayCard`、`CardView` 的拒绝动画 |
| 3. 伤害 / 护盾 / 中毒，优先级与清除时机 | A 定规则，B 实现状态 | `Entity::takeDamage`、`StatusEffect`、§7.1 结算规则 |
| 4. 3 件遗物，覆盖战斗开始 / 出牌 / 回合结束 | B 实现，A 提供钩子 | `Relic` 家族、`Battle` 的三个调用点 |
| 5. 2 普通敌人 + 1 首领，意图可查看、会随战况改变 | B | `EnemyIntent`、`ConditionalIntent`、`EnemyDatabase` |
| 6. 1 章分支冒险 + 战后选牌 + 首领战 + 角色选择 + 结算 | C（场景）+ B（数据）+ A（RunState） | `MapScene`、`RewardScene`、`ResultScene`、`MapDef` |
| 7. 双人局域网创建/加入房间、准备、共同战斗 | D | `RoomScene`、`NetworkTransport`、`BattleSync` |
| 每人提交记录 | 全员 | 每人独立分支 + PR（§9） |
| 3 项 C++ 特性说明 | 全员，D 汇总 | §11 的对照表 |
| README 与可复现构建 | D | `README.md` + `scripts/build.ps1` |
| 文档说明职责与规则 | D 汇总，A/B 提供 | `Architecture.md` + 本文档 |

**范围提醒**：作业要求的是"单机完整冒险 + 联机合作"，比你目前写的战斗切片大一圈。建议顺序是**先把单人 7 项里的 1–6 做扎实，联机最后两周补**（这也是你选的方案）。联机只要求"创建/加入房间、准备、进入并结束一场战斗"，不需要整章联机。

---

## 2. 通用协作规则

**规则 1：接口先行。** 第一周每个人先把自己的头文件写出来、能编译通过，`.cpp` 里返回假数据即可。这样别人可以立刻基于接口写代码，不用等你实现完。A 的 `Battle` 接口和 B 的 `Entity` 接口是全组的公共依赖，必须最先定稿。

**规则 2：目录归属。** 一个文件只有一个负责人，别人只能读不能改。要改别人的接口，先在群里说，由负责人改完再通知。目录划分见 `Architecture.md` §3，新增：

```
Classes/
├── scene/         C（MainMenu / CharacterSelect / Map / Reward / Result）
├── network/       D（NetworkTransport / CommandCodec / BattleSync）
├── tests/         A + D（TestRunner 与用例）
└── data/          B（所有 *Database、*Def）
```

**规则 3：CMakeLists 只追加。** 每个人在自己的模块末尾 `list(APPEND GAME_SOURCE ...)` 里加自己新增的 `.cpp`，不要重排别人的行。冲突时两边都保留即可（§9.7）。

**规则 4：提交粒度。** 一天至少一次 commit，一次 commit 只做一件事。提交信息格式见 §9.8，例如 `feat(battle): 支持中毒在回合末结算`。

**规则 5：合并前必须能编译。** PR 之前本地跑一次完整编译；改到别人的文件必须在 PR 描述里说明原因。

---

## 3. 成员 A：战斗规则引擎

### 3.1 负责的类

| 类 / 文件 | 职责 | 对外接口 |
| --- | --- | --- |
| `battle/Battle` | 战斗门面：拥有玩家、敌人、三个牌堆、回合数、遗物列表；驱动回合状态机 | `start()`、`tryPlayCard()`、`endTurn()`、`dealDamage()`、`gainBlock()`、`drawCards()`、`applyStatus()`、`gainEnergy()`、查询接口 |
| `battle/TurnState` + `PlayerTurnState` / `EnemyTurnState` / `BattleOverState` | 回合阶段的多态行为；非法操作在这里拒绝 | `onEnter()`、`onEndTurnRequested()`、`acceptsCardPlay()` |
| `model/Card` + `AttackCard` / `SkillCard` / `PowerCard` | 出牌流程模板：校验 → 扣能量 → 执行效果 → 移堆 | `canPlay()`、`play()`、`getDestination()` |
| `model/CardEffect` + 6 个具体效果 + `EffectFactory` | 伤害、群伤、护甲、抽牌、能量、施加状态、引爆中毒 | `apply(Battle&, Entity* source, Entity* target)` |
| `model/CardPile` | 抽牌堆 / 手牌 / 弃牌堆；洗牌、抽空回洗 | `pushTop()`、`popAt()`、`shuffle()`、`pushCardsFrom()` |
| `model/RunState` | **跨战斗**状态：牌组、当前 HP、遗物、金币、地图进度 | `startRun()`、`addCard()`、`heal()`、`advanceNode()` |
| `core/Random` | 可复现随机数（同一个种子每次结果一致，答辩演示用） | `nextInt(n)`、`seed()` |
| `core/BattleEvents` | 事件名常量与载荷结构体 | — |
| `core/CombatLog` | 战斗日志文本生成（"史莱姆受到 9 点伤害"） | `append()`、`toString()` |

### 3.2 具体任务

第一周：写出 `Battle` / `Card` / `CardEffect` / `CardPile` 的头文件（不含实现），和 B 对齐 `Entity` 接口，保证全组能编译。第二周：实现回合流程与结算。第三周：补 `RunState`、遗物调用点、单元测试。第四周：配合 C 修交互问题，配合 D 暴露联机接口。

必须做对的几件事：

**结算是唯一入口。** 所有改数据的行为都走 `Battle` 的公开函数，`CardEffect` 和 `Relic` 不允许直接改 `Entity` 的私有字段。这条纪律决定了事件不会漏发、日志不会漏记。

**出牌校验要完整。** 依次检查：当前是不是玩家回合 → 这张牌是否在玩家手牌里 → 能量是否足够 → 目标是否合法（攻击牌必须有活着的敌人目标）→ 战斗是否已结束。任何一项不满足就返回 `false`，**不扣能量、不移除卡牌**，由 C 负责给玩家反馈。作业要求明确写了"拒绝无效操作时须给出适当反馈，且不消耗能量或卡牌"。

**遗物钩子的三个调用点。** 战斗开始时（`Battle::start` 里，抽初始手牌之前）、每张牌结算前（`Card::play` 调用 `onResolve` 之前）、回合结束时（`TurnState` 的 `onEndTurnRequested` 里）。同一时机的调用顺序固定：**遗物按装备顺序 → 卡牌自身效果 → 状态效果**，这条要写进文档（作业要求第 4 条）。

**牌堆抽空的处理。** 抽牌时若抽牌堆为空：把弃牌堆洗回抽牌堆再抽；两者都空则停止抽牌，不报错。手牌上限 10，满了就不再抽。

**死亡延迟清理。** 血量归零只做标记，等当前结算（一张牌的所有效果）跑完再统一从敌人列表移除，避免效果遍历时容器被改。

### 3.3 单元测试（加分项）

作业的加分项里写了"对有代表性的规则和边界情况提供可运行的单元测试"。A 负责写，D 负责把测试接进构建：

- 伤害公式：基础 6 + 力量 3 = 9；再挂易伤 → 13；再挂虚弱 → 9（注意取整顺序）
- 护甲：10 点攻击打 5 点护甲 → 扣 5 血；护甲在自己回合开始时清零
- 中毒：无视护甲；每回合 -1 层
- 牌堆：抽牌堆空 → 弃牌堆洗回；两堆全空 → 抽牌返回空
- 非法操作：能量不足 / 不是自己回合 / 目标非法 → 返回 false 且状态不变
- 同一张牌被重复打出 → 第二次失败

测试不依赖 cocos2d 渲染，可以直接用 `CCLOG` 或简单断言跑在控制台。建议做一个 `TestsScene`，按 F1 跑全部用例并把结果打到屏幕和控制台，答辩时很好演示。

### 3.4 验收标准

控制台连跑 3 个回合数值正确；上面 6 组测试全过；同一随机种子两次结果完全一致；`tryPlayCard` 的非法分支有日志可查。

---

## 4. 成员 B：角色、敌人、遗物与内容

### 4.1 负责的类

| 类 / 文件 | 职责 |
| --- | --- |
| `model/Entity` | 生命、护甲、状态集合；伤害修正钩子 |
| `model/Player` + 两个角色子类 | 能量；角色专属机制 |
| `model/Enemy` | 意图循环、执行意图 |
| `model/EnemyIntent` + `AttackIntent` / `DefendIntent` / `BuffIntent` / `ConditionalIntent` | 敌人下一步行动；`describe()` 给 UI 显示 |
| `model/StatusEffect` + 力量 / 敏捷 / 易伤 / 虚弱 / 中毒 | 状态的数值与回合钩子 |
| `model/Relic` + 3 件具体遗物 | 三个触发时机 |
| `data/CardDef`、`CardDatabase`、`CardFactory` | 卡牌表（25–30 张） |
| `data/EnemyDef`、`EnemyDatabase` | 2 普通 + 1 首领 |
| `data/RelicDef`、`RelicDatabase` | 3 件遗物 + 展示用的名字/描述 |
| `data/CharacterDef`、`CharacterDatabase` | 2 个角色：初始牌组、初始遗物、机制说明 |
| `data/MapDef`、`RewardPool` | 1 章地图数据、战斗奖励卡池 |

### 4.2 两个角色（必须能演示出差别）

| 角色 | 初始牌组 | 专属机制 | 实现落点 |
| --- | --- | --- | --- |
| 铁甲战士 | 5 打击 / 4 防御 / 1 痛击 | **护甲保留**：回合开始时不清空护甲，而是保留 50%（向上取整） | 覆盖 `Player` 的 `onTurnStart()`，A 的 `TurnState` 只调虚函数 |
| 静默猎手 | 5 打击 / 4 防御 / 1 毒刃 | **毒爆**：打出一张"引爆"牌，消耗目标全部中毒层数，造成等量伤害 | 新增 `EffectKind::DetonatePoison`，效果类由 A 加，数值由 B 配 |

这两个机制正好对应作业举的两个例子（保留护盾、消耗中毒层数），答辩时直接演示即可。注意静默猎手的毒爆需要 A 新增一个效果类，这是跨模块改动，**第二周就要提出来**，不要拖到集成时。

### 4.3 三件遗物（覆盖三个触发时机）

| 遗物 | 触发时机 | 效果 | 演示点 |
| --- | --- | --- | --- |
| 燃烧之血 | 战斗开始 | 回复 6 点生命 | 进战斗立刻回血 |
| 手里剑 | 每次出牌 | 每打出第 3 张攻击牌，获得 1 点力量 | 与攻击牌联动，能讲清"计数 + 触发" |
| 学者的笔记 | 回合结束 | 若手牌为空，抽 1 张 | 与出牌顺序联动 |

作业要求"至少有一场战斗可以同时装备多件遗物，其中有遗物能与卡牌或状态产生联动"——手里剑 + 学者的笔记同时装备，一场战斗就能演示。**同一时机多个遗物的结算顺序按装备顺序**，写进文档。

### 4.4 敌人与意图

| 敌人 | 类型 | 血量 | 意图循环 |
| --- | --- | --- | --- |
| 颚虫 | 普通 | 42 | 猛咬（攻 11）→ 拍击（攻 7 + 护甲 5）→ 蓄力（力量 +3） |
| 邪教徒 | 普通 | 48 | 仪式（力量 +3）→ 猛击（攻 6）；**玩家护甲 ≥ 10 时改为"破防"（攻 9）** ← 动态意图 |
| 六火守卫 | 首领 | 140 | 第一阶段：灼烧（攻 8 + 施加虚弱）/ 防御；血量 < 50% 进入第二阶段：连续 3 段攻击 |

`ConditionalIntent` 在 `planNextIntent()` 时读取战斗状态（玩家护甲、自身血量、中毒层数）决定下一步。UI 显示的是"已经决定好的意图"，所以玩家看到的和实际执行的永远一致——作业要求里"界面须在实际执行前更新显示"这条就满足了。

### 4.5 内容量建议

卡池 25–30 张足够：15 张通用（打击、防御、重击、铁斩波、顺劈斩、真实之刃……）+ 每个角色 5 张专属。每张卡在 `CardDatabase` 里就是一条数据，不超过 5 行。地图 1 章 15 个节点、4 条分支、节点类型为普通战 / 精英 / 休息 / 宝箱 / 首领。

### 4.6 验收标准

每个角色、每件遗物、每种敌人的意图都能按"演示步骤"复现（写在 `Docs/Content.md` 里）；卡片描述与实际效果一致（比如"造成 9 点伤害"实际就是 9，不含力量加成时的基础值要标清楚）。

---

## 5. 成员 C：UI 与场景流程

### 5.1 负责的类

| 类 / 文件 | 职责 |
| --- | --- |
| `Theme.h` | 颜色、字号、尺寸、字体路径、绘制辅助 |
| `view/BattleScene` | 组装战斗界面、订阅事件、分发输入 |
| `view/CardView` | 单张卡的绘制、拖拽、悬停放大 |
| `view/HandLayer` | 手牌扇形布局、抽牌/出牌动画 |
| `view/EntityView` | 血条、护甲、状态图标、敌人意图气泡 |
| `view/HudLayer` | 能量球、牌堆计数、结束回合、遗物栏 |
| `view/BattleLogView` | 滚动战斗日志（作业要求"战斗日志应能追踪关键事件"） |
| `scene/MainMenuScene` | 开始游戏 / 联机 / 设置 / 退出 |
| `scene/CharacterSelectScene` | 选角色、看初始牌组 |
| `scene/MapScene` + `MapNodeView` | 分支地图、可选节点高亮、已走过路径 |
| `scene/RewardScene` | 战后三选一卡牌、跳过 |
| `scene/ResultScene` | 胜利 / 失败、返回菜单或重开 |
| `scene/SceneRouter` | 统一场景切换与参数传递（C 实现，D 的联机房间也用它） |

### 5.2 关键交互

**出牌两种方式**：拖拽到目标上松手，或单击选中后再点敌人。拖拽时如果能量不足，卡牌跟手但目标区不高亮，松手弹回并飘字"能量不足"。

**拒绝反馈**：任何非法操作都要有反馈——卡牌抖动（`Shake` 动作）+ 红色飘字说明原因（"能量不足""需要选择目标""不是你的回合"）。这是作业要求的明确打分点。

**手牌信息完整**：卡面必须同时显示费用、名称、描述、类型色带。鼠标悬停时放大到 1.15 倍并上浮，方便看清描述。

**面板信息**：能量、抽牌堆数量、弃牌堆数量、当前遗物图标（悬停显示描述）、敌人意图（含具体数值）、玩家与敌人的全部状态层数。

**流程完整性**：主菜单 → 选角色 → 地图 → 战斗 → 奖励 → 地图 → …… → 首领 → 结算 → 返回菜单。作业要求"能正常进入游戏、完成一局以及返回菜单或重新开始"，这条是硬性验收。

### 5.3 验收标准

不看控制台，只靠界面能从主菜单打到首领并结算；所有非法操作都有可见反馈；1024×768 窗口和全屏下布局都不错位（宽度用 `visibleSize` 算，见 `Architecture.md` §9）。

---

## 6. 成员 D：工程基建、联机与文档

### 6.1 负责的类与产物

| 产物 | 职责 |
| --- | --- |
| `.gitignore`、`README.md` | 仓库规范；开发环境、依赖版本、构建步骤、启动方式、操作说明、联机步骤 |
| `CMakeLists.txt` 维护 | 每周检查一次源文件列表是否完整（漏一个就链接失败） |
| `scripts/build.ps1` | 一键配置 + 编译（`cmake -B build ...` + `cmake --build build`） |
| `tests/TestRunner` | 极简单元测试框架（`TEST_CASE` 宏 + 断言 + 汇总），配合 A 的用例 |
| `app/SettingsLayer` | 音量、全屏开关（体验加分，工作量小） |
| `network/NetworkTransport` | TCP 连接/监听/收发，非阻塞 + 主线程轮询 |
| `network/CommandCodec` | 指令序列化（rapidjson），长度前缀分包 |
| `network/BattleSync` | 主机权威模式：主机跑 `Battle`，客户端发指令、收快照 |
| `scene/RoomScene` | 创建房间 / 输入 IP 加入 / 准备 / 开始 |
| `Docs/` | 整合 `Architecture.md`、`TeamPlan.md`、`Content.md`，答辩 PPT |

### 6.2 联机方案（最后两周做）

采用**主机权威**：一人当房主，`Battle` 只在房主机器上跑；客机只发两类指令（出牌、结束回合），收状态快照做显示。好处是规则只实现一份，不会出现两边结算不一致。

```
客机                     房主
出牌指令 ──────────────▶ Battle::applyCommand()
                      结算、发事件
显示 ◀────────────── 状态快照 / 事件列表
```

协议用文本 JSON 即可，消息格式：`{ "type": "play_card", "handIndex": 2, "target": 0 }`，前面加 4 字节长度前缀解决粘包。连接用 WinSock（`ws2_32.lib`），监听端口自定（如 9527），局域网内输入房主 IP 加入。房间阶段只需要：创建房间 → 对方加入 → 双方点准备 → 房主点开始 → 进入 `BattleScene`。

联机的验收：两台机器（或同一台开两个实例）能创建/加入房间、准备、进入同一场战斗、各自出牌、打完并看到一致的结果。

### 6.3 需要 A 配合的接口

`Battle::exportSnapshot()` 返回可序列化的战斗状态（双方 HP、护甲、状态、手牌、牌堆数、能量、回合、意图），`Battle::applyCommand(const BattleCommand&)` 让房主执行客机指令。这两个接口 A 在第三周就要留好空实现，D 第四周接。

### 6.4 验收标准

在一台没装过本工程的电脑上，按 README 从 clone 到跑起来不超过 20 分钟；`git shortlog -sn` 能看到每个人有实质提交；答辩材料齐全。

---

## 7. 接口契约（跨模块就靠这张表）

| 提供方 | 使用方 | 接口 | 约定 |
| --- | --- | --- | --- |
| A | B | `Battle::dealDamage / gainBlock / applyStatus / drawCards / gainEnergy` | B 的遗物、状态只能通过这些入口改数据 |
| A | B | `kBattleStarted`、`kCardPlayed`、`kTurnEnded`、`kDamageDealt`、`kEntityDied` | 事件载荷结构体定义在 `core/BattleEvents.h`，A 维护 |
| B | A | `Entity`、`StatusEffect`、`EnemyIntent`、`Relic` 的抽象接口 | A 只依赖抽象，不 `#include` 具体子类 |
| B | A | `CardDatabase::all()`、`EnemyDatabase::find()`、`RelicDatabase::all()` | 纯数据查询，无副作用 |
| A | C | `Battle` 的查询接口 + 全部事件 | C 不直接修改 `Battle` |
| A | C | `RunState` 只读视图 | 地图、结算读它 |
| B | C | `CardDef` / `EnemyDef` / `RelicDef` / `MapDef` | C 只读，字段变更要提前通知 |
| A | D | `exportSnapshot()` / `applyCommand()` | 快照必须是纯数据结构，方便 JSON |
| C | D | `SceneRouter::gotoRoom()` 等跳转 | 房间结束进入战斗 |
| D | 全员 | CMake 源文件列表、README、网络单例 | 每周检查 |

**变更流程**：改别人的接口 = 先发消息说明 → 对方改 → 你在下一个 PR 里用。不要直接改别人的文件。

---

## 8. 六周排期（自 2026-12-08 起，按实际答辩日期整体前后挪）

| 周次 | A 战斗规则 | B 内容 | C 界面 | D 基建 | 周末集成点 |
| --- | --- | --- | --- | --- | --- |
| W1（12/08–12/14） | 写出全部头文件与空实现；与 B 对齐 `Entity` 接口 | `Entity`/`StatusEffect`/`Enemy`/`Intent` 头文件；前 10 张卡与 2 个敌人数据 | `Theme`、`BattleScene` 静态布局、`CardView` 静态卡面、`MainMenuScene` | 建仓推送、README 骨架、CMake 能编译、`TestRunner` | 全员拉代码能编译，主菜单能进空战斗场景 |
| W2（12/15–12/21） | 回合/能量/牌堆/伤害/护甲/中毒；出牌校验 | 5 种状态、3 件遗物、2 个角色、全部卡表、首领数据 | 手牌布局、拖拽出牌、血条、意图、日志 | 测试接入构建；README 补构建步骤；设置面板 | 能用手牌打赢一场 |
| W3（12/22–12/28） | `RunState`、遗物钩子、`exportSnapshot` 空实现、单测补齐 | 地图数据、奖励池、`Docs/Content.md` | 地图、角色选择、战后选牌、结算 | `build.ps1`、文档整合、代码规范检查 | 单人全流程打通到首领 |
| W4（12/29–01/04） | `applyCommand` 与快照序列化 | 双人模式数值调整 | 房间入口、双人战斗界面 | `NetworkTransport`、`RoomScene`、`BattleSync` | 两台机器打完同一局 |
| W5（01/05–01/11） | 修 bug、数值平衡 | 内容补缺、描述校对 | 手感与反馈打磨 | 断线处理（可选）、文档与 PPT | 按 §10 验收清单逐条过 |
| W6（01/12–01/18） | 代码冻结、答辩演练 | 同左 | 同左 | 打包可执行 + Resources、提交材料 | 提交与答辩 |

如果只剩四周：把 W3 和 W4 合并，卡池砍到 18 张、地图砍到 10 节点 3 条分支，联机只做"创建/加入房间 + 一场战斗同步"，不做断线重连和设置面板。**砍功能要四个人一起决定，砍完更新本文档。**

---

## 9. Git 从零开始（空仓库）

你现在的本地工程 `D:\CocosProjects\MyHomework` 还没有 `.git`，远程仓库是空的。下面按"组长首次推送 → 队友加入 → 日常开发 → 合并"的顺序来。

### 9.1 每人先安装与配置（只做一次）

安装 [Git for Windows](https://git-scm.com/download/win)，装完在任意目录打开 PowerShell：

```powershell
git --version

git config --global user.name "你的名字"
git config --global user.email "你的GitHub邮箱"
git config --global init.defaultBranch main
git config --global core.autocrlf true      # Windows 换行符
git config --global core.quotepath false    # 中文文件名正常显示
```

`user.name` 会出现在每次提交记录里，**必须是本人的名字**，这是核查个人贡献的依据。四台电脑、四个 GitHub 账号，不要共用。

### 9.2 组长：首次提交并推送

`.gitignore` 已经建好在工程根目录，它会排除 `cocos2d/` 引擎源码和所有构建产物。**先确认它生效，再 `git add`**：

```powershell
cd D:\CocosProjects\MyHomework
git init
git status                 # 看一眼，列表里不应该出现 cocos2d/、*.vcxproj、.vs/
git add .
git status                 # 再确认一次，文件数量应该是几十个而不是几千个
git commit -m "chore: 初始化 cocos2d-x 4.0 工程与架构文档"
git branch -M main
git remote add origin https://github.com/zhang1nan938/Slay-the-Spire.git
git push -u origin main
```

第一次 push 会弹出登录窗口（Git Credential Manager），用浏览器登录 GitHub 授权即可；如果开了两步验证，需要用 Personal Access Token 当密码。

如果 `git status` 里出现了 `cocos2d/`，说明 `.gitignore` 没生效（检查文件名是不是 `.gitignore.txt`），先 `git rm -r --cached cocos2d` 再重新提交。

如果远程仓库初始化时勾选了 README，push 会被拒绝，先执行：

```powershell
git pull --rebase origin main
git push -u origin main
```

### 9.3 队友：加入并克隆

组长在 GitHub 仓库页 **Settings → Collaborators → Add people** 邀请另外三人（私有仓库必须邀请，公开仓库也需要才能推送）。

队友：

```powershell
git clone https://github.com/zhang1nan938/Slay-the-Spire.git
cd Slay-the-Spire
```

克隆下来只有源码，**没有引擎**。把 cocos2d-x 4.0 的 `cocos2d` 目录复制到工程根目录（与 `Classes` 同级），然后按 README 用 CMake 生成 VS 工程。引擎可以由组长打包发群里，保证四个人版本完全一致（都是 4.0，不要有人用 4.1）。

### 9.3.1 本地已经有工程，怎么并进仓库

如果仓库里已经有组长推的初始版本，不要在你的旧目录里 `git init` 后硬推（两份历史没有共同祖先，会变成 unrelated histories，很难合）。正确做法是"克隆一份新的，把本地新增的东西搬进去"：

```powershell
cd D:\CocosProjects
git clone https://github.com/zhang1nan938/Slay-the-Spire.git
cd Slay-the-Spire
```

然后把旧目录 `D:\CocosProjects\MyHomework` 里的这几样拷进新目录：

1. `cocos2d\`（引擎，被 .gitignore 排除，不会进仓库，但编译必须有）
2. 你负责的新文件：`Classes\model\`、`Classes\data\`
3. `Docs\`（如果仓库里还没有）
4. 确认新目录里有 `.gitignore`；没有就从旧目录拷一份，先在 main 上提交它

模板自带的文件（`AppDelegate`、`HelloWorldScene`、`CMakeLists.txt`、`Resources`）用仓库里的版本，不要从旧目录覆盖。

拷完先 `git status` 检查：列表里应该只有你新增的文件，**不能出现 `cocos2d/`、`*.vcxproj`、`build/`**。确认后再开分支提交：

```powershell
git switch -c feat/content-b
git add Classes/model Classes/data Docs .gitignore
git commit -m "feat(content): B 模块骨架（角色/敌人/遗物/数据表）"
git push -u origin feat/content-b
```

如果仓库现在是**空的**（一个提交都没有）：先让组长推一版初始工程（模板 + `.gitignore` + README），你再克隆。两个人各自推初始版本，同样会产生 unrelated histories。

### 9.4 每人一条长期分支

四人在 `main` 上并行开发会天天冲突，所以每人一条自己的分支，做完通过 PR 合回 `main`：

```powershell
git switch -c feat/battle-core     # A
git switch -c feat/content         # B
git switch -c feat/ui              # C
git switch -c feat/infra           # D
git push -u origin feat/battle-core
```

分支命名用 `feat/`（新功能）、`fix/`（修 bug）、`docs/`、`chore/` 前缀。分支可以一直用下去，不必每做完一件事就换。

### 9.5 日常循环（每天照着做）

```powershell
git switch feat/battle-core
git pull --rebase origin main        # 开工前先把 main 的最新改动接到自己分支上
# ……写代码、编译、自测……
git add Classes/battle/Battle.cpp Classes/battle/Battle.h CMakeLists.txt
git commit -m "feat(battle): 实现抽牌与弃牌堆回洗"
git push
```

要点：提交前先编译通过；一次只提交一件事；`git add` 尽量写具体文件，少用 `git add .`（容易把临时文件带进去）。

### 9.6 合并：走 Pull Request

做完一个完整功能（不是每行代码）就把分支合回 `main`：

1. 打开 GitHub 仓库，会看到 "Compare & pull request" 按钮，点它；
2. base 选 `main`，compare 选自己的分支，标题写清楚做了什么，描述里写"改了哪些模块、怎么自测的、有没有动别人的文件"；
3. 指定至少一位组员 review，重点看：有没有改别人负责的文件、`CMakeLists.txt` 是否登记了新文件、能不能编译；
4. 合并方式选 **Merge commit**（不要选 Squash）。Squash 会把多人的提交压成一个，个人贡献记录就没了，而作业明确要核查每个人的提交记录；
5. 合并后所有人都要同步：

```powershell
git switch main
git pull
```

### 9.7 冲突处理（你们最常遇到的是 CMakeLists.txt）

```powershell
git pull --rebase origin main
# 终端提示 CONFLICT (content): Merge conflict in CMakeLists.txt
```

打开 `CMakeLists.txt`，会看到 `<<<<<<<`、`=======`、`>>>>>>>` 标记。**规则很简单：两边新增的源文件都要保留**，删掉标记行即可：

```cmake
list(APPEND GAME_SOURCE
     Classes/AppDelegate.cpp
     Classes/battle/Battle.cpp          # 你加的
     Classes/model/Relic.cpp            # 队友加的
     )
```

然后：

```powershell
git add CMakeLists.txt
git rebase --continue
git push --force-with-lease      # rebase 改写了历史，只能强推自己的分支
```

三条铁律：**永远不要强推 `main`**；只强推自己那条 `feat/` 分支；拿不准就把冲突文件发给对方一起看。

### 9.8 提交信息规范

```
类型(范围): 一句话说明
```

类型用 `feat` / `fix` / `docs` / `chore` / `test` / `refactor`，范围写模块名（battle / ui / content / net / data）。

好的例子：`feat(ui): 手牌扇形布局与拖拽出牌`、`fix(battle): 修复抽牌堆为空时崩溃`、`docs: 补充遗物结算顺序`。  
不好的例子：`update`、`改了一下`、`111`。

### 9.9 怎么保证"每人都有提交记录"

作业要求"保留每位成员的提交记录，作为核查个人贡献的依据"，所以：

- 每人在自己的电脑、用自己的 GitHub 账号提交，不代提交；
- 合并用 Merge commit，不用 Squash；
- 每周组长检查一次：

```powershell
git shortlog -sn --all
```

也能在 GitHub 仓库 **Insights → Contributors** 看到比例。如果某人某周记录很少，要及时调整任务，别等到期末。

### 9.10 常见坑

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| push 被拒（rejected） | 远程有你没有的提交 | 先 `git pull --rebase origin main` 再 push |
| 提交了几千个文件 | `.gitignore` 没生效 | `git rm -r --cached cocos2d` 后重新提交 |
| 合并后编译报错 | 新增 `.cpp` 没进 CMake，或没重新生成工程 | 补 CMake，重跑 CMake 生成 VS 工程 |
| `.vcxproj` 天天变动 | CMake 生成的，不该入库 | 已被 `.gitignore` 排除，若已提交则 `git rm --cached` |
| 中文显示成转义 | `core.quotepath` | `git config --global core.quotepath false` |
| 换行符导致整文件改动 | CRLF/LF 混用 | `git config --global core.autocrlf true`，必要时加 `.gitattributes` |
| 误删文件想找回 | 未提交 | `git restore <文件>`；已提交用 `git log` 找到哈希后 `git checkout <哈希> -- <文件>` |

---

## 10. 风险与降级方案

| 风险 | 概率 | 影响 | 应对 |
| --- | --- | --- | --- |
| 联机做不完 | 中 | 丢一项基础功能 | 联机只保最小闭环（房间 + 一场战斗），提前两周开始；实在不行用同机双实例演示并写清限制 |
| 内容量过大（卡/敌人/遗物） | 高 | 联调拖延 | 卡池先做 18 张、敌人先做 2 个，跑通流程后再加量；内容与代码解耦，加卡只改数据 |
| 接口反复改导致返工 | 中 | 多人阻塞 | 第一周冻结 `Battle` / `Entity` 接口；改动走 §7 的变更流程 |
| 合并冲突频繁 | 高 | 浪费时间 | 目录归属 + 小步提交 + 每天 rebase；CMake 只追加 |
| 某人进度落后 | 中 | 集成失败 | 每周日集成，落后就把任务拆小转移；文档里如实写分工 |
| 答辩演示翻车 | 低 | 分数损失 | 准备固定种子 + 固定演示步骤（`Docs/Content.md`），提前彩排两遍 |

验收清单（W5 逐条打勾）：

- [ ] 从源码能编译出可执行程序
- [ ] 主菜单 → 选角色 → 地图 → 战斗 → 奖励 → 首领 → 结算 → 返回菜单
- [ ] 2 个角色都有可见的机制差异
- [ ] 3 件遗物在三个时机各触发一次，且能同场共存
- [ ] 2 普通敌人 + 1 首领，意图显示与实际一致，有敌人会改意图
- [ ] 非法操作有反馈且不消耗资源
- [ ] 战斗日志记录关键事件
- [ ] 两台机器联机跑完一场
- [ ] README 能让新人从零构建
- [ ] 四人提交记录可在 GitHub 查到

---

## 11. 文档与答辩清单

### 11.1 至少 3 项 C++ 特性（作业硬性要求）

下表直接抄进项目文档，按"使用场景 / 为什么用 / 解决什么问题"三栏写即可：

| 特性 | 使用场景 | 为什么用 | 解决什么问题 | 负责人 |
| --- | --- | --- | --- | --- |
| 多态与虚函数 | `Entity`、`Card`、`StatusEffect`、`Relic`、`EnemyIntent` | 用统一接口处理不同子类 | 避免大量 `switch` 与重复代码，新增类型不改旧代码 | A / B |
| STL 容器与迭代器 | `CardPile` 用 `std::vector` 存卡，`CardDatabase` 用 `std::unordered_map` 按 id 查表 | 随机访问、按 key 查找都是现成且高效的 | 手写数组容易越界，查找要遍历 | A / B |
| Lambda 与 `std::function` | 触摸回调、按钮回调、事件订阅 | 把"做什么"作为参数传递 | 不用函数指针/全局变量，回调可直接捕获上下文 | C |
| 运算符重载 | `operator<<` 输出 `CardDef` / `BattleEvent` 到日志；`operator==` 比较卡牌 id | 让自定义类型像内置类型一样使用 | 日志与调试输出集中、可读 | A |
| 模板 | `template<typename T> T clamp(T v, T lo, T hi)` 用于伤害与护甲夹取 | 一份逻辑适配多种数值类型 | 避免为 int/float 各写一遍 | B |
| 异常处理 | 读取 JSON 卡表失败、联机连接断开时抛 `std::runtime_error` | 统一错误出口 | 不至于静默崩溃，能提示并回退 | D |
| 现代 C++（C++11/14） | `enum class`、`auto`、`nullptr`、范围 for、`std::unique_ptr` | 类型安全、表达清晰 | 避免隐式转换与裸指针管理 | 全员 |

挑 3–5 项重点写，每项配一段真实代码（从项目里贴，不要编）。

### 11.2 代码规范（作业第 5.2 条）

采用 Google C++ Style 的命名与格式，项目里已经统一：

- 类名大驼峰 `BattleScene`，函数小驼峰 `tryPlayCard`，成员 `_camelCase`，常量 `kCamelCase`
- 只用 C++ 风格转换：`static_cast` / `const_cast`，禁止 C 风格 `(int)x`
- 能 const 就 const：查询接口一律 `const`，参数能用 `const&` 就用
- 断言用 `CCASSERT`，不要在正常流程里 `assert`
- 复杂规则（伤害顺序、遗物结算顺序）必须有注释，并指向文档章节

### 11.3 文档要覆盖的三件事（作业第 5.3 条）

对象职责（`Architecture.md` §3.2 的类职责表）、关键交互（§5.4 的出牌时序图）、规则状态（§11 数值与 §7.1 结算规则）。答辩时按"类图 → 时序 → 规则表"的顺序讲，逻辑最清楚。

### 11.4 README 必须包含（作业第 5.4 条）

开发环境（Windows 11 / VS 2022 / CMake 版本 / cocos2d-x 4.0）、依赖获取方式（引擎目录如何放置）、构建步骤（CMake 命令或 `scripts/build.ps1`）、启动方式、操作说明（鼠标出牌、结束回合、快捷键）、联机准备步骤（端口、IP、防火墙）。

---

## 12. 附录：命令速查

```powershell
# 每天开工
git switch feat/xxx
git pull --rebase origin main

# 提交
git status
git add <具体文件>
git commit -m "feat(scope): 说明"
git push

# 同步 main 并解决冲突
git fetch origin
git rebase origin/main
# 解决冲突后
git add <冲突文件>
git rebase --continue
git push --force-with-lease

# 查看
git log --oneline --graph --all -20
git shortlog -sn --all
git diff --stat
git stash / git stash pop        # 临时切换分支用
```

