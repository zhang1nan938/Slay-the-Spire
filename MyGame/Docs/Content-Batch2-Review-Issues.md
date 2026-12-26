# 第二批卡牌 / 大史莱姆分裂 实现核对问题清单（给 A）

> 2026-12-25，B（内容）。核对范围：`origin/main` 的 `a19cbf9`、`4f7610e` 以及 `origin/feat/ui-next` 的 `7e855b3`。
> 只记录 B（内容）核对时发现的问题，不包含对 A 引擎内部设计的评价。

## 一、已核对可用的部分

- 神格 `StanceKind::Divinity`：进入 +3 能量；神格内玩家伤害 ×3；回合结束自动退出；从平静进入时会先退出平静并 +2 能量。
- 真言：`gainMantra()` 每满 10 层消耗 10 层进入神格；`getTotalMantraGained()` 可查累计获得量。
- 新效果：`GainMantra`、`DamageThenBlockEqual`、`DamageWithMantra`、`ExtraTurn`、`QueueDeath`、`AddPower` 均已有对应结算分支。
- 新条件：`InStanceWrath`、`NotInStanceWrath` 已可用。
- 虚无：回合结束时仍在手牌的 `ethereal` 牌进入消耗堆。
- 三件遗物：`milk_locket`、`letter_opener`、`orichalcum` 已加入 `RelicDefinition.h`，`requiredCharacterId`、`resetCounterAtPlayerTurnStart`、`requireZeroBlock`、`DamageAll`、`EnterStance` 均有处理。
- 大史莱姆分裂：`EnemyActionKind::Split`、`splitCount`、`spawnEnemyId`、`splitEnemy()` 已实现。
  - 注：`4f7610e` 里 `EntityDatabase.h` 的 `getBigSlimeDefinition()` 把 `phaseTwoHealthPercent` / `phaseTwoPattern` 写在了 `return enemy;` 之后（死代码），导致大史莱姆永远不会触发分裂。这个已经由 B 在内容分支修好（把 return 移到设置之后），合并后生效。

## 二、需要 A 处理的问题

### P0：功能未生效 / 与设计不一致

**1. 升级系统仍未执行（影响第二批几乎所有升级效果）**
`Battle.h` 中没有读取 `upgradedEffects`、`upgradedCost`、`upgradedRetain`、`upgradedEthereal`，仍只使用 `card.effects` 和 `card.cost`。目前所有“升级后”的数值/费用都不会生效，例如：

| 卡牌 | 升级效果（设计） | 当前状态 |
| --- | --- | --- |
| 化智为空 | 抽 2 → 抽 3 | 未生效 |
| 义愤填膺 | 易伤 3 → 5 | 未生效 |
| 敬拜 | 获得保留 | 未生效 |
| 回环踢 | 15 → 20 伤害 | 未生效 |
| 当头棒喝 | 9 → 12 伤害 | 未生效 |
| 时之沙 | 20 → 26 伤害 | 未生效 |
| 渎神 | 获得保留 | 未生效 |
| 诸神之黄昏 | 5×5 → 6×6 | 未生效 |
| 潦草急就 | 费用 1 → 0 | 未生效 |
| 腾跃 | 费用 3 → 2 | 未生效 |
| 真龙形态 | 去掉虚无 | 未生效（且见问题 4） |
| 虔信 | 每回合真言 2 → 3 | 未生效 |
| 光辉 | 12 → 16 伤害 | 未生效 |
| 勤学精进 | 10 → 15 伤害 | 未生效 |

需要 A 决定升级状态的表示方式（例如 `RunState` 中记录已升级的牌实例，或每张牌带 `upgraded` 标记），并让 `Battle` 在出牌、计算费用、回合末保留/虚无判定时统一使用升级后的值。

**2. 勤学精进缺少“斩杀后升级牌组中一张牌”的效果**
`makeLessonLearned()` 目前只有伤害效果，没有斩杀检测，也没有修改牌组/升级接口。需要：
- 出牌结算后判断目标敌人是否被这张牌击杀；
- 击杀后从玩家牌组（本局永久）中随机升级一张未升级的牌；需要 A 提供对应的 `RunState` / `Battle` 接口或回调；
- 该效果受问题 1 的升级系统支持。

**3. 时之沙的“被保留一次费用 -1”未接入**
`CardPile.h` 已增加 `handCostDelta_`、`getHandCostDelta()`、`reduceHandCost()`，但 `Battle.h` 中没有任何地方调用 `reduceHandCost()`，手牌费用修正始终为 0。
需要 A 在玩家回合结束、保留牌留在手牌的时机，对每张因 `retain` 留在手牌的“时之沙”实例调用 `reduceHandCost()`（每次 -1，最低到 0），并确保 `playCardFromHand` 使用实际费用校验和扣费。

**4. 真龙形态的回合开始效果实现与设计不符**
你的设计：打出后的下一个回合开始获得 1 能量，之后每回合递增 1（1、2、3…）；`triggerPlayerTurnStartPowers()` 现在对 `dragon_form` 的实现是：
```cpp
if (powerId == "dragon_form") {
    applyStatus(player_, StatusKind::Strength, 1);
}
```
即“每回合 +1 力量”，既不是能量，也没有递增。请 A 确认并按设计改为能量递增（多张真龙形态是否各自独立计数按之前文档默认：各自独立）。

**5. 真龙形态升级数据方向需要确认**
`makeDragonForm()` 中基础牌 `ethereal = true`，同时写了 `card.upgradedEthereal = true`。按你的设计，升级后应“失去虚无”。如果 `upgradedEthereal` 表示升级后的值，这里应该让升级后为 `false`（或由升级系统明确语义）。请 A 确认字段语义并修正。

**6. 虔信升级值未接入**
`triggerPlayerTurnStartPowers()` 中 `devotion` 写死 `gainMantra(2)`，`makeDevotion()` 的升级效果 `amount = 3` 没有被读取。接入升级系统后需要按实际牌面（2 或 3）每回合给真言。

### P1：需要确认/测试的点

**7. 腾跃额外回合的回合开始效果**
当前额外回合会 `++turn_.round`、回 3 能量、抽 5 张、触发 `triggerPlayerTurnStartPowers()`，符合之前文档口径；请确认：
- 额外回合不会增加真龙形态的递增计数 / 虔信的真言是否正确按“每回合开始”触发；
- 额外回合的保留牌与手牌清理是否符合预期。

**8. 大史莱姆分裂的细节验收**
代码上 `splitEnemy()` 复制了 `Combatant`（继承力量、虚弱、易伤等，格挡清零）并将 `maxHealth` 设为分裂时当前生命，新敌人本回合不行动，符合之前口径。需要实际跑一局确认：
- 玩家回合内把大史莱姆打到 ≤30 后，意图是否立即变成“分裂”；
- 敌方回合分裂后，两只小史莱姆的意图是否都从第 1 回合（攻击 5）开始；
- 若大史莱姆在分裂前被打死，不产生小史莱姆；
- 分裂后旧的状态（如易伤剩余层数）是否复制并在随后正常衰减。
另外 `validEnemyDefinition()` 里把 `splitCount == 2 && spawnEnemyId == small_slime` 写死了，未来若增加其他会分裂/召唤的敌人需要放开这个限制。

**9. 遗留小问题：遗物名称**
`RelicDefinition.h` 中名字是“奶龙吊坠”“信封刀”，B 的设计稿是“奶龙吊坠盒”“开信刀”。如果只是显示名可以统一一下（B 可以在内容侧改，A 确认是否由 B 直接改）。

## 三、给 C 的备注（不在 A 处理范围）

- `BattleScene.cpp` 的 `enemyDefinitionFor()` 把 `brute` 的显示名覆盖成了“负塔战象”，而 `EntityDatabase.h` 里 `getBruteDefinition()` 目前仍是占位名“普通小怪”。需要 B 最终定名后统一，避免两处不一致。
- C 的 `feat/ui-next` 已基于 `4f7610e` 接入第二批卡牌、奖励界面、新敌人立绘和意图显示，功能上配合本清单即可。

## 四、一句话总结给 A

> 第二批卡牌的大部分新机制（神格、真言、虚无、额外回合、渎神、能力牌、三件遗物、大史莱姆分裂）已实现；主要缺口是：**升级系统还没执行（影响 14 张牌的升级效果 + 勤学精进的斩杀升级）、时之沙保留减费没接、真龙形态被实现成每回合 +1 力量而不是递增能量、虔信写死 2 层真言、真龙形态升级后虚无字段方向待确认**。大史莱姆 `phaseTwo` 死代码已由 B 修复。
