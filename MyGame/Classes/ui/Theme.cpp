#include "ui/Theme.h"

#include <algorithm>
#include <cmath>

USING_NS_CC;

namespace Theme {

const Color4F BG_TOP(0.055f, 0.063f, 0.086f, 1.0f);
const Color4F BG_BOTTOM(0.086f, 0.098f, 0.129f, 1.0f);
const Color4F PANEL(0.110f, 0.129f, 0.169f, 1.0f);
const Color4F PANEL_LIGHT(0.152f, 0.176f, 0.227f, 1.0f);
const Color4F BORDER(0.220f, 0.251f, 0.314f, 1.0f);
const Color4F GOLD(0.851f, 0.651f, 0.341f, 1.0f);
const Color4F GOLD_LIGHT(0.965f, 0.804f, 0.478f, 1.0f);
const Color4F TEXT_MAIN(0.910f, 0.898f, 0.878f, 1.0f);
const Color4F TEXT_DIM(0.600f, 0.639f, 0.702f, 1.0f);
const Color4F TEXT_FAINT(0.396f, 0.427f, 0.478f, 1.0f);
const Color4F HP(0.788f, 0.310f, 0.310f, 1.0f);
const Color4F BLOCK(0.435f, 0.659f, 0.863f, 1.0f);
const Color4F POISON(0.498f, 0.749f, 0.416f, 1.0f);
const Color4F ATTACK(0.710f, 0.337f, 0.251f, 1.0f);
const Color4F SKILL(0.247f, 0.435f, 0.659f, 1.0f);
const Color4F POWER(0.478f, 0.369f, 0.659f, 1.0f);
const Color4F DANGER(0.878f, 0.424f, 0.424f, 1.0f);

const char* fontPath() {
    return "fonts/NotoSansSC-Regular.otf";
}

Label* label(const std::string& text, float size, const Color4F& color) {
    auto label = Label::createWithTTF(text, fontPath(), size);
    if (label == nullptr) {
        label = Label::createWithSystemFont(text, "Microsoft YaHei", size);
    }
    label->setColor(Color3B(static_cast<GLubyte>(color.r * 255.0f),
                            static_cast<GLubyte>(color.g * 255.0f),
                            static_cast<GLubyte>(color.b * 255.0f)));
    label->setOpacity(static_cast<GLubyte>(color.a * 255.0f));
    return label;
}

Label* labelOutline(const std::string& text,
                    float size,
                    const Color4F& color,
                    const Color4F& outlineColor,
                    int outlineSize) {
    auto label = Theme::label(text, size, color);
    label->enableOutline(Color4B(static_cast<GLubyte>(outlineColor.r * 255.0f),
                                 static_cast<GLubyte>(outlineColor.g * 255.0f),
                                 static_cast<GLubyte>(outlineColor.b * 255.0f),
                                 static_cast<GLubyte>(outlineColor.a * 255.0f)),
                         outlineSize);
    return label;
}

void drawRoundedRect(DrawNode* dn,
                     const Rect& rect,
                     float radius,
                     const Color4F& fill) {
    const float maxRadius = std::min(rect.size.width, rect.size.height) * 0.5f;
    const float r = std::max(0.0f, std::min(radius, maxRadius));
    const Vec2 origin = rect.origin;
    const float maxX = rect.getMaxX();
    const float maxY = rect.getMaxY();

    if (r <= 0.0f) {
        dn->drawSolidRect(Vec2(origin.x, origin.y), Vec2(maxX, maxY), fill);
        return;
    }

    dn->drawSolidRect(Vec2(origin.x + r, origin.y), Vec2(maxX - r, maxY), fill);
    dn->drawSolidRect(Vec2(origin.x, origin.y + r), Vec2(maxX, maxY - r), fill);
    dn->drawSolidCircle(Vec2(origin.x + r, origin.y + r), r, 0.0f, 24, fill);
    dn->drawSolidCircle(Vec2(maxX - r, origin.y + r), r, 0.0f, 24, fill);
    dn->drawSolidCircle(Vec2(origin.x + r, maxY - r), r, 0.0f, 24, fill);
    dn->drawSolidCircle(Vec2(maxX - r, maxY - r), r, 0.0f, 24, fill);
}

void drawRoundedBorder(DrawNode* dn,
                       const Rect& rect,
                       float radius,
                       const Color4F& color,
                       float width) {
    const float maxRadius = std::min(rect.size.width, rect.size.height) * 0.5f;
    const float r = std::max(0.0f, std::min(radius, maxRadius));
    const Vec2 origin = rect.origin;
    const float maxX = rect.getMaxX();
    const float maxY = rect.getMaxY();

    if (r <= 0.0f) {
        dn->drawSolidRect(Vec2(origin.x, origin.y), Vec2(maxX, origin.y + width), color);
        return;
    }

    // 四条直边（width 用少量平行线近似）
    const int lines = std::max(1, static_cast<int>(width));
    for (int i = 0; i < lines; ++i) {
        const float offset = static_cast<float>(i) - (lines - 1) * 0.5f;
        dn->drawLine(Vec2(origin.x + r, origin.y + offset), Vec2(maxX - r, origin.y + offset), color);
        dn->drawLine(Vec2(origin.x + r, maxY - offset), Vec2(maxX - r, maxY - offset), color);
        dn->drawLine(Vec2(origin.x + offset, origin.y + r), Vec2(origin.x + offset, maxY - r), color);
        dn->drawLine(Vec2(maxX - offset, origin.y + r), Vec2(maxX - offset, maxY - r), color);
    }

    // 四个圆角
    const float pi = 3.14159265358979323846f;
    const int segments = 8;
    const Vec2 corners[4] = {
        Vec2(origin.x + r, origin.y + r),
        Vec2(maxX - r, origin.y + r),
        Vec2(origin.x + r, maxY - r),
        Vec2(maxX - r, maxY - r)
    };
    const float startAngle[4] = { pi, -pi * 0.5f, pi * 0.5f, 0.0f };
    for (int c = 0; c < 4; ++c) {
        Vec2 prev(corners[c].x + r * cosf(startAngle[c]),
                  corners[c].y + r * sinf(startAngle[c]));
        for (int s = 1; s <= segments; ++s) {
            const float a = startAngle[c] + (pi * 0.5f) * s / segments;
            const Vec2 cur(corners[c].x + r * cosf(a), corners[c].y + r * sinf(a));
            dn->drawLine(prev, cur, color);
            prev = cur;
        }
    }
}

Node* panel(const Size& size,
            float radius,
            const Color4F& fill,
            const Color4F& border,
            float borderWidth) {
    Node* node = Node::create();
    node->setContentSize(size);

    DrawNode* dn = DrawNode::create();
    const Rect outer(-size.width * 0.5f, -size.height * 0.5f, size.width, size.height);
    if (borderWidth > 0.0f) {
        drawRoundedRect(dn, outer, radius, border);
        const Rect inner(outer.origin.x + borderWidth,
                         outer.origin.y + borderWidth,
                         size.width - borderWidth * 2.0f,
                         size.height - borderWidth * 2.0f);
        drawRoundedRect(dn, inner, std::max(0.0f, radius - borderWidth), fill);
    } else {
        drawRoundedRect(dn, outer, radius, fill);
    }
    node->addChild(dn);
    return node;
}

void drawGradient(DrawNode* dn,
                  const Rect& rect,
                  const Color4F& bottom,
                  const Color4F& top,
                  int strips) {
    const int count = std::max(1, strips);
    const float stripHeight = rect.size.height / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(count);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(count);
        const Color4F color = mix(bottom, top, (t0 + t1) * 0.5f);
        dn->drawSolidRect(Vec2(rect.origin.x, rect.origin.y + stripHeight * i),
                          Vec2(rect.getMaxX(), rect.origin.y + stripHeight * (i + 1)),
                          color);
    }
}

void drawHorizontalGradient(DrawNode* dn,
                            const Rect& rect,
                            const Color4F& left,
                            const Color4F& right,
                            int strips) {
    const int count = std::max(1, strips);
    const float stripWidth = rect.size.width / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(count);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(count);
        const Color4F color = mix(left, right, (t0 + t1) * 0.5f);
        dn->drawSolidRect(Vec2(rect.origin.x + stripWidth * i, rect.origin.y),
                          Vec2(rect.origin.x + stripWidth * (i + 1), rect.getMaxY()),
                          color);
    }
}

void drawDashedLine(DrawNode* dn,
                    const Vec2& from,
                    const Vec2& to,
                    float dash,
                    float gap,
                    float width,
                    const Color4F& color) {
    Vec2 dir = to - from;
    const float length = dir.length();
    if (length <= 0.001f) {
        return;
    }
    dir = dir / length;
    const Vec2 normal(-dir.y, dir.x);
    const int lines = std::max(1, static_cast<int>(width));
    float cursor = 0.0f;
    while (cursor < length) {
        const float end = std::min(length, cursor + std::max(1.0f, dash));
        for (int i = 0; i < lines; ++i) {
            const float offset = static_cast<float>(i) - (lines - 1) * 0.5f;
            const Vec2 shift = normal * offset;
            dn->drawLine(from + dir * cursor + shift, from + dir * end + shift, color);
        }
        cursor = end + std::max(1.0f, gap);
    }
}

void drawDashedCircle(DrawNode* dn,
                      const Vec2& center,
                      float radius,
                      int dashCount,
                      float dashRatio,
                      float width,
                      const Color4F& color) {
    const int count = std::max(4, dashCount);
    const float step = 2.0f * 3.14159265358979323846f / static_cast<float>(count);
    const int segPerDash = std::max(2, static_cast<int>(6.0f * dashRatio) + 1);
    const int lines = std::max(1, static_cast<int>(width));
    for (int i = 0; i < count; ++i) {
        const float start = step * static_cast<float>(i);
        const float end = start + step * dashRatio;
        for (int s = 0; s < segPerDash; ++s) {
            const float a0 = start + (end - start) * static_cast<float>(s) / static_cast<float>(segPerDash);
            const float a1 = start + (end - start) * static_cast<float>(s + 1) / static_cast<float>(segPerDash);
            for (int li = 0; li < lines; ++li) {
                const float rr = radius + static_cast<float>(li) - (lines - 1) * 0.5f;
                const Vec2 p0(center.x + rr * cosf(a0), center.y + rr * sinf(a0));
                const Vec2 p1(center.x + rr * cosf(a1), center.y + rr * sinf(a1));
                dn->drawLine(p0, p1, color);
            }
        }
    }
}

void drawRing(DrawNode* dn,
              const Vec2& center,
              float radius,
              float thickness,
              const Color4F& color,
              const Color4F& innerColor) {
    dn->drawSolidCircle(center, radius, 0.0f, 48, color);
    dn->drawSolidCircle(center, std::max(0.0f, radius - thickness), 0.0f, 48, innerColor);
}

Color4F mix(const Color4F& a, const Color4F& b, float t) {
    const float k = std::max(0.0f, std::min(1.0f, t));
    return Color4F(a.r + (b.r - a.r) * k,
                   a.g + (b.g - a.g) * k,
                   a.b + (b.b - a.b) * k,
                   a.a + (b.a - a.a) * k);
}

Color4F withAlpha(const Color4F& color, float alpha) {
    return Color4F(color.r, color.g, color.b, std::max(0.0f, std::min(1.0f, alpha)));
}

}  // namespace Theme
