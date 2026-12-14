#pragma once

#include "cocos2d.h"

/**
 * 全局视觉常量与绘制工具。
 * 只放"颜色 / 字体 / 画板子"这类与玩法无关的东西，界面类共用一个风格。
 */
namespace Theme {

// ---- 基础色板 ----
extern const cocos2d::Color4F BG_TOP;        // 渐变顶部（更深）
extern const cocos2d::Color4F BG_BOTTOM;     // 渐变底部
extern const cocos2d::Color4F PANEL;         // 面板底色
extern const cocos2d::Color4F PANEL_LIGHT;   // 面板高亮/悬停
extern const cocos2d::Color4F BORDER;        // 描边
extern const cocos2d::Color4F GOLD;          // 主强调色
extern const cocos2d::Color4F GOLD_LIGHT;    // 强调色高亮
extern const cocos2d::Color4F TEXT_MAIN;    // 正文
extern const cocos2d::Color4F TEXT_DIM;      // 次要文字
extern const cocos2d::Color4F TEXT_FAINT;    // 更弱的说明文字
extern const cocos2d::Color4F HP;            // 生命
extern const cocos2d::Color4F BLOCK;         // 护甲
extern const cocos2d::Color4F POISON;        // 中毒
extern const cocos2d::Color4F ATTACK;        // 攻击牌
extern const cocos2d::Color4F SKILL;         // 技能牌
extern const cocos2d::Color4F POWER;         // 能力牌
extern const cocos2d::Color4F DANGER;        // 危险/失败

// ---- 字体 ----
const char* fontPath();

// ---- 常用控件 ----
cocos2d::Label* label(const std::string& text,
                      float size,
                      const cocos2d::Color4F& color);

cocos2d::Label* labelOutline(const std::string& text,
                             float size,
                             const cocos2d::Color4F& color,
                             const cocos2d::Color4F& outlineColor,
                             int outlineSize = 2);

/// 圆角面板，返回的 Node 锚点为 (0.5,0.5)，position 即面板中心。
cocos2d::Node* panel(const cocos2d::Size& size,
                     float radius,
                     const cocos2d::Color4F& fill,
                     const cocos2d::Color4F& border,
                     float borderWidth = 0.0f);

// ---- 绘制工具 ----
void drawRoundedRect(cocos2d::DrawNode* dn,
                     const cocos2d::Rect& rect,
                     float radius,
                     const cocos2d::Color4F& fill);

void drawRoundedBorder(cocos2d::DrawNode* dn,
                       const cocos2d::Rect& rect,
                       float radius,
                       const cocos2d::Color4F& color,
                       float width);

/// 用横向色带拼出竖直渐变，strips 越大越平滑。
void drawGradient(cocos2d::DrawNode* dn,
                  const cocos2d::Rect& rect,
                  const cocos2d::Color4F& bottom,
                  const cocos2d::Color4F& top,
                  int strips = 32);

void drawHorizontalGradient(cocos2d::DrawNode* dn,
                            const cocos2d::Rect& rect,
                            const cocos2d::Color4F& left,
                            const cocos2d::Color4F& right,
                            int strips = 32);

void drawDashedLine(cocos2d::DrawNode* dn,
                    const cocos2d::Vec2& from,
                    const cocos2d::Vec2& to,
                    float dash,
                    float gap,
                    float width,
                    const cocos2d::Color4F& color);

void drawDashedCircle(cocos2d::DrawNode* dn,
                      const cocos2d::Vec2& center,
                      float radius,
                      int dashCount,
                      float dashRatio,
                      float width,
                      const cocos2d::Color4F& color);

/// 圆环：外圈实心 + 内圈盖底色，避免 DrawNode 没有线宽的问题。
void drawRing(cocos2d::DrawNode* dn,
              const cocos2d::Vec2& center,
              float radius,
              float thickness,
              const cocos2d::Color4F& color,
              const cocos2d::Color4F& innerColor);

cocos2d::Color4F mix(const cocos2d::Color4F& a,
                     const cocos2d::Color4F& b,
                     float t);

cocos2d::Color4F withAlpha(const cocos2d::Color4F& color, float alpha);

}  // namespace Theme
