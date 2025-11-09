#ifndef EQUIPEMENT_H
#define EQUIPEMENT_H

#include <QString>
#include <QDate>
#include <QSqlQueryModel>

class Equipement
{
private:
    int id;
    QString nom;
    QString type;
    QString zone;
    QString etat;
    QDate dateInstallation;
    double consommation;

public:
    Equipement();
    Equipement(int id, QString nom, QString type, QString zone, QString etat, QDate dateInstallation, double consommation);

    // Getters
    int getId() const { return id; }
    QString getNom() const { return nom; }
    QString getType() const { return type; }
    QString getZone() const { return zone; }
    QString getEtat() const { return etat; }
    QDate getDateInstallation() const { return dateInstallation; }
    double getConsommation() const { return consommation; }

    // Setters
    void setId(int id) { this->id = id; }
    void setNom(QString nom) { this->nom = nom; }
    void setType(QString type) { this->type = type; }
    void setZone(QString zone) { this->zone = zone; }
    void setEtat(QString etat) { this->etat = etat; }
    void setDateInstallation(QDate date) { this->dateInstallation = date; }
    void setConsommation(double conso) { this->consommation = conso; }

    // Méthodes CRUD
    bool ajouter();
    bool modifier();
    static bool supprimer(int id);
    static QSqlQueryModel* afficher();

    // Méthodes de tri
    static QSqlQueryModel* trierParNom(bool ascending = true);
    static QSqlQueryModel* trierParDate(bool ascending = true);
    static QSqlQueryModel* trierParConsommation(bool ascending = true);
};

#endif // EQUIPEMENT_H
