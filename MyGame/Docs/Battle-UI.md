# 战斗界面与角色/卡牌设计（C 部分）

> **v0.2 更新：新素材与打击特效**
> - 卡面改为预渲染：使用用户提供的暗金卡框，叠加卡图、费用章、行楷牌名、楷体描述；
>   生成在 `Resources/art/cards/full/<id>.png`，`CardView` 只负责悬停/选中/可打出状态。
> - 角色：奶龙用用户最新提供的黄色动作姿态图（原比例、不加冠）；霜龙用蓝色蛇龙素材（水平翻转，面向右）。
> - 敌人：骨蜈蚣（面向左）、翼狼（面向左），首场战斗使用它们。
> - 背景：`scenes/dalle2` 裁 16:9、压暗、雾气，写入 `art/battle/bg_battle.jpg`。
> - 打击特效：新增 `ui/BattleFx`，提供斩击、火花、命中闪光、伤害/护甲数字、护盾波、
>   姿态环、屏幕闪；`EntityView` 受击闪红 + 抖动，敌人攻击前冲。

## 一、接入了队友的哪些东西

| 来源 | 内容 | C 的用法 |
| --- | --- | --- |
| A `Classes/battle` | `Battle` 门面、`Card`/`EffectSpec`、`CardPile`、`TurnState`、`BattleObserver`、`RunState` | 战斗场景只调用 `start` / `playCardFromHand` / `endPlayerTurn` / `runEnemyTurn` / 查询接口，不改规则 |
| B `Classes/content` | `CardDatabase`（13 张牌）、`CharacterDefinition`（奶龙）、`EntityDatabase` | 卡面、牌组、角色数据；缺的敌人配置暂由 C 的 `CharacterPresets.h` 补 |
| 共用 | `EntityDefinition`（id/name/maxHealth） | 敌人配置与战斗初始化 |

## 二、角色设计（2 个）

| 角色 | 生命 | 初始牌组 | 机制 |
| --- | --- | --- | --- |
| 奶龙 | 70 | 5 打击 / 5 防御 / 平静 / 愤怒 | 平静姿态下退出返 2 能量；愤怒姿态双方伤害 ×2 |
| 霜龙 | 64 | 4 打击 / 3 防御 / 奶龙连击 / 惊鸿一瞥 / 五体投地 / 渐强 | 用连击与护甲打消耗，靠渐强切入愤怒 |

- 立绘改用用户提供的素材（黄色奶龙、蓝色蛇龙），保持原始比例；选角界面展示立绘、生命、机制说明和初始牌组摘要。

## 三、卡牌设计（13 张）

卡面结构：费用圆、插画（slaytheweb `public/images/cards` 公有领域/开源素材）、名称、自动生成的描述、类型色带；悬停放大 1.10 并上浮，选中金边。

| id | 名称 | 费用 | 效果 | 插画 |
| --- | --- | --- | --- | --- |
| strike | 打击 | 1 | 造成 6 伤害 | 4.jpg |
| defend | 防御 | 1 | 获得 5 护甲 | t.jpg |
| calm | 平静 | 2 | 8 护甲 + 进入平静 | mask-of-the-faceless.png |
| wrath | 愤怒 | 2 | 9 伤害 + 进入愤怒 | henry-stares-back.jpg |
| milk_egg_card | 奶蛋 | 0 | 获得 1 能量 | poured-millions-of-bubbles.jpg |
| milk_combo | 奶龙连击 | 1 | 3 伤害 ×3 | ritual-rain.png |
| milk_laugh | 奶龙大笑 | 1 | 平静时退出并抽 3 | serpentine-dancer.jpg |
| milk_gloom | 奶龙忧郁 | 2 | 获得 12 护甲 | soul-drain.png |
| glance | 惊鸿一瞥 | 1 | 全体 10 伤害（每敌一次） | h-sperling-horrified.jpg |
| meditate | 沉思 | 1 | 进入平静（消耗） | codices.jpg |
| prostration | 五体投地 | 1 | 5 伤害 + 5 护甲；敌攻时虚弱，否则易伤 | bare-feet-of-god.jpg |
| crescendo | 渐强 | 1 | 进入愤怒（消耗） | a-line-of-composed-type.jpg |
| prayer | 祈祷 | 1 | 全体 1 易伤 + 1 虚弱 | angel-messenger.jpg |

描述由 `ui/CardText` 从 `EffectSpec` 自动生成，B 以后在 `Card::description` 填了会优先使用。

## 四、战斗场景

- 布局：左玩家、右 1–2 名敌人、底部扇形手牌、左下能量球、右下结束回合、右侧可收起战斗日志。
- 敌人：深渊潜水者（32 血，攻 7）、海妖（38 血，攻 6），来自 slaythespireweb 怪物 sprite sheet 的裁剪。
- 意图：每回合开始显示“攻击 N / 蓄力”，由 `Battle::setEnemyIntent` 设置；每 3 回合休息一次。
- 操作：点牌选中（需要目标的牌）→ 点敌人打出；无目标牌直接打出；空点取消；能量不足/非我方回合有 Toast 提示。
- 回合：结束回合 → 敌人前冲/玩家受击动画 → `runEnemyTurn` → 刷新意图与手牌。
- 结算：胜利/失败遮罩，提供返回地图、返回主菜单、失败重试。
- 日志：记录战斗开始、出牌、结束回合、敌人总伤害、回合数、胜负。

## 五、素材与许可

- 卡牌插画、怪物素材来自开源项目 Slay the Web 的 `public/images`（该项目采用 MIT/CC 授权，具体逐图来源见其仓库）。
- 角色立绘、战斗背景、UI 图标由 `tools/gen_battle_art.py` 生成。
- 若正式发布，需在 README 中逐项标注第三方素材来源与许可。

## 六、已知限制（后续接 A/B）

- 中毒目前只显示层数，A 的 `runEnemyTurn` 会清零，尚未实现毒伤结算。
- 敌人只有“攻击 / 蓄力”两种意图，没有护甲与多段攻击数据。
- 遗物只显示“奶蛋”，未做触发动画。
- 战后奖励、地图节点与战斗的 RunState 串联尚未接入。

## 七、v0.3：接入舍友最新内容（2026-12-24）

- **卡面**：新增 15 张第二批/蓝金卡的插画和完整卡面，`art/cards/full/` 共 28 张；新卡面包含神格、真言、虚无、能力等新词条。
- **跨战斗进度**：新增 `scene/RunProgress.h`。选角开始新一局时初始化；战斗读取同一牌组/生命/遗物，胜利后写回，下一场战斗继续使用。
- **战后奖励**：胜利后显示三张奖励牌（排除初始牌与奶蛋），点击加入牌组；跳过则不加入。地图底部生命、金币、牌组数量读取 RunProgress。
- **敌人**：第一场战斗改为 B 新增的「负塔战象」+「大史莱姆」，使用 B 的意图循环；大史莱姆分裂后战斗界面会按新的敌人列表重建血条/意图。
- **意图显示**：战斗界面改为读取 `Battle::getEnemyIntents()` 的名称与动作，显示「重击 7」「黏液连击 9」「蓄力」等；多段攻击会累加显示总伤害。
- **新机制显示**：HUD/角色状态支持神格（伤害 ×3）、真言当前/累计层数、持续能力（真龙形态/虔信）、下回合死亡提示。
- **减费牌**：手牌按 `CardPile::getHandCostDelta` 显示实际费用（时之沙等）。
- **新敌人素材**：`brute.png`（负塔战象）、`big_slime.png` / `small_slime.png`（由素材库怪物调色生成）。
- 仍待完成：B 文档中尚未写入 CardDatabase 的 5 张蓝卡、休息/宝箱/牌组查看正式界面、联机场景的 C 侧验收。

## 八、v0.4：休息处 / 宝箱 / 牌组 / 升级与地图进度（2026-12-26）

- 接入 content-b 最新接口：`content/RunRules.h`（休息回复 30%）、`content::isCardUpgradable`、`content::getObtainableRelics`、`isRelicObtainable`；遗物名称改为 `content::findRelic()` 统一读取（奶龙吊坠盒、开信刀、金刚杵、灯笼等）。
- **RunProgress**：增加 `upgraded`（与牌组同下标）、`mapVisited` / `mapCurrent` / `battlesFought`；选角开局清空，战斗开始/结束读写升级标记。
- **地图进度**：返回地图时恢复已走节点和当前位置，不会每次重置；地图底部生命、金币、牌组数量实时读取进度。
- **休息处**（`RestScene`）：休息回复最大生命 30%；锻造分页列出可升级牌，选一张后永久升级（本局）；操作后回地图。
- **宝箱**（`TreasureScene`）：从当前角色可获得的遗物池随机抽一件（排除初始/测试/已拥有/角色不匹配），显示名称和描述后收下并回地图。
- **牌组查看**（`DeckScene`）：地图/主菜单牌组按钮进入，分页显示当前牌组，升级牌带“已升级”标记。
- **遭遇轮换**：第 1/2/3 场依次为 深渊潜水者+大史莱姆、潮湿海螺+深渊潜水者、大史莱姆+潮湿海螺，循环；潮湿海螺使用素材库 `crab.png`。
- **奶蛋**：沿用 main 最新规则，打出后消耗；卡面已补“消耗”标记。
- 仍待完成：B 文档里需要 A 引擎支持的另外 5 张蓝卡、宿傩角色、故障机器人/小啃兽等尚未落地内容，以及联机场景 C 侧最终验收。
