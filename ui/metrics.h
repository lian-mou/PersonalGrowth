#ifndef UI_METRICS_H
#define UI_METRICS_H

// 全局布局尺寸令牌。
// 页面使用语义化常量而不是散落的魔法数字，便于统一调整视觉密度。

namespace UiMetrics {

// 基础间距阶梯，供不同信息密度的布局选择。
inline constexpr int Space2Xs = 4;  // 极小间距：图标和紧密文本。
inline constexpr int SpaceXs = 8;   // 小间距：同组控件内部。
inline constexpr int SpaceSm = 12;  // 常规小间距：表单行和按钮组。
inline constexpr int SpaceMd = 16;  // 中间距：卡片内部区块。
inline constexpr int SpaceLg = 24;  // 大间距：页面边距和主要区块。
inline constexpr int SpaceXl = 32;  // 超大间距：视觉章节分隔。
inline constexpr int Space2Xl = 48; // 最大间距：强调独立内容区域。

// 页面与卡片级语义尺寸。
inline constexpr int PageHorizontal = SpaceLg; // 页面左右安全边距。
inline constexpr int PageTop = 20;             // 页面顶部边距。
inline constexpr int PageBottom = SpaceLg;     // 页面底部边距。
inline constexpr int SectionGap = SpaceMd;     // 一级内容区间距。
inline constexpr int CardHorizontal = 20;      // 卡片内部左右留白。
inline constexpr int CardVertical = SpaceMd;   // 卡片内部上下留白。

}

#endif // UI_METRICS_H
