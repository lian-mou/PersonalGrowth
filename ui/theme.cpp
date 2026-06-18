#include "theme.h"
#include "settings/settingsstore.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QPalette>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QWidget>

namespace {

QColor accentForState(const SettingsState &state)
{
    if (state.appearanceIndex == 1) {
        return QColor(QStringLiteral("#477C91"));
    }
    if (state.appearanceIndex == 2) {
        return QColor(QStringLiteral("#76658A"));
    }
    if (state.appearanceIndex == 3) {
        const QColor custom(state.customAccentColor);
        if (custom.isValid()) {
            return custom;
        }
    }
    return QColor(QStringLiteral("#4A7C63"));
}

QColor textForState(const SettingsState &state)
{
    if (state.appearanceIndex == 1) {
        return QColor(QStringLiteral("#20343D"));
    }
    if (state.appearanceIndex == 2) {
        return QColor(QStringLiteral("#342C3D"));
    }
    if (state.appearanceIndex == 3) {
        const QColor custom(state.customTextColor);
        if (custom.isValid()) {
            return custom;
        }
    }
    return QColor(QStringLiteral("#24352B"));
}

// 按优先级选择系统已安装的中文 UI 字体，兼顾 Windows 和跨平台运行。
QString preferredUiFont()
{
    // 实现 families，完成该类对应的业务步骤。
    const QStringList availableFamilies = QFontDatabase::families();
    // 计算、读取或保存当前步骤所需的数据到 candidates。
    const QStringList candidates = {
        QStringLiteral("Microsoft YaHei UI"),
        QStringLiteral("Microsoft YaHei"),
        QStringLiteral("DengXian"),
        QStringLiteral("Noto Sans CJK SC"),
        QStringLiteral("Segoe UI")
    };

    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const QString &candidate : candidates) {
        // 判断“availableFamilies.contains(candidate, Qt::CaseInsensitive)”是否成立，成立时执行该分支。
        if (availableFamilies.contains(candidate, Qt::CaseInsensitive)) {
            // 将当前计算或创建结果返回给调用方。
            return candidate;
        }
    }

    // 将当前计算或创建结果返回给调用方。
    return QApplication::font().family();
}

}

void UiTheme::apply(QApplication &application)
{
    apply(application, SettingsStore().load());
}

void UiTheme::apply(QApplication &application, const SettingsState &state)
{
    // 从系统应用字体复制有效字号和 DPI 信息，避免空 QFont 的字号为 -1。
    QFont font = application.font();
    // 只替换字体族，其余系统字体指标保持有效。
    font.setFamily(preferredUiFont());
    // 使用稳定的 UI 像素字号，适配当前桌面设计基准。
    const int fontSizes[] = {12, 13, 15};
    const int sizeIndex = qBound(0, state.fontSizeIndex, 2);
    font.setPixelSize(fontSizes[sizeIndex]);
    // 计算或读取本步骤需要的 setWeight，供后续判断和界面更新使用。
    font.setWeight(QFont::Normal);
    // 计算或读取本步骤需要的 setHintingPreference，供后续判断和界面更新使用。
    font.setHintingPreference(QFont::PreferFullHinting);
    // 计算或读取本步骤需要的 setStyleStrategy，供后续判断和界面更新使用。
    font.setStyleStrategy(QFont::PreferAntialias);
    // 调用 setFont 设置控件属性，使其符合当前交互或视觉要求。
    application.setFont(font);
    QPalette palette = application.palette();
    palette.setColor(QPalette::Highlight, accentForState(state));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Text, textForState(state));
    palette.setColor(QPalette::WindowText, textForState(state));
    application.setPalette(palette);

    // 此处只定义全局基础规则，具体页面视觉由页面样式表负责。
    application.setStyleSheet(R"(
        QWidget {
            font-size: 13px;
        }

        QLabel {
            color: #4A5568;
        }

        QPushButton,
        QLineEdit,
        QPlainTextEdit,
        QDateEdit,
        QComboBox {
            font-size: 13px;
        }

        QLineEdit,
        QPlainTextEdit,
        QDateEdit,
        QComboBox {
            selection-background-color: #A8D5BA;
            selection-color: #24352B;
        }

        QToolTip {
            color: #24352B;
            background: #FFFFFF;
            border: 1px solid #C8E6C9;
            padding: 6px 8px;
            font-size: 12px;
        }
    )");

    // 页面原有 QSS 以森林绿令牌编写；保存原始样式后统一映射，
    // 让已经创建的首页、说明书、设置页和弹窗同时响应主题切换。
    for (QWidget *widget : QApplication::allWidgets()) {
        if (widget == nullptr || widget->styleSheet().isEmpty()) {
            continue;
        }
        QVariant baseStyle = widget->property("uiThemeBaseStyle");
        if (!baseStyle.isValid()) {
            baseStyle = widget->styleSheet();
            widget->setProperty("uiThemeBaseStyle", baseStyle);
        }
        widget->setStyleSheet(themedStyle(baseStyle.toString(), state));
    }
}

QString UiTheme::themedStyle(const QString &baseStyle, const SettingsState &state)
{
    const QColor accent = accentForState(state);
    const QColor ink = textForState(state);

    const auto mix = [](const QColor &first, const QColor &second, qreal ratio) {
        return QColor::fromRgbF(
            first.redF() * (1.0 - ratio) + second.redF() * ratio,
            first.greenF() * (1.0 - ratio) + second.greenF() * ratio,
            first.blueF() * (1.0 - ratio) + second.blueF() * ratio);
    };
    const QColor white(Qt::white);
    const QColor dark = mix(accent, QColor(Qt::black), 0.26);
    const QColor hover = mix(accent, QColor(Qt::black), 0.12);
    const QColor soft = mix(accent, white, 0.88);
    const QColor page = mix(accent, white, 0.94);
    const QColor border = mix(accent, white, 0.70);
    const QColor body = mix(ink, white, 0.24);
    const QColor muted = mix(ink, white, 0.42);

    QString themed = baseStyle;
    const QList<QPair<QString, QString>> replacements = {
        {QStringLiteral("#2D5A3D"), dark.name()},
        {QStringLiteral("#4A7C63"), accent.name()},
        {QStringLiteral("#3A7050"), hover.name()},
        {QStringLiteral("#E8F5E9"), soft.name()},
        {QStringLiteral("#F0F7F0"), page.name()},
        {QStringLiteral("#24352B"), ink.name()},
        {QStringLiteral("#263E2E"), ink.name()},
        {QStringLiteral("#294633"), dark.name()},
        {QStringLiteral("#2E4435"), ink.name()},
        {QStringLiteral("#24462F"), dark.name()},
        {QStringLiteral("#304C3A"), dark.name()},
        {QStringLiteral("#34473B"), ink.name()},
        {QStringLiteral("#35694C"), hover.name()},
        {QStringLiteral("#3D684D"), hover.name()},
        {QStringLiteral("#3D7052"), accent.name()},
        {QStringLiteral("#3D7A54"), accent.name()},
        {QStringLiteral("#2F6D48"), accent.name()},
        {QStringLiteral("#466050"), body.name()},
        {QStringLiteral("#4A5568"), body.name()},
        {QStringLiteral("#52675B"), body.name()},
        {QStringLiteral("#53675B"), body.name()},
        {QStringLiteral("#718078"), muted.name()},
        {QStringLiteral("#C8E6C9"), border.name()},
        {QStringLiteral("#BEDDC4"), border.name()},
        {QStringLiteral("#B8D8C0"), border.name()},
        {QStringLiteral("#D7E8DA"), mix(accent, white, 0.80).name()},
        {QStringLiteral("#E1ECE4"), mix(accent, white, 0.86).name()},
        {QStringLiteral("#EAF4EC"), mix(accent, white, 0.90).name()},
        {QStringLiteral("#E4F2E7"), mix(accent, white, 0.86).name()},
        {QStringLiteral("#E6F3E9"), mix(accent, white, 0.87).name()},
        {QStringLiteral("#EEF6F0"), mix(accent, white, 0.91).name()},
        {QStringLiteral("#F1F7F2"), mix(accent, white, 0.94).name()},
        {QStringLiteral("#F2F7F3"), mix(accent, white, 0.93).name()},
        {QStringLiteral("#EDF6EF"), mix(accent, white, 0.91).name()},
        {QStringLiteral("#F7FBF7"), mix(accent, white, 0.97).name()}
    };
    for (const auto &replacement : replacements) {
        themed.replace(replacement.first, replacement.second, Qt::CaseInsensitive);
    }

    // 业务页面中还存在若干不同明度的森林绿色。对未命中显式令牌、
    // 但色相属于绿色范围的颜色统一迁移到当前主色，保留原有明暗层级。
    const QRegularExpression colorPattern(QStringLiteral("#[0-9A-Fa-f]{6}"));
    QRegularExpressionMatchIterator matches = colorPattern.globalMatch(themed);
    QSet<QString> colors;
    while (matches.hasNext()) {
        colors.insert(matches.next().captured().toUpper());
    }
    for (const QString &sourceText : colors) {
        const QColor source(sourceText);
        float hue = 0.0F;
        float saturation = 0.0F;
        float lightness = 0.0F;
        source.getHslF(&hue, &saturation, &lightness);
        if (hue < 0.0 || hue < 0.18 || hue > 0.48 || saturation < 0.06) {
            continue;
        }

        float accentHue = 0.0F;
        float accentSaturation = 0.0F;
        float accentLightness = 0.0F;
        accent.getHslF(&accentHue, &accentSaturation, &accentLightness);
        QColor mapped;
        mapped.setHslF(
            accentHue,
            qBound(0.04, saturation * 0.55 + accentSaturation * 0.45, 1.0),
            lightness);
        themed.replace(sourceText, mapped.name(), Qt::CaseInsensitive);
    }
    return themed;
}
