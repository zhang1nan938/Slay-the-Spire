#pragma once

#include "cocos2d.h"

/// 战斗打击特效：斩击、火花、伤害数字、护盾波、屏幕闪白。
class BattleFx {
public:
    static void slash(cocos2d::Node* layer, const cocos2d::Vec2& pos, float angleDeg,
                      const cocos2d::Color3B& color, float scale = 1.0f);
    static void sparks(cocos2d::Node* layer, const cocos2d::Vec2& pos,
                       const cocos2d::Color3B& color, int count = 10);
    static void impact(cocos2d::Node* layer, const cocos2d::Vec2& pos,
                       const cocos2d::Color3B& color);
    static void damageNumber(cocos2d::Node* layer, const cocos2d::Vec2& pos, const std::string& text,
                             const cocos2d::Color3B& color, float fontSize = 30.0f);
    static void shieldPulse(cocos2d::Node* layer, const cocos2d::Vec2& pos,
                            const cocos2d::Color3B& color);
    static void ring(cocos2d::Node* layer, const cocos2d::Vec2& pos, const cocos2d::Color3B& color);
    static void screenFlash(cocos2d::Node* layer, const cocos2d::Size& size,
                            const cocos2d::Color4F& color);
};
