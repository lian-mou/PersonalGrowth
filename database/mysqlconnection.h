#ifndef DATABASE_MYSQLCONNECTION_H
#define DATABASE_MYSQLCONNECTION_H

#include <QSqlDatabase>
#include <QString>

class MySqlConnection
{
public:
    static QSqlDatabase database(QString *errorMessage = nullptr);
    static bool initialize(QString *errorMessage = nullptr);

private:
    static QString connectionName();
    static void configure(QSqlDatabase &database, bool selectDatabase);
};

#endif // DATABASE_MYSQLCONNECTION_H
