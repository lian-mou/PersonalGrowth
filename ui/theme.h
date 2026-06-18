#ifndef UI_THEME_H
#define UI_THEME_H

// 应用级主题入口：统一设置中文字体回退链和基础控件样式。

class QApplication;
class QString;
struct SettingsState;

namespace UiTheme {

/// 在创建业务窗口前设置字体回退链和应用级基础 QSS。
void apply(QApplication &application);
/// 按当前设置即时更新字体、选择色和系统配色提示。
void apply(QApplication &application, const SettingsState &state);
/// 将项目原始森林绿样式映射为当前主题令牌。
QString themedStyle(const QString &baseStyle, const SettingsState &state);

}

#endif // UI_THEME_H
