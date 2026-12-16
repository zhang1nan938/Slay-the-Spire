

#include "HelloWorldScene.h"

// 模板自带的 SimpleAudioEngine 在本示例里没有实际使用；
// cocos2d-x 4.0 已移除该头文件，为了保证 3.17 / 4.0 两端都能编译，这里不引入。
#include "content/EntityDatabase.h"
#include "content/CardDatabase.h"
#include "battle/RunState.h"
USING_NS_CC;

Scene* HelloWorld::createScene()
{
    return HelloWorld::create();
}

// Print useful error message instead of segfaulting when files are not there.
static void problemLoading(const char* filename)
{
    printf("Error while loading: %s\n", filename);
    printf("Depending on how you compiled you might have to add 'Resources/' in front of filenames in HelloWorldScene.cpp\n");
}

// on "init" you need to initialize your instance
bool HelloWorld::init()
{
    //////////////////////////////
    // 1. super init first
    if ( !Scene::init() )
    {  
    return false;
    }
    battle::RunState run;
run.characterId = "milk_dragon";
run.maxHealth = 70;
run.playerHealth = 70;
run.deckCardIds = {
    "strike", "strike", "strike", "strike", "strike",
    "defend", "defend", "defend", "defend", "defend",
    "calm", "wrath"
};
run.relicIds = {"milk_egg"};

std::vector<battle::EntityDefinition> enemies = {
    {"slime_a", "Slime A", 30},
    {"slime_b", "Slime B", 30}
};

if (!battle_.start(run, enemies, 12345u)) {
    CCLOG("Battle start failed: check card IDs and definitions.");
    return false;
}

    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin = Director::getInstance()->getVisibleOrigin();

    /////////////////////////////
    // 2. add a menu item with "X" image, which is clicked to quit the program
    //    you may modify it.

    // add a "close" icon to exit the progress. it's an autorelease object
    auto closeItem = MenuItemImage::create(
                                           "CloseNormal.png",
                                           "CloseSelected.png",
                                           CC_CALLBACK_1(HelloWorld::menuCloseCallback, this));

    if (closeItem == nullptr ||
        closeItem->getContentSize().width <= 0 ||
        closeItem->getContentSize().height <= 0)
    {
        problemLoading("'CloseNormal.png' and 'CloseSelected.png'");
    }
    else
    {
        float x = origin.x + visibleSize.width - closeItem->getContentSize().width/2;
        float y = origin.y + closeItem->getContentSize().height/2;
        closeItem->setPosition(Vec2(x,y));
    }

    // create menu, it's an autorelease object
    auto menu = Menu::create(closeItem, NULL);
    menu->setPosition(Vec2::ZERO);
    this->addChild(menu, 1);

    /////////////////////////////
    // 3. add your codes below...

    // add a label shows "Hello World"
    // create and initialize a label

    auto label = Label::createWithTTF("Hello World", "fonts/Marker Felt.ttf", 24);
    if (label == nullptr)
    {
        problemLoading("'fonts/Marker Felt.ttf'");
    }
    else
    {
        // position the label on the center of the screen
        label->setPosition(Vec2(origin.x + visibleSize.width/2,
                                origin.y + visibleSize.height - label->getContentSize().height));

        // add the label as a child to this layer
        this->addChild(label, 1);
    }

    // add "HelloWorld" splash screen"
    auto sprite = Sprite::create("HelloWorld.png");
    if (sprite == nullptr)
    {
        problemLoading("'HelloWorld.png'");
    }
    else
    {
        // position the sprite on the center of the screen
        sprite->setPosition(Vec2(visibleSize.width/2 + origin.x, visibleSize.height/2 + origin.y));

        // add the sprite as a child to this layer
        this->addChild(sprite, 0);
    }
    auto playButton = MenuItemFont::create(
    "Play First Card", [this](Ref*) {
        // 第一张手牌；单体攻击默认选择第一个敌人。
        const auto result = battle_.playCardFromHand(0, 0);

        CCLOG("Play result: %d, energy: %d, hand: %d",
              static_cast<int>(result),
              battle_.getTurnState().energy,
              static_cast<int>(battle_.getCardPile().getHand().size()));
    });

playButton->setPosition(Vec2(
    origin.x + visibleSize.width / 2,
    origin.y + 100));

auto endTurnButton = MenuItemFont::create(
    "End Turn", [this](Ref*) {
        if (battle_.endPlayerTurn()) {
            battle_.runEnemyTurn();
        }

        CCLOG("Round: %d, player HP: %d, energy: %d",
              battle_.getTurnState().round,
              battle_.getPlayer().health,
              battle_.getTurnState().energy);
    });

endTurnButton->setPosition(Vec2(
    origin.x + visibleSize.width / 2,
    origin.y + 50));

auto battleMenu = Menu::create(playButton, endTurnButton, nullptr);
battleMenu->setPosition(Vec2::ZERO);
this->addChild(battleMenu, 10);
    return true;
}


void HelloWorld::menuCloseCallback(Ref* pSender)
{
    //Close the cocos2d-x game scene and quit the application
    Director::getInstance()->end();

    /*To navigate back to native iOS screen(if present) without quitting the application  ,do not use Director::getInstance()->end() as given above,instead trigger a custom event created in RootViewController.mm as below*/

    //EventCustom customEndEvent("game_scene_close_event");
    //_eventDispatcher->dispatchEvent(&customEndEvent);


}

