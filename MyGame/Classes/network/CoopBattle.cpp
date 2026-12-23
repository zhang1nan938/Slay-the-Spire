#include "network/CoopBattle.h"

#include "content/CardDatabase.h"

#include <algorithm>
#include <sstream>
#include <utility>

namespace net {
namespace {

const int kMaxLogLines = 12;

battle::EntityDefinition makeBoss()
{
    using namespace battle;

    EntityDefinition boss;
    boss.id = "lan_boss_rune_guardian";
    boss.name = "赤纹守卫";
    boss.maxHealth = 124;

    EnemyAction opening;
    opening.kind = EnemyActionKind::Attack;
    opening.amount = 8;
    EnemyIntentSpec first;
    first.name = "沉重挥击";
    first.description = "攻击 8";
    first.actions = {opening};

    EnemyAction pair;
    pair.kind = EnemyActionKind::Attack;
    pair.amount = 5;
    pair.hits = 2;
    EnemyAction weaken;
    weaken.kind = EnemyActionKind::ApplyStatus;
    weaken.status = StatusKind::Weak;
    weaken.amount = 1;
    weaken.targetPlayer = true;
    EnemyIntentSpec second;
    second.name = "双重压制";
    second.description = "攻击 5 两次，并施加 1 层虚弱";
    second.actions = {pair, weaken};

    EnemyAction block;
    block.kind = EnemyActionKind::Block;
    block.amount = 8;
    EnemyAction slam;
    slam.kind = EnemyActionKind::Attack;
    slam.amount = 10;
    slam.playerBlockThreshold = 10;
    slam.alternativeAmount = 6;
    EnemyIntentSpec third;
    third.name = "蓄势重击";
    third.description = "攻击 10；目标格挡至少 10 时攻击 6，并获得 8 格挡";
    third.actions = {block, slam};

    boss.pattern = {first, second, third};
    boss.phaseTwoHealthPercent = 50;

    EnemyAction flurry;
    flurry.kind = EnemyActionKind::Attack;
    flurry.amount = 6;
    flurry.hits = 3;
    EnemyIntentSpec phaseTwoFirst;
    phaseTwoFirst.name = "狂怒连斩";
    phaseTwoFirst.description = "连续攻击 3 次，每次 6";
    phaseTwoFirst.actions = {flurry};

    EnemyAction heavy;
    heavy.kind = EnemyActionKind::Attack;
    heavy.amount = 14;
    EnemyIntentSpec phaseTwoSecond;
    phaseTwoSecond.name = "赤纹爆发";
    phaseTwoSecond.description = "攻击 14";
    phaseTwoSecond.actions = {heavy};
    boss.phaseTwoPattern = {phaseTwoFirst, phaseTwoSecond};
    return boss;
}

battle::RunState makeRun(int hero)
{
    battle::RunState run;
    run.characterId = hero == 0 ? "coop_bulwark" : "coop_spark";
    run.maxHealth = hero == 0 ? 76 : 68;
    run.playerHealth = run.maxHealth;
    run.relicIds = {"milk_egg"};

    if (hero == 0) {
        run.deckCardIds = {
            "strike", "strike", "strike", "strike", "strike",
            "defend", "defend", "defend", "defend", "defend",
            "prostration", "milk_gloom"
        };
    } else {
        run.deckCardIds = {
            "strike", "strike", "strike", "strike", "strike",
            "defend", "defend", "defend", "defend",
            "calm", "wrath", "milk_combo"
        };
    }
    return run;
}

std::string statusName(battle::StatusKind kind)
{
    switch (kind) {
    case battle::StatusKind::Strength: return "力量";
    case battle::StatusKind::Dexterity: return "敏捷";
    case battle::StatusKind::Weak: return "虚弱";
    case battle::StatusKind::Vulnerable: return "易伤";
    case battle::StatusKind::Poison: return "中毒";
    }
    return "状态";
}

std::string effectText(const battle::Card& card)
{
    // 首领的两阶段意图均包含攻击，五体投地只触发虚弱分支。
    if (card.id == "prostration") return "伤害5  格挡5  虚弱1";
    if (card.id == "milk_gloom") return "格挡12  保留";
    if (card.id == "milk_egg_card") return "能量+1  保留";
    if (card.id == "calm") return "格挡8  进入平静";
    if (card.id == "wrath") return "伤害9  进入愤怒";
    if (!card.description.empty()) return card.description;
    if (card.effects.empty()) {
        std::ostringstream text;
        if (card.damage > 0) text << "伤害 " << card.damage;
        if (card.block > 0) {
            if (card.damage > 0) text << "，";
            text << "格挡 " << card.block;
        }
        return text.str();
    }

    std::ostringstream text;
    bool first = true;
    for (const battle::EffectSpec& effect : card.effects) {
        if (!first) text << "，";
        first = false;
        switch (effect.kind) {
        case battle::EffectKind::Damage:
            text << "伤害 " << effect.amount;
            break;
        case battle::EffectKind::DamageAll:
            text << "全体伤害 " << effect.amount;
            break;
        case battle::EffectKind::Block:
            text << "格挡 " << effect.amount;
            break;
        case battle::EffectKind::Draw:
            text << "抽 " << effect.amount;
            break;
        case battle::EffectKind::GainEnergy:
            text << "能量 +" << effect.amount;
            break;
        case battle::EffectKind::ApplyStatus:
            text << statusName(effect.status) << " +"
                 << effect.statusStacks;
            break;
        case battle::EffectKind::EnterStance:
            text << (effect.stance == battle::StanceKind::Calm
                         ? "进入平静"
                         : "进入愤怒");
            break;
        case battle::EffectKind::ExitStance:
            text << "退出姿态";
            break;
        }
        if (effect.repeat == battle::RepeatMode::Times &&
            effect.times > 1) {
            text << " ×" << effect.times;
        }
    }
    return text.str();
}

std::string describeIntent(const battle::EnemyIntentSpec& intent)
{
    if (!intent.description.empty()) {
        return intent.name + "：" + intent.description;
    }
    return intent.name;
}

std::string describeStatuses(const battle::Combatant& entity)
{
    std::ostringstream text;
    bool hasStatus = false;
    const auto append = [&text, &hasStatus](const char* name, int amount) {
        if (amount <= 0) return;
        if (hasStatus) text << "，";
        text << name << amount;
        hasStatus = true;
    };
    append("力量", entity.strength);
    append("敏捷", entity.dexterity);
    append("虚弱", entity.weak);
    append("易伤", entity.vulnerable);
    append("中毒", entity.poison);
    return hasStatus ? text.str() : "无";
}

int resultDamageTaken(const battle::Combatant& before,
                      const battle::Combatant& after)
{
    return (std::max)(0, before.health - after.health);
}

}  // namespace

std::string heroName(int hero)
{
    switch (hero) {
    case 0: return "铁壁守卫";
    case 1: return "星火拳师";
    default: return "未知角色";
    }
}

std::string heroDescription(int hero)
{
    switch (hero) {
    case 0: return "76 生命\n每轮开始额外获得 2 点格挡。";
    case 1: return "68 生命\n每轮开始额外获得 1 点能量。";
    default: return "请选择有效角色。";
    }
}

bool CoopBattle::start(RoomState& state, unsigned int seed)
{
    if (!state.players[0].ready || !state.players[1].ready ||
        state.players[0].hero < 0 || state.players[0].hero > 1 ||
        state.players[1].hero < 0 || state.players[1].hero > 1) {
        return false;
    }

    battles_[0].reset(new battle::Battle());
    battles_[1].reset(new battle::Battle());
    const battle::EntityDefinition boss = makeBoss();

    for (std::size_t i = 0; i < battles_.size(); ++i) {
        const int hero = state.players[i].hero;
        const battle::RunState run = makeRun(hero);
        const unsigned int playerSeed =
            seed + static_cast<unsigned int>(i) * 0x9e3779b9u;
        if (!battles_[i]->start(run, {boss}, playerSeed)) {
            battles_[0].reset();
            battles_[1].reset();
            return false;
        }
    }

    started_ = true;
    state.phase = Phase::Fighting;
    state.active = 0;
    state.round = 1;
    state.enemy = boss.name;
    state.enemyMaxHp = boss.maxHealth;
    state.log.clear();
    applyHeroPassive(0);
    applyHeroPassive(1);
    refresh(state);
    appendLog(state, "两名冒险者进入战斗，共同挑战赤纹守卫。");
    appendLog(state, heroName(state.players[0].hero) + "先行动。");
    refresh(state);
    return true;
}

bool CoopBattle::isRunning(const RoomState& state,
                           int player,
                           std::string& error) const
{
    if (!started_ || !battles_[0] || !battles_[1] ||
        state.phase != Phase::Fighting) {
        error = "当前没有进行中的战斗。";
        return false;
    }
    if (player < 0 || player > 1) {
        error = "玩家编号无效。";
        return false;
    }
    if (state.active != player) {
        error = "现在轮到另一名玩家行动。";
        return false;
    }
    if (battles_[player]->getPlayer().health <= 0) {
        error = "该角色已倒下，无法行动。";
        return false;
    }
    return true;
}

bool CoopBattle::play(RoomState& state,
                      int player,
                      int handIndex,
                      int target,
                      std::string& error)
{
    error.clear();
    if (!isRunning(state, player, error)) return false;
    if (target != 0) {
        error = "请将卡牌目标设为首领（目标 0）。";
        return false;
    }
    if (handIndex < 0 ||
        static_cast<std::size_t>(handIndex) >=
            battles_[player]->getCardPile().getHand().size()) {
        error = "手牌编号无效。";
        return false;
    }

    const std::string cardId =
        battles_[player]->getCardPile().getHand()[
            static_cast<std::size_t>(handIndex)];
    const battle::Card* card = content::findCard(cardId);
    if (!card) {
        error = "找不到这张卡牌。";
        return false;
    }

    const battle::Combatant playerBefore =
        battles_[player]->getPlayer();
    const battle::Combatant enemyBefore =
        battles_[player]->getEnemy();
    const int energyBefore =
        battles_[player]->getTurnState().energy;
    const battle::PlayCardResult result =
        battles_[player]->playCardFromHand(
            static_cast<std::size_t>(handIndex), target);
    if (result != battle::PlayCardResult::Success) {
        switch (result) {
        case battle::PlayCardResult::InvalidCard:
            error = "这张卡牌当前无法打出。";
            break;
        case battle::PlayCardResult::NotEnoughEnergy:
            error = "能量不足，卡牌未打出。";
            break;
        case battle::PlayCardResult::InvalidState:
            error = "当前状态不允许打出这张卡。";
            break;
        case battle::PlayCardResult::Success:
            break;
        }
        return false;
    }

    copyEnemyState(static_cast<std::size_t>(player),
                   static_cast<std::size_t>(1 - player));

    const battle::Combatant& playerAfter =
        battles_[player]->getPlayer();
    const battle::Combatant& enemyAfter =
        battles_[player]->getEnemy();
    std::ostringstream line;
    line << heroName(state.players[player].hero)
         << "打出【" << card->name << "】";
    const int enemyDamage =
        (std::max)(0, enemyBefore.health - enemyAfter.health);
    const int gainedBlock =
        (std::max)(0, playerAfter.block - playerBefore.block);
    const int spentEnergy = energyBefore -
        battles_[player]->getTurnState().energy;
    if (enemyDamage > 0) line << "，首领生命 -" << enemyDamage;
    if (gainedBlock > 0) line << "，格挡 +" << gainedBlock;
    if (spentEnergy > 0) line << "，能量 -" << spentEnergy;
    if (spentEnergy < 0) line << "，能量 +" << -spentEnergy;
    if (enemyAfter.health > 0 &&
        (enemyAfter.weak != enemyBefore.weak ||
         enemyAfter.vulnerable != enemyBefore.vulnerable ||
         enemyAfter.poison != enemyBefore.poison)) {
        line << "，首领状态 " << describeStatuses(enemyAfter);
    }
    appendLog(state, line.str());

    if (enemyAfter.health <= 0) {
        state.phase = Phase::Won;
        appendLog(state, "赤纹守卫被击败，合作战斗胜利。");
    }
    refresh(state);
    return true;
}

bool CoopBattle::endTurn(RoomState& state,
                         int player,
                         std::string& error)
{
    error.clear();
    if (!isRunning(state, player, error)) return false;
    if (!battles_[player]->endPlayerTurn()) {
        error = "无法结束当前回合。";
        return false;
    }

    appendLog(state, heroName(state.players[player].hero) + "结束回合。");
    if (player == 0) {
        state.active = 1;
        refresh(state);
        return true;
    }

    const battle::Combatant before[2] = {
        battles_[0]->getPlayer(), battles_[1]->getPlayer()
    };
    const battle::EnemyIntentSpec intent =
        battles_[0]->getEnemyIntents().empty()
            ? battle::EnemyIntentSpec()
            : battles_[0]->getEnemyIntents()[0];

    const bool firstOk = battles_[0]->runEnemyTurn();
    const bool secondOk = battles_[1]->runEnemyTurn();
    if (!firstOk || !secondOk) {
        error = "首领回合结算失败。";
        return false;
    }

    copyEnemyState(0, 1);
    for (std::size_t i = 0; i < battles_.size(); ++i) {
        const battle::Combatant& after = battles_[i]->getPlayer();
        const int damage = resultDamageTaken(before[i], after);
        std::ostringstream line;
        line << "赤纹守卫执行【" << intent.name << "】，"
             << heroName(state.players[i].hero);
        if (damage > 0) {
            line << "受到 " << damage << " 点伤害";
        } else {
            line << "挡住了攻击";
        }
        if (after.health <= 0) line << "，角色倒下";
        line << "。";
        appendLog(state, line.str());
    }

    if (battles_[0]->getPlayer().health <= 0 ||
        battles_[1]->getPlayer().health <= 0) {
        state.phase = Phase::Lost;
        appendLog(state, "有队员倒下，合作战斗失败。");
    } else if (battles_[0]->getEnemy().health <= 0) {
        state.phase = Phase::Won;
        appendLog(state, "赤纹守卫被击败，合作战斗胜利。");
    } else {
        state.active = 0;
        applyHeroPassive(0);
        applyHeroPassive(1);
        appendLog(state, "第 " +
            std::to_string(battles_[0]->getTurnState().round) +
            " 回合开始。");
    }
    refresh(state);
    return true;
}

void CoopBattle::copyEnemyState(std::size_t source,
                                std::size_t destination)
{
    if (source >= battles_.size() || destination >= battles_.size() ||
        !battles_[source] || !battles_[destination] ||
        source == destination) {
        return;
    }

    const battle::Battle& from = *battles_[source];
    battle::Battle& to = *battles_[destination];
    to.enemyDefinitions_ = from.enemyDefinitions_;
    to.enemyPatternPositions_ = from.enemyPatternPositions_;
    to.enemyPhaseTwo_ = from.enemyPhaseTwo_;
    to.currentEnemyIntents_ = from.currentEnemyIntents_;
    to.enemies_ = from.enemies_;
    to.updateResult();
}

void CoopBattle::applyHeroPassive(std::size_t player)
{
    if (player >= battles_.size() || !battles_[player]) return;
    battle::Battle& game = *battles_[player];
    if (game.isFinished() || game.getPlayer().health <= 0) return;

    if (game.playerDefinition_.id == "coop_bulwark") {
        game.player_.block =
            (std::min)(1000000, game.player_.block + 2);
    } else if (game.playerDefinition_.id == "coop_spark") {
        game.turn_.energy =
            (std::min)(12, game.turn_.energy + 1);
    }
}

void CoopBattle::appendLog(RoomState& state,
                           const std::string& line) const
{
    state.log.push_back(line);
    if (state.log.size() > static_cast<std::size_t>(kMaxLogLines)) {
        state.log.erase(state.log.begin(),
                        state.log.begin() +
                            (state.log.size() -
                             static_cast<std::size_t>(kMaxLogLines)));
    }
}

void CoopBattle::refresh(RoomState& state) const
{
    if (!battles_[0] || !battles_[1]) return;
    for (std::size_t i = 0; i < battles_.size(); ++i) {
        const battle::Battle& game = *battles_[i];
        PlayerView& view = state.players[i];
        view.hp = game.getPlayer().health;
        view.maxHp = game.getPlayerDefinition().maxHealth;
        view.block = game.getPlayer().block;
        view.energy = game.getTurnState().energy;
        view.draw = static_cast<int>(
            game.getCardPile().getDrawPile().size());
        view.discard = static_cast<int>(
            game.getCardPile().getDiscardPile().size());

        std::ostringstream status;
        status << (view.hero == 0
                       ? "每轮开始格挡+2"
                       : "每轮开始能量+1");
        status << "  ·  遗物 奶蛋";
        const std::string effects = describeStatuses(game.getPlayer());
        if (effects != "无") status << "  ·  " << effects;
        if (game.getStance() == battle::StanceKind::Calm) {
            status << "；平静";
        } else if (game.getStance() == battle::StanceKind::Wrath) {
            status << "；愤怒";
        }
        view.status = status.str();

        view.hand.clear();
        for (const std::string& id : game.getCardPile().getHand()) {
            const battle::Card* card = content::findCard(id);
            if (!card) continue;
            HandCard handCard;
            handCard.id = card->id;
            handCard.name = card->name;
            handCard.cost = card->cost;
            handCard.effect = effectText(*card);
            view.hand.push_back(handCard);
        }
    }

    const battle::Battle& boss = *battles_[0];
    state.round = boss.getTurnState().round;
    state.enemy = boss.getEnemyDefinition().name;
    state.enemyHp = boss.getEnemy().health;
    state.enemyMaxHp = boss.getEnemyDefinition().maxHealth;
    state.enemyBlock = boss.getEnemy().block;
    state.enemyStatus = describeStatuses(boss.getEnemy());
    if (!boss.getEnemyIntents().empty()) {
        state.intent = describeIntent(boss.getEnemyIntents()[0]);
    } else {
        state.intent = "等待行动";
    }
}

}  // namespace net
