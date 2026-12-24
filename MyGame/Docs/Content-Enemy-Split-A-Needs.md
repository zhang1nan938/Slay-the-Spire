# 大史莱姆「分裂」机制对 A 的引擎需求

> 2026-12-23，B（内容）。配合同批次的 `content/EntityDatabase.h`（`getBruteDefinition`、`getBigSlimeDefinition`、`getSmallSlimeDefinition`）。

## 1. 已经能用现有引擎表达的部分（不需要 A 改动）

- **普通小怪（占位 id `brute`，待命名）**：45 血，三回合循环。
  - 第 1 回合：攻击 7。
  - 第 2 回合：攻击 2 点 4 次。
  - 第 3 回合：不攻击，获得 2 点力量（`ApplyStatus`，`StatusKind::Strength`，`targetPlayer = false`），获得 11 点格挡（`Block`）。
- **大史莱姆基础循环**：60 血，两回合循环。
  - 第 1 回合：攻击 6。
  - 第 2 回合：攻击 3 点 3 次，然后获得 2 点力量（`targetPlayer = false`）。
- **小史莱姆**：两回合循环，第 1 回合攻击 5，第 2 回合攻击 2 点 3 次；不获得力量。
  - 力量通过现有 `computeDamage`（基础伤害 + 攻击者力量）自动生效，不需要额外接口。

## 2. 缺少的能力：分裂（`Split`）

大史莱姆的特殊机制：

1. 生命降到一半以下时，**意图立刻从原来的循环切换为「分裂」**（在玩家回合内受到伤害后就要显示，不再攻击）。
2. 下一个敌方回合执行「分裂」：大史莱姆消失，变成两只小史莱姆。
3. 两只小史莱姆的生命 = 分裂时大史莱姆的**当前生命**。
4. 继承大史莱姆身上的力量（正面 buff）和玩家施加的负面状态（虚弱、易伤等）。
5. 两只小史莱姆的意图循环都从第 1 回合开始：打 5 → 打 2×3 → 打 5 …

现有代码做不到的原因：

- `EnemyActionKind` 只有 `Attack / Block / ApplyStatus`，没有“分裂/召唤/移除敌人”的动作。
- `Battle` 的 `enemies_`、`enemyDefinitions_`、`enemyPatternPositions_`、`enemyPhaseTwo_`、`currentEnemyIntents_` 都在 `start()` 时按敌人数固定长度，战斗中不能增加、替换或删除敌人。
- `phaseTwo` 目前只能切换意图循环，不能改敌人数。
- `getEnemyDefinition()` 固定返回下标 0，多敌人/分裂后索引会变化，界面和 `net::CoopBattle` 也需要知道敌人列表变了。

### 需要 A 补充的最小接口

1. **新增动作类型**，例如：

   ```cpp
   enum class EnemyActionKind {
       Attack,
       Block,
       ApplyStatus,
       Split
   };
   ```

   `EnemyAction` 增加分裂参数（命名由 A 定），例如：

   ```cpp
   int splitCount = 0;          // 分裂成几只，默认 2
   std::string spawnEnemyId;    // 小史莱姆的 id，如 "small_slime"
   ```

   并需要一种按 id 取敌人定义的入口（目前 `content/EntityDatabase.h` 只有几个 getter，没有 `findEnemy`；可以由 A 定接口，B 来补 `content::findEnemyDefinition(id)`，或让 `EntityDefinition` 内嵌分裂后的定义）。

2. **动态敌人列表**：支持在敌方回合把某个敌人替换成 N 个新敌人：
   - 大史莱姆被移除/置为已死，在原位置附近插入两只小史莱姆；
   - 新敌人 `health = 大史莱姆执行分裂时的当前 health`（不是定义里的 `maxHealth`）；
   - 继承：`strength`、`weak`、`vulnerable`（如有 `dexterity`、`poison` 也一并复制）；
   - `enemyPatternPositions_` 从 0 开始，`enemyPhaseTwo_ = false`，立即生成它们的第 1 个意图（打 5）；
   - 分裂出的新敌人**不在同一个敌方回合行动**（本回合只发生分裂，玩家下一个回合看到它们的第一意图，之后才按循环出手）；
   - 若大史莱姆在分裂执行前已经被打死（包括血量降到一半后又被打死），不发生分裂。
3. **意图即时刷新**：大史莱姆血量在玩家回合内降到阈值以下时，`refreshEnemyPhases()` 应立刻把意图换成「分裂」。现有 `playCardFromHand()` 在每次出牌结算后调用 `refreshEnemyPhases()`，只要 `phaseTwoPattern` 的第 1 项是分裂意图即可沿用；需要确认在 `isFinished()` 判断之前不会对已死敌人触发。
4. **相关的只读接口/事件**：`getEnemies()`、`getEnemyIntents()`、`getEnemyDefinitions()`（或等价接口）在数量变化后保持一致；`BattleObserver` 增加敌人列表变化通知，方便 C 重建敌人 UI、D 的 `CoopBattle` 同步。
5. **校验**：`validEnemyDefinition()` 接受 `Split` 动作，并检查 `splitCount`、`spawnEnemyId` 合法（引用的敌人 id 存在）。

## 3. 待确认的口径（B 已按默认值写入，A 可按此实现）

1. **阈值**：「降到一半以下」默认按 `phaseTwoHealthPercent = 50` 处理，即生命 ≤ 30（60 的一半）时触发，**30 也算触发**。若要严格小于 30，B 再改数据。
2. **触发时机**：玩家回合内任意一次伤害结算后，只要大史莱姆仍存活且生命 ≤ 30，意图立刻变成「分裂」，当回合不再攻击；之后若被击杀则直接死亡、不分裂。
3. **分裂回合**：敌方回合执行分裂，大史莱姆不进行其他动作；新生成的小史莱姆本回合不行动。
4. **生命继承**：按“执行分裂时”大史莱姆的当前生命，不是跨阈值那一刻的生命。
5. **继承状态**：力量、虚弱、易伤（以及其他正面/负面状态）原样复制；层数不额外增减。
6. **两只小史莱姆**：各自独立，意图都从第 1 回合（打 5）开始，且以后不会再获得力量。
7. **小史莱姆定义**：`getSmallSlimeDefinition()` 的 `maxHealth = 30` 只是定义默认值，实际生成时以继承的生命为准。

## 4. 其他说明

- 普通小怪的 `id = "brute"`、`name = "普通小怪"` 为占位，等 B 定名称后再改。
- 大史莱姆的 `phaseTwoHealthPercent` / `phaseTwoPattern` 在 A 实现 `Split` 之前暂时不填，避免触发后变成空动作或错误循环。
