# 小啃兽（两只）对 A 的引擎需求

> 2026-12-25，B（内容）。潮湿海螺 `getWetConchDefinition()` 已能用现有引擎表达，无需 A 改动；小啃兽的机制需要引擎补两块能力。

## 一、小啃兽的设计

同一场遭遇里有两只，名字都叫“小啃兽”，用不同 id 区分：第一只 `biter_first`（30 血），第二只 `biter_second`（35 血）。遇敌列表顺序为 `{biter_first, biter_second}`。

### 第一只（30 血）：三回合循环

| 回合 | 意图 | 动作 |
| --- | --- | --- |
| 1 | 啃咬 | 攻击 5 |
| 2 | 鼓舞 | 给**第二只小啃兽** +3 力量（不打玩家、不给自己） |
| 3 | 撕咬 | 攻击 10 |

### 第二只（35 血）：分裂成两个阶段

| 阶段 | 条件 | 意图循环 |
| --- | --- | --- |
| 阶段一 | 第一只小啃兽存活 | **没有意图**（不显示攻击意图），但每个敌方回合获得 11 点格挡 |
| 阶段二 | 第一只小啃兽死亡后 | 立刻/下一轮切换为两回合循环：1. 攻击 5；2. 攻击 3 点 3 次 |

- 第二只如果吃过第一只的 +3 力量，进入阶段二后力量保留，攻击按现有 `computeDamage`（基础伤害 + 力量）自动变高；表中的 5 和 3 是基础伤害。
- 第一只的“鼓舞”只针对第二只，不是自己，也不是全体；第二只已经死亡时该回合空过。

## 二、现有引擎缺的能力

目前 `EnemyAction` 的 `ApplyStatus` 只能打玩家或自己：

```cpp
applyStatus(action.targetPlayer ? player_ : enemy, action.status, amount);
```

同时 `EntityDefinition` 只有“自身血量到 50% 时切 `phaseTwoPattern`”的切换方式，没有“盟友死亡后切换意图”的条件；`EnemyIntentSpec` 也要求动作非空，界面层无法区分“没有意图”和“普通行动”。

### 需要 A 补充的最小接口

1. **给友方敌人上状态（定向到另一个敌人）**
   建议在 `EnemyAction` 上增加目标字段（具体命名由 A 定），例如：

   ```cpp
   enum class EnemyActionTarget { Self, Player, Ally };
   // 或者保留 targetPlayer，再增加：
   std::string targetEnemyId;   // 非空时对 id 匹配的存活敌人（排除自己）
   ```

   - `ApplyStatus` 使用该目标：在 `enemies_` 中按 `targetEnemyId` 找存活的敌人，找到则对其 `applyStatus`；找不到（已死亡）则跳过该动作。
   - `validEnemyDefinition` 校验 `targetEnemyId` 允许为空或合法字符串即可。
   - 第一只小啃兽的“鼓舞”数据：`status = Strength`、`amount = 3`、`targetEnemyId = "biter_second"`。

2. **条件意图循环：盟友死亡后切换**
   第二只需要“第一只存活时走被动循环，第一只死亡后走攻击循环”。建议给 `EntityDefinition` 增加一个不依赖自身血量的切换条件，例如：

   ```cpp
   // 非空时：该 id 的敌人死亡后，切换到 phaseTwoPattern（或单独字段），循环从头开始
   std::string switchPatternWhenEnemyDead;
   ```

   或者 A 设计的等价枚举条件（`AllyAlive` / `AllyDead` + 目标 id）。要求：
   - 玩家回合内第一只被击杀后，立即重新规划第二只的意图为攻击循环第 1 项“攻击 5”，不需要等到敌方回合结束；
   - 切换只发生一次，之后第二只永久使用攻击循环；
   - 不影响现有的 `phaseTwoHealthPercent` 逻辑（两者可共存，或至少大史莱姆逻辑不变）。
   - 第二只的 `pattern` = 被动循环（一个隐藏意图，动作 `Block 11`），`phaseTwoPattern`（或新字段的切换后循环）= `{攻击5, 攻击3点3次}`。

3. **“没有意图”的隐藏意图**
   第二只在小啃兽阶段一仍需每回合执行 `Block 11`，但界面不显示意图。建议 `EnemyIntentSpec` 增加：

   ```cpp
   bool hidden = false;   // true 时引擎照常执行 actions，界面不显示意图
   ```

   或者 A 兼容空名字/专用名字。要求：
   - `validEnemyDefinition` 仍允许隐藏意图里的 `Block` 动作（`actions` 非空即可）；
   - `getEnemyIntents()` 仍能拿到它（C 的界面需要根据 `hidden` 不画意图）；
   - 小啃兽阶段一的意图数据：`hidden = true`，动作 `Block 11`。

## 三、待确认的口径（B 先按默认写）

1. **第一只死亡后的时机**：默认“玩家回合内第一只死亡 → 第二只显示的意图立刻切换为攻击 5 → 紧接着的敌方回合就打 5”。如果你希望“死后的下一个整轮才开始攻击”（即中间多等一个敌方回合空过），告诉 B 调整。
2. **11 点护甲的覆盖范围**：第二只在每个敌方回合执行一次 `Block 11`。现有引擎在敌方回合开始先清零所有敌人格挡、再按意图行动，所以玩家回合看到它有 11 点格挡，符合“每回合获得 11 点护甲”。
3. **+3 力量的叠加**：第一只每轮第 2 回合都会给第二只 +3 力量，可以叠加；只要第一只还活着且第二只还在就一直加。第二只死亡后第一只的“鼓舞”空过。
4. **两只的名字**：都显示“小啃兽”，id 分别是 `biter_first`、`biter_second`；如果之后要加其他同名敌人，B 再改 id。

## 四、给 A 的一句话

> 小啃兽需要三个小扩展：① `EnemyAction` 的 `ApplyStatus` 能指定目标为另一只友方敌人（按 id，如 `biter_second`）；② `EntityDefinition` 支持“指定 id 的盟友死亡后切换到攻击循环”，并在玩家回合内该盟友死亡后立刻刷新意图；③ `EnemyIntentSpec` 支持 `hidden`（引擎照常执行 `Block 11`，界面不显示意图）。其余（潮湿海螺、第一只的 5/10 攻击、第二只的 5/3×3 攻击）现有引擎都支持。
