#ifndef EMPLOYE_H
#define EMPLOYE_H

#include <QString>

class Employe
{
private:
    int cin;
    QString nom_emp;
    QString prenom;
    QString email;
    QString mot_de_passe;
    int n_tel;
    QString poste;
    double salaire;

public:
    Employe();
    Employe(int, QString, QString, QString, QString, int, QString, double);

    // Getters
    int getCin() const { return cin; }
    QString getNomEmp() const { return nom_emp; }
    QString getPrenom() const { return prenom; }
    QString getEmail() const { return email; }
    QString getMotDePasse() const { return mot_de_passe; }
    int getNTel() const { return n_tel; }
    QString getPoste() const { return poste; }
    double getSalaire() const { return salaire; }

    // Setters
    void setCin(int cin) { this->cin = cin; }
    void setNomEmp(QString nom) { this->nom_emp = nom; }
    void setPrenom(QString prenom) { this->prenom = prenom; }
    void setEmail(QString email) { this->email = email; }
    void setMotDePasse(QString mdp) { this->mot_de_passe = mdp; }
    void setNTel(int tel) { this->n_tel = tel; }
    void setPoste(QString poste) { this->poste = poste; }
    void setSalaire(double salaire) { this->salaire = salaire; }

    // Méthodes CRUD
    bool ajouter();
    bool modifier(int ancienCin);
    bool supprimer(int cin);
    static QList<Employe> afficher();
    static Employe rechercher(int cin);
    static bool existe(int cin); // Nouvelle méthode pour vérifier l'existence

    // Méthodes de validation
    bool estValide() const;
};

#endif // EMPLOYE_H
