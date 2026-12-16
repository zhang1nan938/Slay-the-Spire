#pragma once

#include <string>

#include "cocos2d.h"

/**
 * 底部居中的轻提示，比如"能量不足""该功能尚未接入"。
 * 同一父节点下只会存在一条，后出现的顶掉前一条。
 */
class Toast {
public:
    static void show(cocos2d::Node* parent, const std::string& text, float seconds = 1.8f);
};
