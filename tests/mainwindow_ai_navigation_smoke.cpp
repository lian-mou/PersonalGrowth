#include "mainwindow.h"
#include "pages/aicounselingpage.h"
#include "pages/personintroaiinsightpage.h"
#include "settings/settingsstore.h"
#include "ui/theme.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTimer>

#include <iostream>

namespace {

bool require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

QPushButton *findMenuButton(MainWindow &window, const QString &pageName)
{
    for (auto *button : window.findChildren<QPushButton *>(QStringLiteral("MenuButton"))) {
        if (button->property("pageName").toString() == pageName) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *findButtonByText(QWidget &root, const QString &text)
{
    for (auto *button : root.findChildren<QPushButton *>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

bool saveWidget(QWidget &widget, const QString &path)
{
    if (path.isEmpty()) {
        return true;
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    return widget.grab().save(path);
}

}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QTemporaryDir settingsDir;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    UiTheme::apply(application);

    SettingsState settings;
    settings.startPageIndex = 0;
    settings.profileName = QStringLiteral("测试用户");
    SettingsStore().save(settings);

    MainWindow window;
    window.resize(1180, 760);
    window.show();
    QApplication::processEvents();

    bool passed = true;
    auto *stack = window.findChild<QStackedWidget *>(QStringLiteral("PageStack"));
    passed &= require(stack != nullptr, "main window page stack was not created");

    auto *aiMenuButton = findMenuButton(window, QStringLiteral("AI心理辅导"));
    passed &= require(aiMenuButton != nullptr, "AI counseling menu button was not created");
    if (aiMenuButton != nullptr) {
        aiMenuButton->click();
        QApplication::processEvents();
    }
    passed &= require(
        stack != nullptr && qobject_cast<AiCounselingPage *>(stack->currentWidget()) != nullptr,
        "AI counseling menu did not open the AI counseling page");
    passed &= require(
        window.findChild<QPlainTextEdit *>(QStringLiteral("AiInputEdit")) != nullptr,
        "AI counseling page input was not reachable from main window");
    passed &= require(
        saveWidget(window, qEnvironmentVariable("PERSONALGROWTH_MAIN_AI_SCREENSHOT")),
        "main window AI screenshot failed");

    auto *personIntroButton = findMenuButton(window, QStringLiteral("个人说明书"));
    passed &= require(personIntroButton != nullptr, "person intro menu button was not created");
    if (personIntroButton != nullptr) {
        personIntroButton->click();
        QApplication::processEvents();
    }

    auto *insightTab = findButtonByText(window, QStringLiteral("AI深度解读"));
    passed &= require(insightTab != nullptr, "AI insight tab was not created");
    if (insightTab != nullptr) {
        insightTab->click();
        QApplication::processEvents();
    }

    auto *insightPage = window.findChild<PersonIntroAiInsightPage *>(
        QStringLiteral("PersonIntroAiInsightPage"));
    passed &= require(insightPage != nullptr, "AI insight page was not reachable from main window");
    passed &= require(
        insightPage == nullptr || insightPage->isVisible(),
        "AI insight tab did not open the AI insight page");

    QTimer::singleShot(0, &application, &QApplication::quit);
    application.exec();
    return passed ? 0 : 1;
}
