#include "auth/authstore.h"

#include <QCoreApplication>
#include <QSettings>
#include <QTemporaryDir>
#include <QUuid>

#include <iostream>

namespace {

bool require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

}

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    QTemporaryDir settingsDirectory;
    if (!require(settingsDirectory.isValid(), "temporary settings directory is unavailable")) {
        return 1;
    }

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(
        QSettings::IniFormat,
        QSettings::UserScope,
        settingsDirectory.path());
    QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem")).clear();

    AuthStore store;
    QString error;
    const QString suffix = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    const QString username = QStringLiteral("tester_%1").arg(suffix);
    const QString email = QStringLiteral("%1@example.com").arg(username);
    if (!require(store.registerUser(
            QStringLiteral("测试用户"),
            username,
            email,
            QStringLiteral("Growth2026"),
            &error), error.toLocal8Bit().constData())) {
        return 1;
    }

    if (!require(store.hasAccounts(), "registered account was not persisted")
        || !require(!store.registerUser(
            QStringLiteral("另一位用户"),
            username,
            QStringLiteral("other_%1@example.com").arg(suffix),
            QStringLiteral("Growth2026"),
            &error), "duplicate username was accepted")) {
        return 1;
    }

    AuthUser user;
    if (!require(!store.authenticate(
            email,
            QStringLiteral("wrong-password"),
            &user,
            &error), "incorrect password was accepted")
        || !require(store.authenticate(
            username.toUpper(),
            QStringLiteral("Growth2026"),
            &user,
            &error), error.toLocal8Bit().constData())
        || !require(user.displayName == QStringLiteral("测试用户"), "authenticated profile is incorrect")) {
        return 1;
    }

    store.rememberSession(user, true);
    if (!require(store.hasRememberedSession(), "remembered session was not persisted")
        || !require(store.rememberedUser().username == username,
                    "remembered user is incorrect")) {
        return 1;
    }
    store.clearSession();
    if (!require(!store.hasRememberedSession(), "session was not cleared")) {
        return 1;
    }

    const QString localUsername = QStringLiteral("local_%1").arg(suffix);
    if (!require(store.registerUser(
            QString(),
            localUsername,
            QString(),
            QStringLiteral("Local2026"),
            &error), "optional nickname or email was rejected")) {
        return 1;
    }
    if (!require(store.authenticate(
            localUsername,
            QStringLiteral("Local2026"),
            &user,
            &error), "username-only account could not log in")
        || !require(user.displayName == localUsername,
                    "empty nickname did not fall back to username")
        || !require(user.email.isEmpty(), "optional email was not stored as empty")) {
        return 1;
    }
    return 0;
}
