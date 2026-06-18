#ifndef AUTH_AUTHSTORE_H
#define AUTH_AUTHSTORE_H

#include <QByteArray>
#include <QString>

struct AuthUser
{
    QString username;
    QString email;
    QString displayName;
};

class AuthStore
{
public:
    bool hasAccounts() const;
    bool hasRememberedSession() const;
    AuthUser rememberedUser() const;

    bool registerUser(
        const QString &displayName,
        const QString &username,
        const QString &email,
        const QString &password,
        QString *errorMessage = nullptr) const;
    bool authenticate(
        const QString &identity,
        const QString &password,
        AuthUser *user,
        QString *errorMessage = nullptr) const;

    void rememberSession(const AuthUser &user, bool remember) const;
    void clearSession() const;

private:
    QString passwordHash(const QString &password, const QByteArray &salt) const;
};

#endif // AUTH_AUTHSTORE_H
