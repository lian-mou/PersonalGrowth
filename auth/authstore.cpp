#include "authstore.h"

#include "database/mysqlconnection.h"

#include <QCryptographicHash>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace {

QSettings applicationSettings()
{
    return QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
}

QString normalized(const QString &value)
{
    return value.trimmed().toLower();
}

void setError(QString *target, const QString &message)
{
    if (target != nullptr) {
        *target = message;
    }
}

}

bool AuthStore::hasAccounts() const
{
    QString databaseError;
    const QSqlDatabase database = MySqlConnection::database(&databaseError);
    if (!database.isValid() || !database.isOpen()) {
        return false;
    }

    QSqlQuery query(database);
    return query.exec(QStringLiteral(
               "SELECT 1 FROM users WHERE status <> 'deleted' LIMIT 1"))
        && query.next();
}

bool AuthStore::hasRememberedSession() const
{
    const QSettings settings = applicationSettings();
    return settings.value(QStringLiteral("auth/session/remember"), false).toBool()
        && !settings.value(QStringLiteral("auth/session/username")).toString().isEmpty();
}

AuthUser AuthStore::rememberedUser() const
{
    const QSettings settings = applicationSettings();
    if (!settings.value(QStringLiteral("auth/session/remember"), false).toBool()) {
        return {};
    }

    return {
        settings.value(QStringLiteral("auth/session/username")).toString(),
        settings.value(QStringLiteral("auth/session/email")).toString(),
        settings.value(QStringLiteral("auth/session/displayName")).toString()
    };
}

bool AuthStore::registerUser(
    const QString &displayName,
    const QString &username,
    const QString &email,
    const QString &password,
    QString *errorMessage) const
{
    const QString cleanUsername = normalized(username);
    const QString cleanEmail = normalized(email);
    const QString cleanName = displayName.trimmed().isEmpty()
        ? cleanUsername
        : displayName.trimmed();
    const QRegularExpression usernamePattern(QStringLiteral("^[a-zA-Z0-9_]{3,20}$"));
    const QRegularExpression emailPattern(
        QStringLiteral("^[A-Za-z0-9.!#$%&'*+/=?^_`{|}~-]+@[A-Za-z0-9-]+(?:\\.[A-Za-z0-9-]+)+$"));

    if (cleanName.size() > 24) {
        setError(errorMessage, QStringLiteral("显示昵称最多填写 24 个字符。"));
        return false;
    }
    if (!usernamePattern.match(cleanUsername).hasMatch()) {
        setError(errorMessage, QStringLiteral("用户名需为 3 到 20 位字母、数字或下划线。"));
        return false;
    }
    if (!cleanEmail.isEmpty() && !emailPattern.match(cleanEmail).hasMatch()) {
        setError(errorMessage, QStringLiteral("邮箱格式不正确，也可以暂时不填写。"));
        return false;
    }
    if (password.size() < 8
        || !password.contains(QRegularExpression(QStringLiteral("[A-Za-z]")))
        || !password.contains(QRegularExpression(QStringLiteral("[0-9]")))) {
        setError(errorMessage, QStringLiteral("密码至少 8 位，并同时包含字母和数字。"));
        return false;
    }

    QString databaseError;
    const QSqlDatabase database = MySqlConnection::database(&databaseError);
    if (!database.isValid() || !database.isOpen()) {
        setError(errorMessage, databaseError);
        return false;
    }

    QSqlQuery duplicateQuery(database);
    duplicateQuery.prepare(QStringLiteral(
        "SELECT username, email FROM users "
        "WHERE username = :username OR (:has_email = 1 AND email = :email) LIMIT 1"));
    duplicateQuery.bindValue(QStringLiteral(":username"), cleanUsername);
    duplicateQuery.bindValue(QStringLiteral(":has_email"), cleanEmail.isEmpty() ? 0 : 1);
    duplicateQuery.bindValue(QStringLiteral(":email"), cleanEmail);
    if (!duplicateQuery.exec()) {
        setError(
            errorMessage,
            QStringLiteral("检查账户时数据库出错：%1").arg(duplicateQuery.lastError().text()));
        return false;
    }
    if (duplicateQuery.next()) {
        if (normalized(duplicateQuery.value(QStringLiteral("username")).toString())
            == cleanUsername) {
            setError(errorMessage, QStringLiteral("这个用户名已经被使用。"));
        } else {
            setError(errorMessage, QStringLiteral("这个邮箱已经注册。"));
        }
        return false;
    }

    QByteArray salt(24, Qt::Uninitialized);
    for (char &byte : salt) {
        byte = static_cast<char>(QRandomGenerator::global()->generate() & 0xff);
    }

    QSqlQuery insertQuery(database);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO users "
        "(public_id, username, email, display_name, password_salt, password_hash) "
        "VALUES (:public_id, :username, :email, :display_name, :salt, :password_hash)"));
    insertQuery.bindValue(
        QStringLiteral(":public_id"),
        QUuid::createUuid().toString(QUuid::WithoutBraces));
    insertQuery.bindValue(QStringLiteral(":username"), cleanUsername);
    insertQuery.bindValue(
        QStringLiteral(":email"),
        cleanEmail.isEmpty() ? QVariant() : QVariant(cleanEmail));
    insertQuery.bindValue(QStringLiteral(":display_name"), cleanName);
    insertQuery.bindValue(QStringLiteral(":salt"), salt);
    insertQuery.bindValue(QStringLiteral(":password_hash"), passwordHash(password, salt));
    if (!insertQuery.exec()) {
        setError(
            errorMessage,
            QStringLiteral("创建账户失败：%1").arg(insertQuery.lastError().text()));
        return false;
    }

    return true;
}

bool AuthStore::authenticate(
    const QString &identity,
    const QString &password,
    AuthUser *user,
    QString *errorMessage) const
{
    const QString cleanIdentity = normalized(identity);
    QString databaseError;
    const QSqlDatabase database = MySqlConnection::database(&databaseError);
    if (!database.isValid() || !database.isOpen()) {
        setError(errorMessage, databaseError);
        return false;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT id, username, email, display_name, password_salt, password_hash, status "
        "FROM users WHERE username = :identity OR email = :identity LIMIT 1"));
    query.bindValue(QStringLiteral(":identity"), cleanIdentity);
    if (!query.exec()) {
        setError(
            errorMessage,
            QStringLiteral("登录查询失败：%1").arg(query.lastError().text()));
        return false;
    }
    if (!query.next()) {
        setError(errorMessage, QStringLiteral("未找到这个用户名或邮箱。"));
        return false;
    }
    if (query.value(QStringLiteral("status")).toString() != QStringLiteral("active")) {
        setError(errorMessage, QStringLiteral("当前账户不可用，请联系管理员。"));
        return false;
    }

    const QByteArray salt = query.value(QStringLiteral("password_salt")).toByteArray();
    const QString expected = query.value(QStringLiteral("password_hash")).toString();
    if (expected != passwordHash(password, salt)) {
        setError(errorMessage, QStringLiteral("密码不正确，请重新输入。"));
        return false;
    }

    if (user != nullptr) {
        *user = {
            query.value(QStringLiteral("username")).toString(),
            query.value(QStringLiteral("email")).toString(),
            query.value(QStringLiteral("display_name")).toString()
        };
    }

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE users SET last_login_at = CURRENT_TIMESTAMP WHERE id = :id"));
    updateQuery.bindValue(QStringLiteral(":id"), query.value(QStringLiteral("id")));
    updateQuery.exec();
    return true;
}

void AuthStore::rememberSession(const AuthUser &user, bool remember) const
{
    QSettings settings = applicationSettings();
    settings.setValue(QStringLiteral("auth/session/remember"), remember);
    if (remember) {
        settings.setValue(QStringLiteral("auth/session/username"), user.username);
        settings.setValue(QStringLiteral("auth/session/email"), user.email);
        settings.setValue(QStringLiteral("auth/session/displayName"), user.displayName);
    } else {
        settings.remove(QStringLiteral("auth/session/username"));
        settings.remove(QStringLiteral("auth/session/email"));
        settings.remove(QStringLiteral("auth/session/displayName"));
    }
    settings.sync();
}

void AuthStore::clearSession() const
{
    QSettings settings = applicationSettings();
    settings.remove(QStringLiteral("auth/session"));
    settings.sync();
}

QString AuthStore::passwordHash(const QString &password, const QByteArray &salt) const
{
    const QByteArray digest = QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256,
        password.toUtf8(),
        salt,
        210000,
        32);
    return QString::fromLatin1(digest.toHex());
}
