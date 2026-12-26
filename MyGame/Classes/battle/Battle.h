#pragma once

#include "CardEffect.h"
#include "CardPile.h"
#include "TurnState.h"
#include "EntityDefinition.h"
#include "BattleObserver.h"
#include "RunState.h"
#include "content/EntityDatabase.h"
#include "content/CardDatabase.h"
#include "content/RelicDefinition.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace net {
class CoopBattle;
}

namespace battle {

enum class BattleResult {
    None,
    PlayerWon,
    PlayerLost
};

class Battle {
public:
    Battle() = default;

    Battle(const Battle&) = delete;
    Battle& operator=(const Battle&) = delete;

    void setObserver(BattleObserver* observer)
    {
        observer_ = observer;
    }

    bool start(
        const RunState& run,
        const std::vector<EntityDefinition>& enemyDefinitions,
        unsigned int seed)
    {
        if (resolving_) return false;

        if (run.maxHealth <= 0 ||
            run.playerHealth <= 0 ||
            run.playerHealth > run.maxHealth ||
            enemyDefinitions.empty()) {
            return false;
        }

        for (const auto& definition : enemyDefinitions) {
            if (!validEnemyDefinition(definition)) {
                return false;
            }
        }

        if (run.deckCardUpgraded.size() > run.deckCardIds.size()) return false;

        for (const auto& id : run.deckCardIds) {
            const Card* card = content::findCard(id);

            if (!card || !validCard(*card)) {
                return false;
            }
        }

        // 按 ID 查遗物定义，不再只允许 milk_egg。
        // 同一遗物本场只允许携带一件。
        std::set<std::string> uniqueRelics;

        for (const auto& id : run.relicIds) {
            const auto* relic = content::findRelic(id);

            if (!relic ||
                relic->everyN <= 0 ||
                !uniqueRelics.insert(id).second) {
                return false;
            }

            if (!relic->requiredCharacterId.empty() &&
                relic->requiredCharacterId != run.characterId) {
                return false;
            }

            for (const auto& effect : relic->effects) {
                if (effect.amount < 0 || effect.amount > 1000) {
                    return false;
                }

                if (effect.kind ==
                    content::RelicEffectKind::AddCardToHand) {
                    const Card* generated =
                        content::findCard(effect.cardId);

                    if (!generated || !validCard(*generated)) {
                        return false;
                    }
                }
            }
        }

        // 所有检查通过后才重新初始化战斗。
        resolving_ = true;

        playerDefinition_.id = run.characterId;
        playerDefinition_.name = run.characterId;
        playerDefinition_.maxHealth = run.maxHealth;

        enemyDefinitions_ = enemyDefinitions;
        player_ = Combatant(run.playerHealth);

        enemies_.clear();

        for (const auto& definition : enemyDefinitions_) {
            enemies_.emplace_back(definition.maxHealth);
        }

        enemyPatternPositions_.assign(enemies_.size(), 0);
        enemyPhaseTwo_.assign(enemies_.size(), false);
        currentEnemyIntents_.assign(enemies_.size(), EnemyIntentSpec{});
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            planEnemyIntent(i, false);
        }
        turn_ = TurnState{};
        turn_.round = 1;
        turn_.energy = 3;
        turn_.phase = BattlePhase::PlayerTurn;

        stance_ = StanceKind::None;
        mantra_ = 0;
        totalMantraGained_ = 0;
        pendingDeath_ = false;
        extraTurnRequested_ = false;
        powers_.clear();
        powerValues_.clear();
        result_ = BattleResult::None;

        relicIds_ = run.relicIds;

        // 每件遗物独立计数，新战斗清零。
        relicCounters_.assign(relicIds_.size(), 0);

        random_.seed(seed);

        permanentDeckIds_ = run.deckCardIds;
        deckUpgraded_ = run.deckCardUpgraded;
        deckUpgraded_.resize(permanentDeckIds_.size(), false);
        pile_.initialize(run.deckCardIds, seed);
        pile_.draw(5, 10);

        // 初始抽牌完成后，触发战斗开始遗物。
        triggerRelics(content::RelicTrigger::BattleStart);

        notify(BattleEvent::BattleStarted);
        publishState();

        resolving_ = false;
        return true;
    }

    // 保留原来的双参数启动入口。
    bool start(
        const EntityDefinition& playerDef,
        const EntityDefinition& enemyDef)
    {
        RunState run;
        run.characterId = playerDef.id;
        run.maxHealth = playerDef.maxHealth;
        run.playerHealth = playerDef.maxHealth;

        run.deckCardIds = {
            "strike", "strike", "strike", "strike", "strike",
            "defend", "defend", "defend", "defend", "defend"
        };

        const bool ok = start(run, {enemyDef}, 1u);

        if (ok) {
            playerDefinition_ = playerDef;
        }

        return ok;
    }

    const Combatant& getPlayer() const
    {
        return player_;
    }

    const std::vector<Combatant>& getEnemies() const
    {
        return enemies_;
    }

    const TurnState& getTurnState() const
    {
        return turn_;
    }

    const CardPile& getCardPile() const
    {
        return pile_;
    }

    StanceKind getStance() const
    {
        return stance_;
    }

    int getMantra() const { return mantra_; }
    int getTotalMantraGained() const { return totalMantraGained_; }
    bool isPendingDeath() const { return pendingDeath_; }

    const std::vector<std::string>& getPowers() const
    {
        return powers_;
    }

    void gainMantra(int amount)
    {
        if (amount <= 0) return;
        mantra_ += amount;
        totalMantraGained_ += amount;
        while (mantra_ >= 10) {
            mantra_ -= 10;
            enterStance(StanceKind::Divinity);
        }
    }

    BattleResult getResult() const
    {
        return result_;
    }

    bool isFinished() const
    {
        return turn_.phase == BattlePhase::Finished;
    }

    const EntityDefinition& getPlayerDefinition() const
    {
        return playerDefinition_;
    }

    const EntityDefinition& getEnemyDefinition() const
    {
        return enemyDefinitions_.at(0);
    }

    // 旧日志兼容接口；多敌人界面使用 getEnemies()。
    const Combatant& getEnemy() const
    {
        return enemies_.at(0);
    }

    const std::vector<std::string>& getRelicIds() const
    {
        return relicIds_;
    }

    // 与 getRelicIds() 的位置一一对应。
    // 值表示距上一次触发后，累计了多少次符合条件的事件。
    const std::vector<int>& getRelicCounters() const
    {
        return relicCounters_;
    }

    const std::vector<EntityDefinition>& getEnemyDefinitions() const
    {
        return enemyDefinitions_;
    }

    const std::vector<EnemyIntentSpec>& getEnemyIntents() const
    {
        return currentEnemyIntents_;
    }

    bool setEnemyIntent(std::size_t index, bool attacking, int damage)
    {
        if (isFinished() || resolving_ || index >= enemies_.size() ||
            enemies_[index].health <= 0 || damage < 0 || damage > 100000) {
            return false;
        }
        EnemyIntentSpec intent;
        intent.name = attacking ? "Test attack" : "Wait";
        if (attacking) {
            EnemyAction action;
            action.kind = EnemyActionKind::Attack;
            action.amount = damage;
            intent.actions.push_back(action);
        }
        currentEnemyIntents_[index] = intent;
        syncEnemyIntentFlags(index);
        resolving_ = true;
        notify(BattleEvent::EnemyChanged);
        resolving_ = false;
        return true;
    }
    PlayCardResult playCardFromHand(
        std::size_t handIndex,
        int targetIndex = -1)
    {
        if (turn_.phase != BattlePhase::PlayerTurn ||
            isFinished() ||
            resolving_) {
            return PlayCardResult::InvalidState;
        }

        const auto& hand = pile_.getHand();

        if (handIndex >= hand.size()) {
            return PlayCardResult::InvalidCard;
        }

        const Card* definition =
            content::findCard(hand[handIndex]);

        if (!definition || !validCard(*definition)) {
            return PlayCardResult::InvalidCard;
        }

        const auto instance = pile_.getHandInstance(handIndex);
        const Card card = resolveCard(*definition, instance);
        const auto effects = effectiveEffects(card);

        for (const auto& effect : effects) {
            if (needsSingleTarget(card, effect) &&
                !liveTarget(targetIndex)) {
                return PlayCardResult::InvalidState;
            }
        }

        const int actualCost = (std::max)(0, card.cost + pile_.getHandCostDelta(handIndex));
        if (turn_.energy < actualCost) {
            return PlayCardResult::NotEnoughEnergy;
        }

        // 所有失败检查完成后才扣费、移牌。
        resolving_ = true;
        turn_.energy -= actualCost;
        pile_.removeFromHand(handIndex);

        // 大笑的两个条件效果共用出牌时的姿态。
        const bool startedCalm =
            stance_ == StanceKind::Calm;

        for (const auto& effect : effects) {
            if (player_.health <= 0) break;

            if (!conditionMatches(
                    effect, targetIndex, startedCalm)) {
                continue;
            }

            const int repeats =
                effect.repeat == RepeatMode::Times
                    ? effect.times
                    : effect.repeat == RepeatMode::PerEnemy
                        ? livingEnemyCount()
                        : 1;

            for (int i = 0; i < repeats; ++i) {
                const bool mayUpgrade = card.id == "lesson_learned" &&
                    effect.kind == EffectKind::Damage && liveTarget(targetIndex);
                applyEffect(card, effect, targetIndex);
                if (mayUpgrade && !liveTarget(targetIndex)) {
                    upgradeRandomDeckCard();
                }
            }
        }

        pile_.finishPlayedCard(instance, card.exhaust || card.type == CardType::Power);

        // 卡牌效果、弃牌/消耗处理完成后触发。
        // 失败出牌不会走到这里，也不会增加遗物计数。
        if (player_.health > 0) {
            triggerRelics(
                content::RelicTrigger::CardPlayed,
                &card);
        }

        updateResult();
        if (!isFinished()) refreshEnemyPhases();
        publishState();

        resolving_ = false;
        return PlayCardResult::Success;
    }

    // 旧入口也必须从手牌中找到对应的牌。
    PlayCardResult useCard(const Card& card)
    {
        const auto& hand = pile_.getHand();

        for (std::size_t i = 0; i < hand.size(); ++i) {
            if (hand[i] == card.id) {
                return playCardFromHand(i, 0);
            }
        }

        return PlayCardResult::InvalidCard;
    }

    bool endPlayerTurn()
    {
        if (turn_.phase != BattlePhase::PlayerTurn ||
            resolving_) {
            return false;
        }

        resolving_ = true;

        // 必须在自动弃牌前触发，
        // “手牌为空”才是在检查玩家是否真正打空了手牌。
        triggerRelics(
            content::RelicTrigger::PlayerTurnEnd);

        for (std::size_t i = pile_.getHand().size(); i > 0; --i) {
            const auto index = i - 1;
            const auto* definition = content::findCard(pile_.getHand()[index]);
            if (!definition) {
                pile_.discardFromHand(index);
                continue;
            }

            const auto card = resolveCard(*definition, pile_.getHandInstance(index));
            if (card.ethereal) {
                pile_.exhaustFromHand(index);
            } else if (card.retain) {
                const int currentCost = (std::max)(0,
                    card.cost + pile_.getHandCostDelta(index));
                pile_.reduceHandCost(index,
                    (std::min)(currentCost, card.costReductionOnRetain));
            } else {
                pile_.discardFromHand(index);
            }
        }

        // 神格默认在玩家回合结束时退出；退出姿态本身不再额外给能量。
        if (stance_ == StanceKind::Divinity) {
            stance_ = StanceKind::None;
        }

        // Vault/额外回合：本次结束回合只清理手牌并立即开始新的玩家回合，
        // 不让敌人插入行动。
        if (extraTurnRequested_) {
            extraTurnRequested_ = false;
            ++turn_.round;
            turn_.energy = 3;
            turn_.phase = BattlePhase::PlayerTurn;
            for (std::size_t i = 0; i < relicCounters_.size(); ++i) {
                const auto* relic = content::findRelic(relicIds_[i]);
                if (relic && relic->resetCounterAtPlayerTurnStart) {
                    relicCounters_[i] = 0;
                }
            }
            pile_.draw(5, 10);
            triggerPlayerTurnStartPowers();
            publishState();
            resolving_ = false;
            return true;
        }

        turn_.phase = BattlePhase::EnemyTurn;
        publishState();

        resolving_ = false;
        return true;
    }

    bool runEnemyTurn()
    {
        if (turn_.phase != BattlePhase::EnemyTurn || resolving_) return false;
        resolving_ = true;
        const std::size_t enemyCountAtStart = enemies_.size();
        std::vector<EnemyAction> pendingSplits(enemyCountAtStart);
        std::vector<bool> willSplit(enemyCountAtStart, false);
        player_.poison = 0;
        for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
            const auto& actions = currentEnemyIntents_[i].actions;
            const bool splitting = !actions.empty() &&
                actions.front().kind == EnemyActionKind::Split;
            if (!splitting) enemies_[i].poison = 0;
            enemies_[i].block = 0;
        }

        const int oldPlayerWeak = player_.weak;
        const int oldPlayerVulnerable = player_.vulnerable;
        std::vector<int> oldWeak, oldVulnerable;
        for (const auto& enemy : enemies_) {
            oldWeak.push_back(enemy.weak);
            oldVulnerable.push_back(enemy.vulnerable);
        }

        for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
            auto& enemy = enemies_[i];
            if (enemy.health <= 0) continue;
            const auto intent = currentEnemyIntents_[i];
            for (const auto& action : intent.actions) {
                int amount = action.amount;
                if (action.playerBlockThreshold >= 0 &&
                    player_.block >= action.playerBlockThreshold) {
                    amount = action.alternativeAmount;
                }
                switch (action.kind) {
                case EnemyActionKind::Attack:
                    for (int hit = 0; hit < action.hits; ++hit) {
                        dealDamage(player_, computeDamage(
                            enemy, player_, amount, false, true));
                        if (player_.health <= 0) break;
                    }
                    break;
                case EnemyActionKind::Block:
                    enemy.block = cappedAdd(enemy.block, amount);
                    break;
                case EnemyActionKind::ApplyStatus:
                    applyStatus(action.targetPlayer ? player_ : enemy,
                                action.status, amount);
                    break;
                case EnemyActionKind::Split:
                    pendingSplits[i] = action;
                    willSplit[i] = true;
                    break;
                }
                if (player_.health <= 0) break;
            }
            if (player_.health <= 0) break;
        }

        player_.block = 0;
        updateResult();
        if (!isFinished()) {
            if (oldPlayerWeak > 0 && player_.weak > 0) --player_.weak;
            if (oldPlayerVulnerable > 0 && player_.vulnerable > 0)
                --player_.vulnerable;
            for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
                if (willSplit[i]) continue;
                if (oldWeak[i] > 0 && enemies_[i].weak > 0) --enemies_[i].weak;
                if (oldVulnerable[i] > 0 && enemies_[i].vulnerable > 0)
                    --enemies_[i].vulnerable;
                planEnemyIntent(i, true);
            }
            for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
                if (willSplit[i]) splitEnemy(i, pendingSplits[i]);
            }
            ++turn_.round;
            turn_.phase = BattlePhase::PlayerTurn;
            turn_.energy = 3;
            for (std::size_t i = 0; i < relicCounters_.size(); ++i) {
                const auto* relic = content::findRelic(relicIds_[i]);
                if (relic && relic->resetCounterAtPlayerTurnStart) {
                    relicCounters_[i] = 0;
                }
            }
            pile_.draw(5, 10);
            if (pendingDeath_) {
                player_.health = 0;
                updateResult();
            } else {
                triggerPlayerTurnStartPowers();
            }
        }
        publishState();
        resolving_ = false;
        return true;
    }
    bool writeBackToRun(RunState& run) const
    {
        if (!isFinished() ||
            run.characterId != playerDefinition_.id) {
            return false;
        }

        run.playerHealth = player_.health;
        if (run.deckCardIds == permanentDeckIds_) run.deckCardUpgraded = deckUpgraded_;
        return true;
    }

private:
    friend class net::CoopBattle;

    static bool validEnemyDefinition(const EntityDefinition& def)
    {
        if (def.id.empty() || def.maxHealth <= 0 ||
            def.phaseTwoHealthPercent < 0 || def.phaseTwoHealthPercent > 100 ||
            (def.phaseTwoHealthPercent > 0 && def.phaseTwoPattern.empty())) return false;
        for (const auto* pattern : {&def.pattern, &def.phaseTwoPattern}) {
            for (const auto& intent : *pattern) {
                if (intent.actions.empty() || intent.actions.size() > 20) return false;
                for (const auto& action : intent.actions) {
                    if (action.amount < 0 || action.amount > 100000 ||
                        action.hits < 1 || action.hits > 100 ||
                        action.playerBlockThreshold < -1 ||
                        action.alternativeAmount < 0 ||
                        action.alternativeAmount > 100000) return false;
                    switch (action.kind) {
                    case EnemyActionKind::Attack:
                    case EnemyActionKind::Block:
                    case EnemyActionKind::ApplyStatus: break;
                    case EnemyActionKind::Split:
                        if (intent.actions.size() != 1 ||
                            action.splitCount != 2 ||
                            action.spawnEnemyId != content::getSmallSlimeDefinition().id) {
                            return false;
                        }
                        break;
                    default: return false;
                    }
                    if (action.kind == EnemyActionKind::ApplyStatus) {
                        switch (action.status) {
                        case StatusKind::Strength: case StatusKind::Dexterity:
                        case StatusKind::Weak: case StatusKind::Vulnerable:
                        case StatusKind::Poison: break;
                        default: return false;
                        }
                    }
                }
            }
        }
        return true;
    }

    bool shouldEnterPhaseTwo(std::size_t index) const
    {
        const auto& def = enemyDefinitions_[index];
        return enemies_[index].health > 0 && !enemyPhaseTwo_[index] &&
            def.phaseTwoHealthPercent > 0 && !def.phaseTwoPattern.empty() &&
            static_cast<long long>(enemies_[index].health) * 100 <=
                static_cast<long long>(def.maxHealth) * def.phaseTwoHealthPercent;
    }

    void syncEnemyIntentFlags(std::size_t index)
    {
        auto& enemy = enemies_[index];
        enemy.intentAttack = false;
        enemy.attackDamage = 0;
        for (const auto& action : currentEnemyIntents_[index].actions) {
            if (action.kind == EnemyActionKind::Attack) {
                enemy.intentAttack = true;
                enemy.attackDamage = action.amount;
                break;
            }
        }
    }

    void planEnemyIntent(std::size_t index, bool advance)
    {
        if (enemies_[index].health <= 0) {
            currentEnemyIntents_[index] = EnemyIntentSpec{};
            syncEnemyIntentFlags(index);
            return;
        }
        const auto& def = enemyDefinitions_[index];
        if (shouldEnterPhaseTwo(index)) {
            enemyPhaseTwo_[index] = true;
            enemyPatternPositions_[index] = 0;
        } else if (advance) {
            ++enemyPatternPositions_[index];
        }
        const auto& pattern = enemyPhaseTwo_[index]
            ? def.phaseTwoPattern : def.pattern;
        if (pattern.empty()) {
            EnemyAction action;
            action.amount = 5;
            EnemyIntentSpec fallback;
            fallback.name = "Attack";
            fallback.description = "Base damage: 5";
            fallback.actions.push_back(action);
            currentEnemyIntents_[index] = fallback;
            enemyPatternPositions_[index] = 0;
        } else {
            enemyPatternPositions_[index] %= pattern.size();
            currentEnemyIntents_[index] = pattern[enemyPatternPositions_[index]];
        }
        syncEnemyIntentFlags(index);
    }

    void refreshEnemyPhases()
    {
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (enemies_[i].health <= 0 || shouldEnterPhaseTwo(i)) {
                planEnemyIntent(i, false);
            }
        }
    }

    static int cappedAdd(int a, int b)
    {
        return static_cast<int>(
            (std::max<long long>)(
                -1000000,
                (std::min<long long>)(
                    1000000,
                    static_cast<long long>(a) + b)));
    }
    void splitEnemy(std::size_t index, const EnemyAction& action)
    {
        if (enemies_[index].health <= 0) {
            return;
        }

        Combatant child = enemies_[index];
        child.block = 0;

        auto definition = content::getSmallSlimeDefinition();
        definition.maxHealth = child.health;

        enemies_[index] = child;
        enemyDefinitions_[index] = definition;
        enemyPatternPositions_[index] = 0;
        enemyPhaseTwo_[index] = false;
        planEnemyIntent(index, false);

        for (int n = 1; n < action.splitCount; ++n) {
            enemies_.push_back(child);
            enemyDefinitions_.push_back(definition);
            enemyPatternPositions_.push_back(0);
            enemyPhaseTwo_.push_back(false);
            currentEnemyIntents_.emplace_back();
            planEnemyIntent(enemies_.size() - 1, false);
        }
    }
    // 三个时机共用的遗物触发入口。
    void triggerRelics(
        content::RelicTrigger trigger,
        const Card* playedCard = nullptr)
    {
        // 同一次事件统一使用触发前的手牌状态。
        // 避免前一件遗物抽牌后影响后一件遗物的空手判断。
        const bool handWasEmpty =
            pile_.getHand().empty();

        for (std::size_t i = 0; i < relicIds_.size(); ++i) {
            const auto* relic =
                content::findRelic(relicIds_[i]);

            if (!relic || relic->trigger != trigger) {
                continue;
            }

            if (relic->filterCardType) {
                if (!playedCard ||
                    playedCard->type != relic->requiredCardType) {
                    continue;
                }
            }

            if (relic->requireEmptyHand && !handWasEmpty) {
                continue;
            }

            if (relic->requireZeroBlock && player_.block != 0) {
                continue;
            }

            ++relicCounters_[i];

            if (relicCounters_[i] < relic->everyN) {
                continue;
            }

            relicCounters_[i] = 0;

            for (const auto& effect : relic->effects) {
                switch (effect.kind) {
                case content::RelicEffectKind::AddCardToHand:
                    for (int n = 0; n < effect.amount; ++n) {
                        pile_.addCardToHand(effect.cardId);
                    }
                    break;

                case content::RelicEffectKind::GainEnergy:
                    turn_.energy = cappedAdd(
                        turn_.energy, effect.amount);
                    break;

                case content::RelicEffectKind::GainBlock:
                    // 遗物直接给防御，不额外叠加敏捷。
                    player_.block = cappedAdd(
                        player_.block, effect.amount);
                    break;

                case content::RelicEffectKind::Draw:
                    pile_.draw(effect.amount, 10);
                    break;

                case content::RelicEffectKind::ApplyStatus:
                    // 当前遗物状态效果只作用于玩家。
                    applyStatus(
                        player_,
                        effect.status,
                        effect.amount);
                    break;

                case content::RelicEffectKind::Heal:
                    player_.health = static_cast<int>(
                        (std::min)(
                            static_cast<long long>(
                                playerDefinition_.maxHealth),
                            static_cast<long long>(
                                player_.health) + effect.amount));
                    break;

                case content::RelicEffectKind::DamageAll:
                    for (auto& enemy : enemies_) {
                        if (enemy.health <= 0) continue;
                        dealDamage(
                            enemy,
                            computeDamage(
                                player_, enemy, effect.amount,
                                true, false));
                    }
                    break;

                case content::RelicEffectKind::EnterStance:
                    enterStance(effect.stance);
                    break;
                }
            }
        }
    }

    Card resolveCard(const Card& base, CardPile::InstanceId instance) const
    {
        Card card = base;
        if (instance >= deckUpgraded_.size() || !deckUpgraded_[instance]) return card;

        if (base.upgradedCost >= 0) card.cost = base.upgradedCost;
        if (!base.upgradedEffects.empty()) card.effects = base.upgradedEffects;
        card.retain = base.retain || base.upgradedRetain;
        card.ethereal = !base.losesEtherealOnUpgrade &&
            (base.ethereal || base.upgradedEthereal);
        return card;
    }

    void upgradeRandomDeckCard()
    {
        std::vector<std::size_t> candidates;
        for (std::size_t i = 0; i < permanentDeckIds_.size(); ++i) {
            if (deckUpgraded_[i]) continue;
            const auto* card = content::findCard(permanentDeckIds_[i]);
            if (card && (card->upgradedCost >= 0 || !card->upgradedEffects.empty() ||
                         card->upgradedRetain || card->upgradedEthereal ||
                         card->losesEtherealOnUpgrade)) {
                candidates.push_back(i);
            }
        }
        if (candidates.empty()) return;
        std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
        deckUpgraded_[candidates[pick(random_)]] = true;
    }

    static bool validCard(const Card& card)
    {
        if (card.id.empty() ||
            card.name.empty() ||
            card.cost < 0 ||
            card.cost > 100000 ||
            card.damage < 0 ||
            card.damage > 100000 ||
            card.block < 0 ||
            card.block > 100000) {
            return false;
        }

        if (card.effects.empty()) {
            return card.damage > 0 || card.block > 0;
        }

        if (card.effects.size() > 100) {
            return false;
        }

        for (const auto& effect : card.effects) {
            if (effect.amount < 0 ||
                effect.amount > 100000 ||
                effect.times < 1 ||
                effect.times > 100 ||
                effect.statusStacks < 0 ||
                effect.statusStacks > 100000) {
                return false;
            }

            if (effect.kind != EffectKind::Damage &&
                effect.kind != EffectKind::DamageAll &&
                effect.kind != EffectKind::ApplyStatus &&
                effect.target != CardTarget::None &&
                effect.target != CardTarget::Self) {
                return false;
            }
        }

        return true;
    }

    static std::vector<EffectSpec> effectiveEffects(
        const Card& card)
    {
        if (!card.effects.empty()) {
            return card.effects;
        }

        std::vector<EffectSpec> effects;

        if (card.damage > 0) {
            EffectSpec effect;
            effect.kind = EffectKind::Damage;
            effect.amount = card.damage;
            effect.target = CardTarget::SingleEnemy;
            effects.push_back(effect);
        }

        if (card.block > 0) {
            EffectSpec effect;
            effect.kind = EffectKind::Block;
            effect.amount = card.block;
            effect.target = CardTarget::Self;
            effects.push_back(effect);
        }

        return effects;
    }

    static CardTarget effectTarget(
        const Card& card,
        const EffectSpec& effect)
    {
        if (effect.kind == EffectKind::DamageAll) {
            return CardTarget::AllEnemies;
        }

        return effect.target == CardTarget::None
            ? card.target
            : effect.target;
    }

    static bool needsSingleTarget(
        const Card& card,
        const EffectSpec& effect)
    {
        return effectTarget(card, effect) ==
                   CardTarget::SingleEnemy ||
               effect.condition ==
                   EffectCondition::TargetIntentAttack ||
               effect.condition ==
                   EffectCondition::TargetIntentNotAttack;
    }

    bool liveTarget(int index) const
    {
        return index >= 0 &&
               static_cast<std::size_t>(index) < enemies_.size() &&
               enemies_[index].health > 0;
    }

    int livingEnemyCount() const
    {
        int count = 0;

        for (const auto& enemy : enemies_) {
            if (enemy.health > 0) ++count;
        }

        return count;
    }

    bool conditionMatches(
        const EffectSpec& effect,
        int target,
        bool startedCalm) const
    {
        switch (effect.condition) {
        case EffectCondition::None:
            return true;

        case EffectCondition::InStanceCalm:
            return startedCalm;
        case EffectCondition::InStanceWrath:
            return stance_ == StanceKind::Wrath;
        case EffectCondition::NotInStanceWrath:
            return stance_ != StanceKind::Wrath;

        case EffectCondition::TargetIntentAttack:
            return target >= 0 &&
                   static_cast<std::size_t>(target) <
                       enemies_.size() &&
                   enemies_[target].intentAttack;

        case EffectCondition::TargetIntentNotAttack:
            return target >= 0 &&
                   static_cast<std::size_t>(target) <
                       enemies_.size() &&
                   !enemies_[target].intentAttack;
        }

        return false;
    }

    int computeDamage(
        const Combatant& source,
        const Combatant& target,
        int base,
        bool sourceIsPlayer,
        bool targetIsPlayer) const
    {
        double amount = (std::max)(
            0.0,
            static_cast<double>(base) + source.strength);

        if (source.weak > 0) amount *= 0.75;
        if (target.vulnerable > 0) amount *= 1.5;

        if (sourceIsPlayer &&
            stance_ == StanceKind::Wrath) {
            amount *= 2;
        }
        if (sourceIsPlayer &&
            stance_ == StanceKind::Divinity) {
            amount *= 3;
        }

        if (targetIsPlayer &&
            stance_ == StanceKind::Wrath) {
            amount *= 2;
        }

        return static_cast<int>(
            (std::min)(1000000.0, std::floor(amount)));
    }

    static void dealDamage(
        Combatant& target,
        int amount)
    {
        const int absorbed =
            (std::min)(target.block, amount);

        target.block -= absorbed;

        target.health = (std::max)(
            0,
            target.health - (amount - absorbed));
    }

    static void applyStatus(
        Combatant& target,
        StatusKind status,
        int stacks)
    {
        switch (status) {
        case StatusKind::Vulnerable:
            target.vulnerable =
                cappedAdd(target.vulnerable, stacks);
            break;

        case StatusKind::Weak:
            target.weak =
                cappedAdd(target.weak, stacks);
            break;

        case StatusKind::Strength:
            target.strength =
                cappedAdd(target.strength, stacks);
            break;

        case StatusKind::Dexterity:
            target.dexterity =
                cappedAdd(target.dexterity, stacks);
            break;

        case StatusKind::Poison:
            target.poison =
                cappedAdd(target.poison, stacks);
            break;
        }
    }

    void exitStance()
    {
        if (stance_ == StanceKind::Calm) {
            turn_.energy = cappedAdd(turn_.energy, 2);
        }

        stance_ = StanceKind::None;
    }

    void enterStance(StanceKind stance)
    {
        exitStance();
        stance_ = stance;
        if (stance == StanceKind::Divinity) {
            turn_.energy = cappedAdd(turn_.energy, 3);
        }
    }

    std::vector<int> chooseTargets(
        CardTarget target,
        int selected)
    {
        std::vector<int> targets;

        if (target == CardTarget::SingleEnemy) {
            if (liveTarget(selected)) {
                targets.push_back(selected);
            }

            return targets;
        }

        if (target == CardTarget::AllEnemies ||
            target == CardTarget::RandomEnemy) {
            for (std::size_t i = 0; i < enemies_.size(); ++i) {
                if (enemies_[i].health > 0) {
                    targets.push_back(static_cast<int>(i));
                }
            }

            if (target == CardTarget::RandomEnemy &&
                !targets.empty()) {
                std::uniform_int_distribution<std::size_t>
                    pick(0, targets.size() - 1);

                const int chosen = targets[pick(random_)];
                targets.assign(1, chosen);
            }
        }

        return targets;
    }

    void applyEffect(
        const Card& card,
        const EffectSpec& effect,
        int selected)
    {
        switch (effect.kind) {
        case EffectKind::Block:
            player_.block = cappedAdd(
                player_.block,
                (std::max)(
                    0,
                    cappedAdd(
                        effect.amount,
                        player_.dexterity)));
            return;

        case EffectKind::Draw:
            pile_.draw(effect.amount, 10);
            return;

        case EffectKind::GainEnergy:
            turn_.energy =
                cappedAdd(turn_.energy, effect.amount);
            return;

        case EffectKind::EnterStance:
            enterStance(effect.stance);
            return;

        case EffectKind::ExitStance:
            exitStance();
            return;
        case EffectKind::GainMantra:
            gainMantra(effect.amount);
            return;
        case EffectKind::QueueDeath:
            pendingDeath_ = true;
            return;
        case EffectKind::ExtraTurn:
            extraTurnRequested_ = true;
            return;
        case EffectKind::AddPower:
            powers_.push_back(card.id);
            powerValues_.push_back(card.id == "dragon_form" ? 0 : effect.amount);
            return;
        case EffectKind::DamageThenBlockEqual: {
            const auto targets = chooseTargets(effectTarget(card, effect), selected);
            for (int index : targets) {
                auto& enemy = enemies_[index];
                const int before = enemy.health;
                dealDamage(enemy, computeDamage(
                    player_, enemy, effect.amount, true, false));
                player_.block = cappedAdd(player_.block,
                    (std::max)(0, before - enemy.health));
            }
            return;
        }
        case EffectKind::DamageWithMantra: {
            EffectSpec damage = effect;
            damage.kind = EffectKind::Damage;
            damage.amount = cappedAdd(effect.amount, totalMantraGained_);
            applyEffect(card, damage, selected);
            return;
        }

        default:
            break;
        }

        const CardTarget target =
            effectTarget(card, effect);

        if (target == CardTarget::Self) {
            if (effect.kind == EffectKind::ApplyStatus) {
                applyStatus(
                    player_,
                    effect.status,
                    effect.statusStacks);
            } else if (effect.kind == EffectKind::Damage) {
                dealDamage(
                    player_,
                    computeDamage(
                        player_,
                        player_,
                        effect.amount,
                        true,
                        true));
            }

            return;
        }

        for (int index : chooseTargets(target, selected)) {
            auto& enemy = enemies_[index];

            if (effect.kind == EffectKind::ApplyStatus) {
                applyStatus(
                    enemy,
                    effect.status,
                    effect.statusStacks);
            } else if (
                effect.kind == EffectKind::Damage ||
                effect.kind == EffectKind::DamageAll) {
                dealDamage(
                    enemy,
                    computeDamage(
                        player_,
                        enemy,
                        effect.amount,
                        true,
                        false));
            }
        }
    }

    void triggerPlayerTurnStartPowers()
    {
        for (std::size_t i = 0; i < powers_.size(); ++i) {
            if (powers_[i] == "dragon_form") {
                powerValues_[i] = cappedAdd(powerValues_[i], 1);
                turn_.energy = cappedAdd(turn_.energy, powerValues_[i]);
            } else if (powers_[i] == "devotion") {
                gainMantra(powerValues_[i]);
            }
        }
    }

    static void decayDurations(Combatant& entity)
    {
        if (entity.weak > 0) --entity.weak;
        if (entity.vulnerable > 0) --entity.vulnerable;
    }

    void updateResult()
    {
        if (player_.health <= 0) {
            result_ = BattleResult::PlayerLost;
        } else if (livingEnemyCount() == 0) {
            result_ = BattleResult::PlayerWon;
        }

        if (result_ != BattleResult::None) {
            turn_.phase = BattlePhase::Finished;
        }
    }

    void notify(BattleEvent event)
    {
        if (observer_) {
            observer_->onBattleChanged(event);
        }
    }

    void publishState()
    {
        notify(BattleEvent::HandChanged);
        notify(BattleEvent::PlayerChanged);
        notify(BattleEvent::EnemyChanged);
        notify(BattleEvent::TurnChanged);

        if (isFinished()) {
            notify(BattleEvent::BattleFinished);
        }
    }

    EntityDefinition playerDefinition_;
    std::vector<EntityDefinition> enemyDefinitions_;
    std::vector<std::size_t> enemyPatternPositions_;
    std::vector<bool> enemyPhaseTwo_;
    std::vector<EnemyIntentSpec> currentEnemyIntents_;

    Combatant player_;
    std::vector<Combatant> enemies_;

    TurnState turn_;
    CardPile pile_;

    StanceKind stance_ = StanceKind::None;
    BattleResult result_ = BattleResult::None;

    std::vector<std::string> relicIds_;
    std::vector<int> relicCounters_;
    int mantra_ = 0;
    int totalMantraGained_ = 0;
    bool pendingDeath_ = false;
    std::vector<std::string> powers_;
    std::vector<int> powerValues_;
    std::vector<std::string> permanentDeckIds_;
    std::vector<bool> deckUpgraded_;

    std::mt19937 random_{};

    BattleObserver* observer_ = nullptr;
    bool resolving_ = false;
    bool extraTurnRequested_ = false;
};

} // namespace battle
