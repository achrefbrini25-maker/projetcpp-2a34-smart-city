#ifndef EQUIPEMENT_H
#define EQUIPEMENT_H

#include <QString>
#include <QDate>

class Equipement
{
private:
    int id;
    QString nom;
    QString type_equipement;
    QString zone;
    QString etat;
    QDate date_installation;
    double consommation;

public:
    // Constructeurs
    Equipement();
    Equipement(int id, QString nom, QString type_equipement, QString zone,
               QString etat, QDate date_installation, double consommation);

    // Méthodes CRUD
    bool ajouter();
    bool modifier(int ancienId);
    static bool supprimer(int id);
    static bool existe(int id);

    // Getters
    int getId() const { return id; }
    QString getNom() const { return nom; }
    QString getTypeEquipement() const { return type_equipement; }
    QString getZone() const { return zone; }
    QString getEtat() const { return etat; }
    QDate getDateInstallation() const { return date_installation; }
    double getConsommation() const { return consommation; }

    // Setters
    void setId(int newId) { id = newId; }
    void setNom(const QString &newNom) { nom = newNom; }
    void setTypeEquipement(const QString &newType) { type_equipement = newType; }
    void setZone(const QString &newZone) { zone = newZone; }
    void setEtat(const QString &newEtat) { etat = newEtat; }
    void setDateInstallation(const QDate &newDate) { date_installation = newDate; }
    void setConsommation(double newConsommation) { consommation = newConsommation; }
};

#endif // EQUIPEMENT_H
