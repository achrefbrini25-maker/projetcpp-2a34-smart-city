#include "connection.h"

Connection::Connection()
{
}

bool Connection::createconnect()
{
    bool test = false;

    // Vérifier si la connexion existe déjà
    if (QSqlDatabase::contains("qt_sql_default_connection")) {
        QSqlDatabase::removeDatabase("qt_sql_default_connection");
    }

    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC");
    db.setDatabaseName("source1");
    db.setUserName("source");
    db.setPassword("achref");

    if (db.open()) {
        test = true;
        qDebug() << "Connexion à la base de données réussie!";
    } else {
        qDebug() << "Erreur de connexion:" << db.lastError().text();
    }

    return test;
}

void Connection::closeConnection()
{
    QSqlDatabase::removeDatabase("qt_sql_default_connection");
}
