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

} // namespace
const std::vector<battle::Card>& getAllCards()
{
    static const std::vector<battle::Card> cards = {
        {"strike", "打击", 1, 6, 0},
        {"defend", "防御", 1, 0, 5},

        makeCalm(),
        makeWrath(),
        makeMilkEggCard(),
        makeMilkCombo(),
        makeMilkLaugh()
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
