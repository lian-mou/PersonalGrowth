#include "theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QStringList>

namespace {

QString preferredUiFont()
{
    const QStringList availableFamilies = QFontDatabase::families();
    const QStringList candidates = {
        QStringLiteral("Microsoft YaHei UI"),
        QStringLiteral("Microsoft YaHei"),
        QStringLiteral("DengXian"),
        QStringLiteral("Noto Sans CJK SC"),
        QStringLiteral("Segoe UI")
    };

    for (const QString &candidate : candidates) {
        if (availableFamilies.contains(candidate, Qt::CaseInsensitive)) {
            return candidate;
        }
    }

    return QApplication::font().family();
}

}

void UiTheme::apply(QApplication &application)
{
    QFont font;
    font.setFamily(preferredUiFont());
    font.setPixelSize(13);
    font.setWeight(QFont::Normal);
    font.setHintingPreference(QFont::PreferFullHinting);
    font.setStyleStrategy(QFont::PreferAntialias);
    application.setFont(font);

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
}
