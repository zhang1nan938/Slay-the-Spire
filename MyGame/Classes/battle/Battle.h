#pragma once

#include "CardEffect.h"
#include "CardPile.h"
#include "TurnState.h"
#include "EntityDefinition.h"
#include "BattleObserver.h"
#include "RunState.h"
#include "content/CardDatabase.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

namespace battle {

enum class BattleResult { None, PlayerWon, PlayerLost };

class Battle {
public:
    Battle() = default;
    Battle(const Battle&) = delete;
    Battle& operator=(const Battle&) = delete;

    void setObserver(BattleObserver* observer)
    {
        observer_ = observer;
    }

    bool start(const RunState& run,
               const std::vector<EntityDefinition>& enemyDefinitions,
               unsigned int seed)
    {
        if (run.maxHealth <= 0 || run.playerHealth <= 0 ||
            run.playerHealth > run.maxHealth || enemyDefinitions.empty()) {
            return false;
        }

        for (const auto& def : enemyDefinitions) {
            if (def.id.empty() || def.maxHealth <= 0) return false;
        }

        for (const auto& id : run.deckCardIds) {
            const Card* card = content::findCard(id);
            if (!card || !validCard(*card)) return false;
        }

        for (const auto& id : run.relicIds) {
            // 目前只实现奶蛋。其他遗物接入时增加统一分发。
            if (id != "milk_egg") return false;
            const Card* egg = content::findCard("milk_egg_card");
            if (!egg || !validCard(*egg)) return false;
        }

        playerDefinition_.id = run.characterId;
        playerDefinition_.name = run.characterId;
        playerDefinition_.maxHealth = run.maxHealth;
        enemyDefinitions_ = enemyDefinitions;

        player_ = Combatant(run.playerHealth);
        enemies_.clear();
        for (const auto& def : enemyDefinitions_) {
            enemies_.emplace_back(def.maxHealth);
        }

        turn_ = TurnState{};
        turn_.round = 1;
        turn_.energy = 3;
        turn_.phase = BattlePhase::PlayerTurn;
        stance_ = StanceKind::None;
        result_ = BattleResult::None;
        relicIds_ = run.relicIds;
        random_.seed(seed);

        pile_.initialize(run.deckCardIds, seed);
        pile_.draw(5, 10);

        // 初始抽牌之后触发奶蛋，不占起手的五张。
        for (const auto& id : relicIds_) {
            if (id == "milk_egg") pile_.addCardToHand("milk_egg_card");
        }

        notify(BattleEvent::BattleStarted);
        publishState();
        return true;
    }

    // 保留旧的双参数启动方式，供原场景暂时使用。
    bool start(const EntityDefinition& playerDef,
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
        if (ok) playerDefinition_ = playerDef;
        return ok;
    }

    const Combatant& getPlayer() const { return player_; }
    const std::vector<Combatant>& getEnemies() const { return enemies_; }
    const TurnState& getTurnState() const { return turn_; }
    const CardPile& getCardPile() const { return pile_; }
    StanceKind getStance() const { return stance_; }
    BattleResult getResult() const { return result_; }
    bool isFinished() const { return turn_.phase == BattlePhase::Finished; }

    const EntityDefinition& getPlayerDefinition() const
    {
        return playerDefinition_;
    }

    const EntityDefinition& getEnemyDefinition() const
    {
        return enemyDefinitions_.at(0);
    }

    // 兼容旧日志；新 UI 使用 getEnemies()。
    const Combatant& getEnemy() const { return enemies_.at(0); }

    // B 接入敌人行为时，设置本回合的意图及基础伤害。
    bool setEnemyIntent(std::size_t index, bool attacking, int damage)
    {
        if (isFinished() || index >= enemies_.size() ||
            damage < 0 || damage > 100000) return false;
        enemies_[index].intentAttack = attacking;
        enemies_[index].attackDamage = damage;
        notify(BattleEvent::EnemyChanged);
        return true;
    }

    PlayCardResult playCardFromHand(std::size_t handIndex,
                                    int targetIndex = -1)
    {
        if (turn_.phase != BattlePhase::PlayerTurn || isFinished() || resolving_) {
            return PlayCardResult::InvalidState;
        }

        const auto& hand = pile_.getHand();
        if (handIndex >= hand.size()) return PlayCardResult::InvalidCard;

        const Card* definition = content::findCard(hand[handIndex]);
        if (!definition || !validCard(*definition)) {
            return PlayCardResult::InvalidCard;
        }

        // 复制定义，移除手牌后仍能安全使用。
        const Card card = *definition;
        const auto effects = effectiveEffects(card);

        for (const auto& effect : effects) {
            if (needsSingleTarget(card, effect) && !liveTarget(targetIndex)) {
                return PlayCardResult::InvalidState;
            }
        }

        if (turn_.energy < card.cost) return PlayCardResult::NotEnoughEnergy;

        // 所有失败检查都在扣费、移牌之前。
        resolving_ = true;
        turn_.energy -= card.cost;
        pile_.removeFromHand(handIndex);

        // 大笑的退出、抽牌共用出牌时的平静状态。
        const bool startedCalm = stance_ == StanceKind::Calm;

        for (const auto& effect : effects) {
            if (player_.health <= 0) break;
            if (!conditionMatches(effect, targetIndex, startedCalm)) continue;

            const int repeats = effect.repeat == RepeatMode::Times
                ? effect.times
                : effect.repeat == RepeatMode::PerEnemy
                    ? livingEnemyCount() : 1;

            for (int i = 0; i < repeats; ++i) {
                applyEffect(card, effect, targetIndex);
            }
        }

        pile_.finishPlayedCard(card.id, card.exhaust);
        updateResult();
        publishState();
        resolving_ = false;
        return PlayCardResult::Success;
    }

    // 旧入口也必须从手牌取牌，不能绕过手牌规则。
    PlayCardResult useCard(const Card& card)
    {
        const auto& hand = pile_.getHand();
        for (std::size_t i = 0; i < hand.size(); ++i) {
            if (hand[i] == card.id) return playCardFromHand(i, 0);
        }
        return PlayCardResult::InvalidCard;
    }

    // 拆成两步，C 可以在中间播放敌人回合提示。
    bool endPlayerTurn()
    {
        if (turn_.phase != BattlePhase::PlayerTurn || resolving_) return false;
        resolving_ = true;

        pile_.endTurn([](const std::string& id) {
            const Card* card = content::findCard(id);
            return card && card->retain;
        });

        turn_.phase = BattlePhase::EnemyTurn;
        publishState();
        resolving_ = false;
        return true;
    }

    bool runEnemyTurn()
    {
        if (turn_.phase != BattlePhase::EnemyTurn || resolving_) return false;
        resolving_ = true;

        // 按之前要求：敌人攻击前清除中毒。
        // 这里仅清除，不擅自增加尚未约定的毒伤规则。
        player_.poison = 0;
        for (auto& enemy : enemies_) enemy.poison = 0;

        for (auto& enemy : enemies_) {
            if (enemy.health <= 0 || !enemy.intentAttack) continue;
            const int amount = computeDamage(
                enemy, player_, enemy.attackDamage, false, true);
            dealDamage(player_, amount);
            if (player_.health == 0) break;
        }

        // 玩家防御在全部敌人攻击结束后清零。
        player_.block = 0;
        updateResult();

        if (!isFinished()) {
            decayDurations(player_);
            for (auto& enemy : enemies_) {
                decayDurations(enemy);
                enemy.block = 0;
            }

            ++turn_.round;
            turn_.phase = BattlePhase::PlayerTurn;
            turn_.energy = 3;
            pile_.draw(5, 10);
        }

        publishState();
        resolving_ = false;
        return true;
    }

    // 仅战斗结束后同步生命。永久牌组、金币、遗物不在这里改。
    bool writeBackToRun(RunState& run) const
    {
        if (!isFinished() || run.characterId != playerDefinition_.id) return false;
        run.playerHealth = player_.health;
        return true;
    }

private:
    // 防止错误内容产生巨大循环或数值溢出。
    static int cappedAdd(int a, int b)
    {
        return static_cast<int>(std::max<long long>(-1000000,
            std::min<long long>(1000000, static_cast<long long>(a) + b)));
    }

    static bool validCard(const Card& card)
    {
        if (card.id.empty() || card.name.empty() || card.cost < 0 ||
            card.cost > 100000 || card.damage < 0 || card.block < 0 ||
            card.damage > 100000 || card.block > 100000) return false;

        if (card.effects.empty()) return card.damage > 0 || card.block > 0;
        if (card.effects.size() > 100) return false;

        for (const auto& e : card.effects) {
            if (e.amount < 0 || e.amount > 100000 || e.times < 1 ||
                e.times > 100 || e.statusStacks < 0 || e.statusStacks > 100000) {
                return false;
            }
            // 当前抽牌、格挡、回能和姿态效果只支持玩家自身。
            if (e.kind != EffectKind::Damage && e.kind != EffectKind::DamageAll &&
                e.kind != EffectKind::ApplyStatus &&
                e.target != CardTarget::None && e.target != CardTarget::Self) {
                return false;
            }
        }
        return true;
    }

    static std::vector<EffectSpec> effectiveEffects(const Card& card)
    {
        if (!card.effects.empty()) return card.effects;

        std::vector<EffectSpec> effects;
        if (card.damage > 0) {
            EffectSpec e;
            e.kind = EffectKind::Damage;
            e.amount = card.damage;
            e.target = CardTarget::SingleEnemy;
            effects.push_back(e);
        }
        if (card.block > 0) {
            EffectSpec e;
            e.kind = EffectKind::Block;
            e.amount = card.block;
            e.target = CardTarget::Self;
            effects.push_back(e);
        }
        return effects;
    }

    static CardTarget effectTarget(const Card& card, const EffectSpec& e)
    {
        if (e.kind == EffectKind::DamageAll) return CardTarget::AllEnemies;
        return e.target == CardTarget::None ? card.target : e.target;
    }

    static bool needsSingleTarget(const Card& card, const EffectSpec& e)
    {
        return effectTarget(card, e) == CardTarget::SingleEnemy ||
               e.condition == EffectCondition::TargetIntentAttack ||
               e.condition == EffectCondition::TargetIntentNotAttack;
    }

    bool liveTarget(int index) const
    {
        return index >= 0 && static_cast<std::size_t>(index) < enemies_.size()
            && enemies_[index].health > 0;
    }

    int livingEnemyCount() const
    {
        int count = 0;
        for (const auto& enemy : enemies_) if (enemy.health > 0) ++count;
        return count;
    }

    bool conditionMatches(const EffectSpec& e, int target, bool startedCalm) const
    {
        switch (e.condition) {
        case EffectCondition::None: return true;
        case EffectCondition::InStanceCalm: return startedCalm;
        case EffectCondition::TargetIntentAttack:
            return target >= 0 && static_cast<std::size_t>(target) < enemies_.size()
                && enemies_[target].intentAttack;
        case EffectCondition::TargetIntentNotAttack:
            return target >= 0 && static_cast<std::size_t>(target) < enemies_.size()
                && !enemies_[target].intentAttack;
        }
        return false;
    }

    int computeDamage(const Combatant& source, const Combatant& target,
                      int base, bool sourceIsPlayer, bool targetIsPlayer) const
    {
        double amount = (std::max)(0.0,
            static_cast<double>(base) + source.strength);
        if (source.weak > 0) amount *= 0.75;
        if (target.vulnerable > 0) amount *= 1.5;
        if (sourceIsPlayer && stance_ == StanceKind::Wrath) amount *= 2;
        if (targetIsPlayer && stance_ == StanceKind::Wrath) amount *= 2;
        return static_cast<int>((std::min)(1000000.0, std::floor(amount)));
    }

    static void dealDamage(Combatant& target, int amount)
    {
        const int absorbed = (std::min)(target.block, amount);
        target.block -= absorbed;
        target.health = (std::max)(0, target.health - (amount - absorbed));
    }

    static void applyStatus(Combatant& target, StatusKind status, int stacks)
    {
        switch (status) {
        case StatusKind::Vulnerable:
            target.vulnerable = cappedAdd(target.vulnerable, stacks); break;
        case StatusKind::Weak:
            target.weak = cappedAdd(target.weak, stacks); break;
        case StatusKind::Strength:
            target.strength = cappedAdd(target.strength, stacks); break;
        case StatusKind::Dexterity:
            target.dexterity = cappedAdd(target.dexterity, stacks); break;
        case StatusKind::Poison:
            target.poison = cappedAdd(target.poison, stacks); break;
        }
    }

    void exitStance()
    {
        if (stance_ == StanceKind::Calm) turn_.energy = cappedAdd(turn_.energy, 2);
        stance_ = StanceKind::None;
    }

    void enterStance(StanceKind stance)
    {
        exitStance();
        stance_ = stance;
    }

    std::vector<int> chooseTargets(CardTarget target, int selected)
    {
        std::vector<int> targets;
        if (target == CardTarget::SingleEnemy) {
            if (liveTarget(selected)) targets.push_back(selected);
            return targets;
        }
        if (target == CardTarget::AllEnemies || target == CardTarget::RandomEnemy) {
            for (std::size_t i = 0; i < enemies_.size(); ++i) {
                if (enemies_[i].health > 0) targets.push_back(static_cast<int>(i));
            }
            if (target == CardTarget::RandomEnemy && !targets.empty()) {
                std::uniform_int_distribution<std::size_t> pick(0, targets.size() - 1);
                const int chosen = targets[pick(random_)];
                targets.assign(1, chosen);
            }
        }
        return targets;
    }

    void applyEffect(const Card& card, const EffectSpec& e, int selected)
    {
        switch (e.kind) {
        case EffectKind::Block:
            player_.block = cappedAdd(player_.block,
                (std::max)(0, cappedAdd(e.amount, player_.dexterity)));
            return;
        case EffectKind::Draw:
            pile_.draw(e.amount, 10);
            return;
        case EffectKind::GainEnergy:
            turn_.energy = cappedAdd(turn_.energy, e.amount);
            return;
        case EffectKind::EnterStance:
            enterStance(e.stance);
            return;
        case EffectKind::ExitStance:
            exitStance();
            return;
        default:
            break;
        }

        const CardTarget target = effectTarget(card, e);
        if (target == CardTarget::Self) {
            if (e.kind == EffectKind::ApplyStatus) {
                applyStatus(player_, e.status, e.statusStacks);
            } else if (e.kind == EffectKind::Damage) {
                dealDamage(player_, computeDamage(player_, player_, e.amount, true, true));
            }
            return;
        }

        // 随机连击每一击都会重新选择仍存活的敌人。
        for (int index : chooseTargets(target, selected)) {
            auto& enemy = enemies_[index];
            if (e.kind == EffectKind::ApplyStatus) {
                applyStatus(enemy, e.status, e.statusStacks);
            } else if (e.kind == EffectKind::Damage || e.kind == EffectKind::DamageAll) {
                dealDamage(enemy, computeDamage(player_, enemy, e.amount, true, false));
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
        if (player_.health <= 0) result_ = BattleResult::PlayerLost;
        else if (livingEnemyCount() == 0) result_ = BattleResult::PlayerWon;
        if (result_ != BattleResult::None) turn_.phase = BattlePhase::Finished;
    }

    void notify(BattleEvent event)
    {
        if (observer_) observer_->onBattleChanged(event);
    }

    void publishState()
    {
        // 结算完成后再通知；C 读取到的是同一次操作的完整状态。
        notify(BattleEvent::HandChanged);
        notify(BattleEvent::PlayerChanged);
        notify(BattleEvent::EnemyChanged);
        notify(BattleEvent::TurnChanged);
        if (isFinished()) notify(BattleEvent::BattleFinished);
    }

    EntityDefinition playerDefinition_;
    std::vector<EntityDefinition> enemyDefinitions_;
    Combatant player_;
    std::vector<Combatant> enemies_;
    TurnState turn_;
    CardPile pile_;
    StanceKind stance_ = StanceKind::None;
    BattleResult result_ = BattleResult::None;
    std::vector<std::string> relicIds_;
    std::mt19937 random_{};
    BattleObserver* observer_ = nullptr;
    bool resolving_ = false;
};

} // namespace battle
