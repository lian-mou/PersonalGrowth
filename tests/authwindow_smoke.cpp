#include "auth/authwindow.h"

#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <iostream>

namespace {

bool require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

QPushButton *buttonWithText(QWidget &window, const QString &text)
{
    const auto buttons = window.findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QTemporaryDir settingsDirectory;
    if (!require(settingsDirectory.isValid(), "temporary settings directory is unavailable")) {
        return 1;
    }

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(
        QSettings::IniFormat,
        QSettings::UserScope,
        settingsDirectory.path());
    QSettings settings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
    settings.clear();
    settings.setValue(QStringLiteral("auth/session/remember"), true);
    settings.setValue(
        QStringLiteral("auth/session/username"),
        QStringLiteral("remembered_user"));
    settings.sync();
    qputenv("PERSONALGROWTH_AUTH_PREVIEW", "register");

    AuthWindow window;
    window.show();
    QTest::qWait(50);

    auto *registerUsername = window.findChild<QLineEdit *>(
        QStringLiteral("RegisterUsernameEdit"));
    auto *loginIdentity = window.findChild<QLineEdit *>(
        QStringLiteral("LoginIdentityEdit"));
    auto *email = window.findChild<QLineEdit *>(
        QStringLiteral("RegisterEmailEdit"));
    auto *nickname = window.findChild<QLineEdit *>(
        QStringLiteral("RegisterNameEdit"));
    auto *closeButton = window.findChild<QPushButton *>(
        QStringLiteral("AuthCloseButton"));
    auto *minimizeButton = window.findChild<QPushButton *>(
        QStringLiteral("AuthWindowButton"));
    auto *strengthBar = window.findChild<QWidget *>(
        QStringLiteral("PasswordStrengthBar"));

    bool passed = true;
    passed &= require(registerUsername != nullptr && registerUsername->isVisible(),
                      "registration page is not initially visible");
    passed &= require(loginIdentity != nullptr && !loginIdentity->isVisible(),
                      "login page is unexpectedly visible");
    passed &= require(loginIdentity != nullptr
                          && loginIdentity->text() == QStringLiteral("remembered_user"),
                      "remembered username was not prefilled");
    passed &= require(email != nullptr && email->placeholderText().contains(QStringLiteral("选填")),
                      "email is not marked optional");
    passed &= require(nickname != nullptr && nickname->placeholderText().contains(QStringLiteral("选填")),
                      "nickname is not marked optional");
    passed &= require(window.findChildren<QPushButton *>(
                          QStringLiteral("PasswordToggle")).size() == 3,
                      "password visibility controls are missing");
    passed &= require(strengthBar != nullptr && strengthBar->isVisible(),
                      "password strength chart is missing");
    passed &= require(closeButton != nullptr && closeButton->isVisible(),
                      "close button is missing");
    passed &= require(minimizeButton != nullptr && minimizeButton->isVisible(),
                      "minimize button is missing");

    QPushButton *loginSwitch = buttonWithText(window, QStringLiteral("返回登录"));
    passed &= require(loginSwitch != nullptr, "return-to-login button is missing");
    if (loginSwitch != nullptr) {
        loginSwitch->click();
        QTest::qWait(750);
        passed &= require(loginIdentity->isVisible(), "login page did not finish its transition");
        passed &= require(!registerUsername->isVisible(),
                          "registration page remained visible after transition");
        passed &= require(closeButton->isVisible() && minimizeButton->isVisible(),
                          "window controls disappeared after transition");
    }

    QPushButton *registerSwitch = buttonWithText(window, QStringLiteral("注册账号"));
    passed &= require(registerSwitch != nullptr, "register switch button is missing");
    if (registerSwitch != nullptr) {
        registerSwitch->click();
        QTest::qWait(750);
        passed &= require(registerUsername->isVisible(),
                          "registration page did not finish its transition");
        passed &= require(closeButton->isVisible() && minimizeButton->isVisible(),
                          "window controls disappeared on registration page");
    }

    return passed ? 0 : 1;
}
