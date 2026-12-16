#pragma once

#include "cocos2d.h"

/**
 * 所有场景的基类：
 *  - 统一设计分辨率 1280x720（16:9），宽屏时整体水平居中（_offsetX）
 *  - 统一渐变背景（有图片素材时由子场景覆盖）
 *  - 进入场景时通知 SceneRouter，解除"切换中"标记
 */
class BaseScene : public cocos2d::Scene {
public:
    bool init() override;
    void onEnter() override;

protected:
    /// 把 1024x768 设计坐标转换成实际屏幕坐标（只处理水平偏移）
    cocos2d::Vec2 P(float x, float y) const;

    float offsetX() const { return _offsetX; }
    const cocos2d::Size& visibleSize() const { return _visible; }

    void addBackdrop();

    cocos2d::Size _visible;
    float _offsetX = 0.0f;
};
