# 休息处 / 宝箱：B 已完成的内容侧改动 & C 接入说明

> 2026-12-25，B（内容）。B 负责的内容函数已写完，C 只需要在界面/进度里调用；A 的引擎不需要再改（升级系统、`RunState::deckCardUpgraded`、遗物 `requiredCharacterId` 校验都已在 `026de92` 中）。

## 一、B 已完成的改动

### 1. `Classes/content/RelicDefinition.h`
- 遗物名称与设计对齐：`milk_locket` → **奶龙吊坠盒**，`letter_opener` → **开信刀**；
- `RelicDefinition` 新增 `bool obtainable = true`：
  - `milk_egg`（初始遗物）、`test_attack_energy`、`test_empty_hand_block` 设为 `false`，不会进入随机池；
  - 专属遗物仍用 `requiredCharacterId` 限制（`milk_locket` 仅 `milk_dragon`）。
- 新增查询函数：
  ```cpp
  // 某件遗物能否出现在该角色的随机池（排除不可获得、角色不匹配、已拥有）
  bool isRelicObtainable(const RelicDefinition& relic,
                         const std::string& characterId,
                         const std::vector<std::string>& ownedRelicIds);

  // 返回当前可随机获得的遗物列表（顺序与 getAllRelics 一致）
  std::vector<const RelicDefinition*> getObtainableRelics(
      const std::string& characterId,
      const std::vector<std::string>& ownedRelicIds);
  ```
  当前结果（自动核对过）：
  - 奶龙、只带 `milk_egg`：`milk_locket`、`letter_opener`、`orichalcum`、`vajra`、`lantern` 共 5 件；
  - 霜龙、只带 `milk_egg`：`letter_opener`、`orichalcum`、`vajra`、`lantern` 共 4 件（无奶龙吊坠盒）；
  - 已拥有的会自动排除。

### 2. `Classes/content/CardDatabase.h/.cpp`
- 新增：
  ```cpp
  bool isCardUpgradable(const battle::Card& card);
  bool isCardUpgradable(const std::string& cardId);
  ```
  有任意升级数据（`upgradedCost >= 0` / `upgradedEffects` 非空 / `upgradedRetain` / `upgradedEthereal` / `losesEtherealOnUpgrade`）即可升级。
- 核对结果：当前 28 张牌里只有 `milk_egg_card` 不可升级（不给它做升级是正常的），其余都可升级。

### 3. `Classes/content/RunRules.h`（新文件，已登记进 `CMakeLists.txt`）
```cpp
int restHealAmount(int maxHealth);      // 最大生命的 30%，向下取整（70 -> 21）
int healthAfterRest(int health, int maxHealth); // 回复后不超过上限
```

### 4. 战斗/引擎侧已具备、C 直接用
- `Battle::start()` 已校验 `requiredCharacterId` 和遗物重复；
- `RunState` 新增 `std::vector<bool> deckCardUpgraded`（与 `deckCardIds` 下标对应），`Battle` 会按它应用升级后的费用/效果/保留/虚无；`writeBackToRun()` 会写回 `run.deckCardUpgraded`；
- `Battle::getRelicIds()` 返回本场遗物，顺序就是 `RunState.relicIds` 顺序（即获得顺序）。

## 二、C 需要做的接入

### 1. `RunProgress` 增加升级标记
`Classes/scene/RunProgress.h` 加：
```cpp
std::vector<bool> upgraded; // 与 deck 同下标
```
- `reset(...)` 时 `upgraded.assign(deck.size(), false)`；
- 进战斗读进度时：`_run.deckCardUpgraded = progress.upgraded;`（并确保大小 = `progress.deck.size()`）；
- 战斗结束写回时：`progress.upgraded = _run.deckCardUpgraded;`（注意 BattleScene 里现在写回 `_run.deckCardIds` 等，要补上 `upgraded`）；
- 战后奖励选牌加入牌组时：`progress.deck.push_back(cardId); progress.upgraded.push_back(false);`（`_run.deckCardIds` 也要同步，已有代码里已有 push）。

### 2. 休息处（火堆）界面
- `SceneRouter` 增加 `gotoRest()` / `gotoTreasure()`（或在 `MapScene` 里直接弹面板），`MapScene::onNodeClicked` 的 `Rest` 分支改为跳休息场景，去掉“待接入”Toast；
- 休息处提供两个二选一按钮：
  - **休息**：
    ```cpp
    RunProgress& p = runProgress();
    p.health = content::healthAfterRest(p.health, p.maxHealth);
    SceneRouter::get().gotoMap();
    ```
  - **锻造**：列出 `p.deck` 中 `content::isCardUpgradable(id)` 且 `!p.upgraded[i]` 的牌，选一张后 `p.upgraded[i] = true;` 然后回地图；没有可升级牌时按钮置灰或提示；
- 一次休息处只能选一个（休息或锻造），操作完回地图；节点已经 `_visited.insert(nodeId)`，不要重复触发。

### 3. 宝箱界面
- 点开宝箱节点时：
  ```cpp
  auto pool = content::getObtainableRelics(progress.characterId, progress.relics);
  if (!pool.empty()) {
      // 用随机数选一个，例如 std::mt19937(std::time(nullptr)) + uniform_int_distribution
      const std::string id = pool[pick]->id;
      progress.relics.push_back(id); // 追加到末尾，保持遗物触发顺序=获得顺序
      // 显示遗物名称/描述：content::findRelic(id)->name / description
  } else {
      // 池子为空时的处理：待 B 确认，暂可提示“没有可获得的遗物”
  }
  ```
- 抽出后加入 `progress.relics`，再回地图；
- 需要在新场景/面板展示 `description`。

### 4. 界面名字同步
- `Classes/ui/BattleHud.cpp` 的 `setRelics()` 里硬编码了旧的 `"milk_locket" -> "奶龙吊坠"`、`"letter_opener" -> "信封刀"`，需要改成用 `content::findRelic(id)->name`（或至少改为“奶龙吊坠盒”“开信刀”，并补上 `vajra` 金刚杵、`lantern` 灯笼的显示）。
- 如果地图/战斗界面其他地方也硬编码了遗物名，一并改掉。

## 三、验收点

- 地图点击休息处节点后能进入休息界面，**休息**回复 `最大生命 30%`（70 血回复 21，不超过上限），回地图后生命显示更新；
- **锻造**选择一张牌后，进入下一场战斗时该牌按升级后的数值/费用生效（可拿“打击→9 伤害”“防御→8 格挡”“平静→1 费”验证）；
- 宝箱：奶龙只能抽到奶龙吊坠盒 + 通用遗物，不会抽到测试遗物/奶蛋；霜龙抽不到奶龙吊坠盒；已拥有的遗物不会重复出现；抽到后遗物栏显示新名字并进入下一场战斗生效；
- 连续抽/升级同一节点不会重复发放奖励。
