#include "equipement.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Equipement::Equipement()
    : id(0), nom(""), type_equipement(""), zone(""), etat(""),
    date_installation(QDate::currentDate()), consommation(0.0)
{
}

Equipement::Equipement(int id, QString nom, QString type_equipement, QString zone,
                       QString etat, QDate date_installation, double consommation)
    : id(id), nom(nom), type_equipement(type_equipement), zone(zone),
    etat(etat), date_installation(date_installation), consommation(consommation)
{
}

bool Equipement::ajouter()
{
    QSqlQuery query;

    query.prepare("INSERT INTO EQUIPEMENT (ID, NOM, TYPE_EQUIPEMENT, ZONE, ETAT, DATE_INSTALLATION, CONSOMMATION) "
                  "VALUES (:id, :nom, :type_equipement, :zone, :etat, :date_installation, :consommation)");

    query.bindValue(":id", id);
    query.bindValue(":nom", nom);
    query.bindValue(":type_equipement", type_equipement);
    query.bindValue(":zone", zone);
    query.bindValue(":etat", etat);
    query.bindValue(":date_installation", date_installation);
    query.bindValue(":consommation", consommation);

    if (!query.exec()) {
        qDebug() << "Erreur lors de l'ajout de l'équipement:" << query.lastError().text();
        return false;
    }

    qDebug() << "Équipement ajouté avec succès - ID:" << id;
    return true;
}

bool Equipement::modifier(int ancienId)
{
    QSqlQuery query;

    query.prepare("UPDATE EQUIPEMENT SET ID = :new_id, NOM = :nom, TYPE_EQUIPEMENT = :type_equipement, "
                  "ZONE = :zone, ETAT = :etat, DATE_INSTALLATION = :date_installation, "
                  "CONSOMMATION = :consommation WHERE ID = :ancien_id");

    query.bindValue(":new_id", id);
    query.bindValue(":nom", nom);
    query.bindValue(":type_equipement", type_equipement);
    query.bindValue(":zone", zone);
    query.bindValue(":etat", etat);
    query.bindValue(":date_installation", date_installation);
    query.bindValue(":consommation", consommation);
    query.bindValue(":ancien_id", ancienId);

    if (!query.exec()) {
        qDebug() << "Erreur lors de la modification de l'équipement:" << query.lastError().text();
        return false;
    }

    qDebug() << "Équipement modifié avec succès - Ancien ID:" << ancienId << "Nouvel ID:" << id;
    return true;
}

bool Equipement::supprimer(int id)
{
    QSqlQuery query;

    query.prepare("DELETE FROM EQUIPEMENT WHERE ID = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        qDebug() << "Erreur lors de la suppression de l'équipement:" << query.lastError().text();
        return false;
    }

    qDebug() << "Équipement supprimé avec succès - ID:" << id;
    return true;
}

bool Equipement::existe(int id)
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM EQUIPEMENT WHERE ID = :id");
    query.bindValue(":id", id);

    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }

    return false;
}
