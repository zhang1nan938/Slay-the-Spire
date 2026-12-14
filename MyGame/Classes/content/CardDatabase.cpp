#include "CardDatabase.h"

namespace content {
namespace {

battle::EffectSpec makeEffect(
    battle::EffectKind kind,
    int amount = 0)
{
    battle::EffectSpec effect;
    effect.kind = kind;
    effect.amount = amount;
    return effect;
}

battle::Card makeCalm()
{
    battle::Card card;

    card.id = "calm";
    card.name = "平静";
    card.cost = 2;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Starter;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Block, 8));

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Calm;
    card.effects.push_back(enter);

    card.upgradedCost = 1;

    return card;
}

battle::Card makeWrath()
{
    battle::Card card;

    card.id = "wrath";
    card.name = "愤怒";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Starter;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Damage, 9));

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Wrath;
    card.effects.push_back(enter);

    card.upgradedCost = 1;

    return card;
}

battle::Card makeMilkEggCard()
{
    battle::Card card;

    card.id = "milk_egg_card";
    card.name = "奶蛋";
    card.cost = 0;
    card.type = battle::CardType::Skill;
    card.retain = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::GainEnergy, 1));

    return card;
}

battle::Card makeMilkCombo()
{
    battle::Card card;

    card.id = "milk_combo";
    card.name = "奶龙连击";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::RandomEnemy;

    auto hit = makeEffect(battle::EffectKind::Damage, 3);
    hit.repeat = battle::RepeatMode::Times;
    hit.times = 3;

    card.effects.push_back(hit);

    hit.times = 4;
    card.upgradedEffects.push_back(hit);

    return card;
}

battle::Card makeMilkLaugh()
{
    battle::Card card;

    card.id = "milk_laugh";
    card.name = "奶龙大笑";
    card.cost = 1;
    card.type = battle::CardType::Skill;

    auto exit = makeEffect(battle::EffectKind::ExitStance);
    exit.condition = battle::EffectCondition::InStanceCalm;

    auto draw = makeEffect(battle::EffectKind::Draw, 3);
    draw.condition = battle::EffectCondition::InStanceCalm;

    card.effects.push_back(exit);
    card.effects.push_back(draw);

    card.upgradedRetain = true;

    return card;
}

battle::Card makeMilkGloom()
{
    battle::Card card;

    card.id = "milk_gloom";
    card.name = "奶龙忧郁";
    card.cost = 2;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Common;
    card.retain = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Block, 12));

    // 升级只改护甲，保留不变。
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Block, 16));

    return card;
}

battle::Card makeGlance()
{
    battle::Card card;

    card.id = "glance";
    card.name = "惊鸿一瞥";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::AllEnemies;
    card.rarity = battle::CardRarity::Common;

    // 每有一名存活敌人，就结算一次“全体 10 点”。
    auto aoe = makeEffect(battle::EffectKind::DamageAll, 10);
    aoe.repeat = battle::RepeatMode::PerEnemy;
    card.effects.push_back(aoe);

    aoe.amount = 12;
    card.upgradedEffects.push_back(aoe);

    return card;
}

battle::Card makeMeditate()
{
    battle::Card card;

    card.id = "meditate";
    card.name = "沉思";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Common;
    card.retain = true;
    card.exhaust = true;

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Calm;
    card.effects.push_back(enter);

    card.upgradedCost = 0;

    return card;
}

battle::Card makeProstration()
{
    battle::Card card;

    card.id = "prostration";
    card.name = "五体投地";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Common;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Damage, 5));
    card.effects.push_back(
        makeEffect(battle::EffectKind::Block, 5));

    // 意图是攻击 → 虚弱；否则 → 易伤。
    auto weak = makeEffect(battle::EffectKind::ApplyStatus);
    weak.status = battle::StatusKind::Weak;
    weak.statusStacks = 1;
    weak.condition = battle::EffectCondition::TargetIntentAttack;
    card.effects.push_back(weak);

    auto vulnerable = makeEffect(battle::EffectKind::ApplyStatus);
    vulnerable.status = battle::StatusKind::Vulnerable;
    vulnerable.statusStacks = 1;
    vulnerable.condition = battle::EffectCondition::TargetIntentNotAttack;
    card.effects.push_back(vulnerable);

    // 升级：伤害/护甲 5 → 7，异常状态不变。
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Damage, 7));
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Block, 7));
    card.upgradedEffects.push_back(weak);
    card.upgradedEffects.push_back(vulnerable);

    return card;
}

battle::Card makeCrescendo()
{
    battle::Card card;

    card.id = "crescendo";
    card.name = "渐强";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Common;
    card.retain = true;
    card.exhaust = true;

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Wrath;
    card.effects.push_back(enter);

    card.upgradedCost = 0;

    return card;
}

battle::Card makePrayer()
{
    battle::Card card;

    card.id = "prayer";
    card.name = "祈祷";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::AllEnemies;
    card.rarity = battle::CardRarity::Common;

    auto vulnerable = makeEffect(battle::EffectKind::ApplyStatus);
    vulnerable.status = battle::StatusKind::Vulnerable;
    vulnerable.statusStacks = 1;
    card.effects.push_back(vulnerable);

    auto weak = makeEffect(battle::EffectKind::ApplyStatus);
    weak.status = battle::StatusKind::Weak;
    weak.statusStacks = 1;
    card.effects.push_back(weak);

    auto upgradedVulnerable = vulnerable;
    upgradedVulnerable.statusStacks = 2;
    auto upgradedWeak = weak;
    upgradedWeak.statusStacks = 2;
    card.upgradedEffects.push_back(upgradedVulnerable);
    card.upgradedEffects.push_back(upgradedWeak);

    return card;
}

battle::Card makeTantrum()
{
    battle::Card card;

    card.id = "tantrum";
    card.name = "发泄";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::RandomEnemy;
    card.rarity = battle::CardRarity::Uncommon;
    card.retain = true;
    card.exhaust = true;

    auto hit = makeEffect(battle::EffectKind::Damage, 3);
    hit.repeat = battle::RepeatMode::Times;
    hit.times = 3;
    card.effects.push_back(hit);

    // 升级：3 点伤害 ×3 → 3 点伤害 ×4。
    hit.times = 4;
    card.upgradedEffects.push_back(hit);

    return card;
}

} // namespace
const std::vector<battle::Card>& getAllCards()
{
    static const std::vector<battle::Card> cards = {
        {"strike", "打击", 1, 6, 0},
        {"defend", "防御", 1, 0, 5},

        makeCalm(),
        makeWrath(),
        makeMilkEggCard(),
        makeMilkGloom(),
        makeMilkCombo(),
        makeMilkLaugh(),
        makeGlance(),
        makeMeditate(),
        makeProstration(),
        makeCrescendo(),
        makePrayer(),
        makeTantrum()
    };

    return cards;
}

const battle::Card* findCard(const std::string& cardId)
{
    for (const battle::Card& card : getAllCards()) {
        if (card.id == cardId) {
            return &card;
        }
    }
    return nullptr;
}

} // namespace content
