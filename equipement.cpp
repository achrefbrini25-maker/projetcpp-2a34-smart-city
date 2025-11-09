#include "equipement.h"
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlError>
#include <QDebug>

Equipement::Equipement()
    : id(0), consommation(0.0)
{
}

Equipement::Equipement(int id, QString nom, QString type, QString zone, QString etat, QDate dateInstallation, double consommation)
    : id(id), nom(nom), type(type), zone(zone), etat(etat), dateInstallation(dateInstallation), consommation(consommation)
{
}

bool Equipement::ajouter()
{
    QSqlQuery query;
    query.prepare("INSERT INTO EQUIPEMENTS (ID_EQ, NOM, CONSOMMATION) "
                  "VALUES (:id, :nom, :consommation)");

    // Convertir en QString car les colonnes sont VARCHAR2 dans Oracle
    query.bindValue(":id", QString::number(id));
    query.bindValue(":nom", nom);
    query.bindValue(":consommation", QString::number(consommation, 'f', 2));

    if (!query.exec()) {
        qDebug() << "Erreur d'ajout d'équipement:" << query.lastError().text();
        qDebug() << "Requête:" << query.lastQuery();
        qDebug() << "Valeurs:";
        qDebug() << "  ID:" << id;
        qDebug() << "  NOM:" << nom;
        qDebug() << "  CONSOMMATION:" << consommation;
        return false;
    }

    qDebug() << "Équipement ajouté avec succès!";
    return true;
}

bool Equipement::modifier()
{
    QSqlQuery query;
    query.prepare("UPDATE EQUIPEMENTS SET NOM = :nom, CONSOMMATION = :consommation WHERE ID_EQ = :id");

    query.bindValue(":id", QString::number(id));
    query.bindValue(":nom", nom);
    query.bindValue(":consommation", QString::number(consommation, 'f', 2));

    if (!query.exec()) {
        qDebug() << "Erreur de modification d'équipement:" << query.lastError().text();
        qDebug() << "ID recherché:" << id;
        return false;
    }

    int rowsAffected = query.numRowsAffected();
    qDebug() << "Lignes modifiées:" << rowsAffected;

    return rowsAffected > 0;
}

bool Equipement::supprimer(int id)
{
    QSqlQuery query;
    query.prepare("DELETE FROM EQUIPEMENTS WHERE ID_EQ = :id");
    query.bindValue(":id", QString::number(id));

    if (!query.exec()) {
        qDebug() << "Erreur de suppression d'équipement:" << query.lastError().text();
        return false;
    }

    return query.numRowsAffected() > 0;
}

QSqlQueryModel* Equipement::afficher()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QSqlQuery query;
    query.prepare("SELECT ID_EQ, NOM, CONSOMMATION FROM EQUIPEMENTS");

    if (!query.exec()) {
        qDebug() << "Erreur d'affichage des équipements:" << query.lastError().text();
        return model;
    }

    model->setQuery(query);
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Consommation"));
    return model;
}

QSqlQueryModel* Equipement::trierParNom(bool ascending)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QString order = ascending ? "ASC" : "DESC";
    QString queryStr = "SELECT ID_EQ, NOM, CONSOMMATION FROM EQUIPEMENTS ORDER BY NOM " + order;

    model->setQuery(queryStr);
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Consommation"));
    return model;
}

QSqlQueryModel* Equipement::trierParConsommation(bool ascending)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QString order = ascending ? "ASC" : "DESC";
    // Convertir CONSOMMATION en nombre pour le tri
    QString queryStr = "SELECT ID_EQ, NOM, CONSOMMATION FROM EQUIPEMENTS ORDER BY TO_NUMBER(CONSOMMATION) " + order;

    model->setQuery(queryStr);
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Consommation"));
    return model;
}

QSqlQueryModel* Equipement::trierParDate(bool ascending)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT ID_EQ, NOM, CONSOMMATION FROM EQUIPEMENTS");
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Consommation"));
    return model;
}
