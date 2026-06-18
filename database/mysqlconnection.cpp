#include "mysqlconnection.h"

#include <QSqlError>
#include <QSqlQuery>

namespace {

QString environmentValue(const char *name, const QString &fallback)
{
    const QString value = qEnvironmentVariable(name).trimmed();
    return value.isEmpty() ? fallback : value;
}

void setError(QString *target, const QString &message)
{
    if (target != nullptr) {
        *target = message;
    }
}

}

QString MySqlConnection::connectionName()
{
    return QStringLiteral("personal_growth_system");
}

void MySqlConnection::configure(QSqlDatabase &database, bool selectDatabase)
{
    database.setHostName(environmentValue("PERSONALGROWTH_DB_HOST", QStringLiteral("localhost")));
    database.setPort(environmentValue("PERSONALGROWTH_DB_PORT", QStringLiteral("3306")).toInt());
    database.setUserName(environmentValue("PERSONALGROWTH_DB_USER", QStringLiteral("root")));
    database.setPassword(environmentValue("PERSONALGROWTH_DB_PASSWORD", QStringLiteral("Lx20051013!")));
    database.setDatabaseName(selectDatabase
        ? environmentValue("PERSONALGROWTH_DB_NAME", QStringLiteral("personal_growth"))
        : QString());
    database.setConnectOptions(QStringLiteral("MYSQL_OPT_CONNECT_TIMEOUT=5"));
}

bool MySqlConnection::initialize(QString *errorMessage)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QMYSQL"))) {
        setError(errorMessage, QStringLiteral("未找到 Qt MySQL 驱动 QMYSQL。"));
        return false;
    }

    QSqlDatabase database;
    if (QSqlDatabase::contains(connectionName())) {
        database = QSqlDatabase::database(connectionName(), false);
    } else {
        database = QSqlDatabase::addDatabase(QStringLiteral("QMYSQL"), connectionName());
    }

    configure(database, false);
    if (!database.open()) {
        setError(
            errorMessage,
            QStringLiteral("无法连接 MySQL：%1").arg(database.lastError().text()));
        return false;
    }

    const QString databaseName = environmentValue(
        "PERSONALGROWTH_DB_NAME", QStringLiteral("personal_growth"));
    QSqlQuery query(database);
    if (!query.exec(QStringLiteral(
            "CREATE DATABASE IF NOT EXISTS `%1` "
            "CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci").arg(databaseName))) {
        setError(
            errorMessage,
            QStringLiteral("无法创建数据库：%1").arg(query.lastError().text()));
        database.close();
        return false;
    }

    database.close();
    configure(database, true);
    if (!database.open()) {
        setError(
            errorMessage,
            QStringLiteral("无法打开项目数据库：%1").arg(database.lastError().text()));
        return false;
    }

    const QString createUsers = QStringLiteral(R"(
        CREATE TABLE IF NOT EXISTS users (
            id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
            public_id CHAR(36) NOT NULL,
            username VARCHAR(20) NOT NULL,
            email VARCHAR(254) NULL,
            display_name VARCHAR(24) NOT NULL,
            password_salt VARBINARY(24) NOT NULL,
            password_hash CHAR(64) NOT NULL,
            status ENUM('active', 'locked', 'deleted') NOT NULL DEFAULT 'active',
            last_login_at DATETIME NULL,
            created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
                ON UPDATE CURRENT_TIMESTAMP,
            PRIMARY KEY (id),
            UNIQUE KEY uk_users_public_id (public_id),
            UNIQUE KEY uk_users_username (username),
            UNIQUE KEY uk_users_email (email),
            KEY idx_users_status (status)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci
    )");
    if (!query.exec(createUsers)) {
        setError(
            errorMessage,
            QStringLiteral("无法初始化用户表：%1").arg(query.lastError().text()));
        return false;
    }

    return true;
}

QSqlDatabase MySqlConnection::database(QString *errorMessage)
{
    if (!initialize(errorMessage)) {
        return {};
    }
    return QSqlDatabase::database(connectionName());
}
