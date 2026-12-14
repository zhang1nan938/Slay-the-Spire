#include "ui/Art.h"

#include <algorithm>

USING_NS_CC;

namespace Art {

bool exists(const std::string& relativePath) {
    return FileUtils::getInstance()->isFileExist(relativePath);
}

Sprite* sprite(const std::string& relativePath) {
    if (!exists(relativePath)) {
        return nullptr;
    }
    return Sprite::create(relativePath);
}

Sprite* cover(const std::string& relativePath, const Size& area) {
    Sprite* sp = sprite(relativePath);
    if (sp == nullptr) {
        return nullptr;
    }
    const Size textureSize = sp->getContentSize();
    if (textureSize.width <= 0.0f || textureSize.height <= 0.0f) {
        return sp;
    }
    const float scale = std::max(area.width / textureSize.width, area.height / textureSize.height);
    sp->setScale(scale);
    sp->setPosition(Vec2(area.width * 0.5f, area.height * 0.5f));
    return sp;
}

}  // namespace Art
