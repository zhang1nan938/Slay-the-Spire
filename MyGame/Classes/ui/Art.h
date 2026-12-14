#pragma once

#include <string>

#include "cocos2d.h"

/**
 * 图片素材加载：文件存在就返回 Sprite，不存在返回 nullptr，
 * 调用方据此回退到程序化绘制，保证没有素材时也能跑。
 */
namespace Art {

bool exists(const std::string& relativePath);

cocos2d::Sprite* sprite(const std::string& relativePath);

/// 按"铺满"方式缩放并居中到 area（等比，超出部分裁掉）
cocos2d::Sprite* cover(const std::string& relativePath, const cocos2d::Size& area);

}  // namespace Art
