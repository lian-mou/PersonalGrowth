#include "pages/aicounselingpage.h"
#include "personintropage.h"
#include "ui/theme.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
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

    bool passed = true;

    AiCounselingPage counselingPage;
    counselingPage.resize(920, 640);
    counselingPage.show();
    passed &= require(
        counselingPage.findChild<QPlainTextEdit *>("AiInputEdit") != nullptr,
        "AI counseling input was not created");
    auto *input = counselingPage.findChild<QPlainTextEdit *>("AiInputEdit");
    input->setPlainText(QStringLiteral("我一直拖延，晚上又开始自责。"));
    QPushButton *sendButton = nullptr;
    for (auto *button : counselingPage.findChildren<QPushButton *>("AiPrimaryButton")) {
        if (button->text() == QStringLiteral("发送")) {
            sendButton = button;
            break;
        }
    }
    passed &= require(sendButton != nullptr, "AI counseling send button was not created");
    if (sendButton != nullptr) {
        sendButton->click();
        QApplication::processEvents();
    }
    const QJsonArray sessions = QJsonDocument::fromJson(QSettings(
        QStringLiteral("Sequence"),
        QStringLiteral("PersonalGrowthSystem")).value(
            QStringLiteral("ai/counseling/sessions")).toByteArray()).array();
    passed &= require(!sessions.isEmpty(), "AI counseling session was not saved");
    passed &= require(
        saveWidget(
            counselingPage,
            qEnvironmentVariable("PERSONALGROWTH_AI_COUNSELING_SCREENSHOT")),
        "AI counseling screenshot failed");

    PersonIntroPage introPage;
    introPage.resize(920, 640);
    introPage.show();
    bool aiTabFound = false;
    const auto buttons = introPage.findChildren<QPushButton *>();
    for (auto *button : buttons) {
        if (button->text() == QStringLiteral("AI深度解读")) {
            button->click();
            aiTabFound = true;
            break;
        }
    }
    passed &= require(aiTabFound, "AI insight tab was not created");
    passed &= require(
        introPage.findChild<QWidget *>("PersonIntroAiInsightPage") != nullptr,
        "AI insight page was not created");
    QPushButton *saveInsightButton = nullptr;
    for (auto *button : introPage.findChildren<QPushButton *>()) {
        if (button->text() == QStringLiteral("保存到成长记录")) {
            saveInsightButton = button;
            break;
        }
    }
    passed &= require(saveInsightButton != nullptr, "AI insight save button was not created");
    if (saveInsightButton != nullptr) {
        saveInsightButton->click();
        QApplication::processEvents();
    }
    const QJsonArray insightRecords = QJsonDocument::fromJson(QSettings(
        QStringLiteral("Sequence"),
        QStringLiteral("PersonalGrowthSystem")).value(
            QStringLiteral("growthRecords/aiInsights")).toByteArray()).array();
    passed &= require(!insightRecords.isEmpty(), "AI insight was not saved");
    passed &= require(
        saveWidget(
            introPage,
            qEnvironmentVariable("PERSONALGROWTH_AI_INSIGHT_SCREENSHOT")),
        "AI insight screenshot failed");

    QTimer::singleShot(0, &application, &QApplication::quit);
    application.exec();
    return passed ? 0 : 1;
}
