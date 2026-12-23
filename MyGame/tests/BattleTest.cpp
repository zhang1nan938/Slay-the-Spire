#include "battle/Battle.h"
#include "content/CardDatabase.h"
#include <cstdlib>
#include <iostream>

static void check(bool ok, const char* what) { if (!ok) { std::cerr << "FAIL: " << what << '\n'; std::exit(1); } }
int main() {
    battle::CardPile pile;
    pile.initialize({"strike", "strike", "defend"}, 42);
    pile.draw(3, 10);
    check(pile.getHand().size() == 3, "hand has three cards");
    std::size_t strikes = 0;
    for (const auto& id : pile.getHand()) if (id == "strike") ++strikes;
    check(strikes == 2, "duplicate cards preserved");
    std::size_t strikeIndex = pile.getHand()[0] == "strike" ? 0 : 1;
    check(pile.discardFromHand(strikeIndex), "discard one duplicate");
    check(pile.getHand().size() == 2 && pile.getDiscardPile().size() == 1, "only one card moved");
    pile.draw(1, 10);
    check(pile.getHand().size() == 3, "reshuffle discard when draw pile empty");

    battle::Battle game;
    const battle::EntityDefinition hero{"hero", "Hero", 30};
    const battle::EntityDefinition enemy{"slime", "Slime", 20};
    battle::RunState run;
    run.characterId = hero.id;
    run.maxHealth = hero.maxHealth;
    run.playerHealth = hero.maxHealth;
    run.deckCardIds = {"strike", "strike", "strike", "strike", "strike"};
    check(game.start(run, {enemy}, 123), "battle starts");
    check(game.getCardPile().getHand().size() == 5, "start draws five");
    check(game.getTurnState().energy == 3, "start energy is three");
    auto energy = game.getTurnState().energy;
    check(game.playCardFromHand(99) == battle::PlayCardResult::InvalidCard, "bad hand index rejected");
    check(game.getTurnState().energy == energy && game.getCardPile().getHand().size() == 5, "failed play changes nothing");
    check(game.playCardFromHand(0, 0) == battle::PlayCardResult::Success, "play from hand");
    check(game.getCardPile().getHand().size() == 4, "played card leaves hand");
    check(game.getCardPile().getDiscardPile().size() == 1, "played card enters discard");
    check(game.endPlayerTurn(), "end player turn");
    check(game.runEnemyTurn(), "run enemy turn");
    check(game.getTurnState().round == 2 && game.getTurnState().phase == battle::BattlePhase::PlayerTurn, "round advances");
    check(game.getTurnState().energy == 3, "energy resets");
    check(game.getPlayer().health == 25, "fixed enemy attacks for five");
    std::cout << "Battle tests passed.\n";
}
