#include "HelloWorldScene.h"

#include "battle/RunState.h"
#include "content/CharacterDefinition.h"
#include "content/EntityDatabase.h"

#include <vector>

USING_NS_CC;

Scene* HelloWorld::createScene()
{
    return HelloWorld::create();
}

bool HelloWorld::init()
{
    if (!Scene::init()) {
        return false;
    }

    // 1. 从 B 提供的角色配置读取初始数据。
    const auto character = content::getMilkDragonDefinition();

    battle::RunState run;
    run.characterId = character.entity.id;
    run.maxHealth = character.entity.maxHealth;
    run.playerHealth = character.entity.maxHealth;
    run.deckCardIds = character.startingDeck;
    run.relicIds = character.startingRelics;

    // 测试遗物：正式交接时可删除这两行。
    run.relicIds.push_back("test_attack_energy");
    run.relicIds.push_back("test_empty_hand_block");

    // 2. 读取测试敌人的配置和意图循环。
    std::vector<battle::EntityDefinition> enemies = {
        content::getTestEnemyDefinition()
    };

    // 只启动一次战斗。
    if (!battle_.start(run, enemies, 12345u)) {
        CCLOG("Battle start failed: check cards, relics and enemies.");
        return false;
    }

    const auto visibleSize =
        Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();

    // 3. 标题。
    auto title = Label::createWithSystemFont(
        "Battle Test", "Arial", 28);

    title->setPosition(Vec2(
        origin.x + visibleSize.width / 2,
        origin.y + visibleSize.height - 40));

    addChild(title, 1);

    // 4. 简单状态文字。
    auto statusLabel = Label::createWithSystemFont(
        "", "Arial", 18);

    statusLabel->setAnchorPoint(Vec2(0, 1));
    statusLabel->setPosition(Vec2(
        origin.x + 20,
        origin.y + visibleSize.height - 80));

    addChild(statusLabel, 1);

    // 每次操作后刷新文字。正式战斗 UI 以后由 C 接管。
    auto refreshStatus = [this, statusLabel]() {
        const auto& player = battle_.getPlayer();
        const auto& turn = battle_.getTurnState();
        const auto& pile = battle_.getCardPile();

        std::string text = StringUtils::format(
            "Round: %d   HP: %d   Block: %d   Energy: %d\n"
            "Hand: %d   Draw: %d   Discard: %d   Exhaust: %d\n",
            turn.round,
            player.health,
            player.block,
            turn.energy,
            static_cast<int>(pile.getHand().size()),
            static_cast<int>(pile.getDrawPile().size()),
            static_cast<int>(pile.getDiscardPile().size()),
            static_cast<int>(pile.getExhaustPile().size()));

        text += "Hand IDs: ";
        for (const auto& id : pile.getHand()) {
            text += id + " ";
        }

        const auto& enemyStates = battle_.getEnemies();
        for (std::size_t i = 0; i < enemyStates.size(); ++i) {
            text += StringUtils::format(
                "\nEnemy %d: HP %d   Block %d",
                static_cast<int>(i + 1),
                enemyStates[i].health,
                enemyStates[i].block);
        }

        if (battle_.isFinished()) {
            text += battle_.getResult() ==
                    battle::BattleResult::PlayerWon
                ? "\nYOU WIN"
                : "\nYOU LOSE";
        }

        statusLabel->setString(text);
    };

    // 5. 打出第一张手牌，自动选择第一个存活敌人。
    auto playButton = MenuItemFont::create(
        "Play First Card",
        [this, refreshStatus](Ref*) {
            int targetIndex = -1;

            const auto& enemyStates = battle_.getEnemies();
            for (std::size_t i = 0; i < enemyStates.size(); ++i) {
                if (enemyStates[i].health > 0) {
                    targetIndex = static_cast<int>(i);
                    break;
                }
            }

            const auto result =
                battle_.playCardFromHand(0, targetIndex);

            CCLOG("Play result: %d",
                  static_cast<int>(result));

            refreshStatus();
        });

    playButton->setPosition(Vec2(
        origin.x + visibleSize.width / 2,
        origin.y + 110));

    // 6. 结束玩家回合，然后执行敌人行动。
    auto endTurnButton = MenuItemFont::create(
        "End Turn",
        [this, refreshStatus](Ref*) {
            if (battle_.endPlayerTurn()) {
                battle_.runEnemyTurn();
            }

            refreshStatus();
        });

    endTurnButton->setPosition(Vec2(
        origin.x + visibleSize.width / 2,
        origin.y + 65));

    // 7. 退出按钮。
    auto closeButton = MenuItemFont::create(
        "Exit",
        CC_CALLBACK_1(HelloWorld::menuCloseCallback, this));

    closeButton->setPosition(Vec2(
        origin.x + visibleSize.width - 50,
        origin.y + 25));

    auto menu = Menu::create(
        playButton,
        endTurnButton,
        closeButton,
        nullptr);

    menu->setPosition(Vec2::ZERO);
    addChild(menu, 10);

    refreshStatus();
    return true;
}

void HelloWorld::menuCloseCallback(Ref* sender)
{
    Director::getInstance()->end();
}