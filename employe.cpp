#include "employe.h"
#include "connection.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QMessageBox>

Employe::Employe() : cin(0), n_tel(0), salaire(0.0)
{
    nom_emp = "Nom par défaut";
    prenom = "Prénom par défaut";
    email = "email@defaut.com";
    mot_de_passe = "mdp123";
    poste = "Poste par défaut";
}

Employe::Employe(int cin, QString nom, QString prenom, QString email,
                 QString mdp, int tel, QString poste, double salaire) :
    cin(cin), nom_emp(nom), prenom(prenom), email(email),
    mot_de_passe(mdp), n_tel(tel), poste(poste), salaire(salaire) {}

// Vérifier si un CIN existe déjà
bool Employe::existe(int cin)
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM EMPLOYE WHERE CIN = :cin");
    query.bindValue(":cin", cin);

    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }
    return false;
}

bool Employe::ajouter()
{
    // Vérifier si le CIN existe déjà
    if (existe(cin)) {
        qDebug() << "Erreur: Le CIN" << cin << "existe déjà!";
        return false;
    }

    if (!estValide()) {
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO EMPLOYE (CIN, NOM_EMP, PRENOM, EMAIL, MOT_DE_PASSE, N_TEL, POSTE, SALAIRE) "
                  "VALUES (:cin, :nom, :prenom, :email, :mdp, :tel, :poste, :salaire)");

    query.bindValue(":cin", cin);
    query.bindValue(":nom", nom_emp);
    query.bindValue(":prenom", prenom);
    query.bindValue(":email", email);
    query.bindValue(":mdp", mot_de_passe);
    query.bindValue(":tel", n_tel);
    query.bindValue(":poste", poste);
    query.bindValue(":salaire", salaire);

    if (query.exec()) {
        qDebug() << "Employé ajouté avec succès! CIN:" << cin;
        return true;
    } else {
        qDebug() << "Erreur d'ajout:" << query.lastError().text();
        return false;
    }
}

bool Employe::modifier(int ancienCin)
{
    if (!estValide()) {
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE EMPLOYE SET CIN=:cin, NOM_EMP=:nom, PRENOM=:prenom, "
                  "EMAIL=:email, MOT_DE_PASSE=:mdp, N_TEL=:tel, POSTE=:poste, SALAIRE=:salaire "
                  "WHERE CIN=:ancienCin");

    query.bindValue(":cin", cin);
    query.bindValue(":nom", nom_emp);
    query.bindValue(":prenom", prenom);
    query.bindValue(":email", email);
    query.bindValue(":mdp", mot_de_passe);
    query.bindValue(":tel", n_tel);
    query.bindValue(":poste", poste);
    query.bindValue(":salaire", salaire);
    query.bindValue(":ancienCin", ancienCin);

    return query.exec();
}

bool Employe::supprimer(int cin)
{
    QSqlQuery query;
    query.prepare("DELETE FROM EMPLOYE WHERE CIN = :cin");
    query.bindValue(":cin", cin);

    return query.exec();
}

QList<Employe> Employe::afficher()
{
    QList<Employe> employes;
    QSqlQuery query("SELECT * FROM EMPLOYE ORDER BY CIN");

    while (query.next()) {
        Employe e;
        e.setCin(query.value("CIN").toInt());
        e.setNomEmp(query.value("NOM_EMP").toString());
        e.setPrenom(query.value("PRENOM").toString());
        e.setEmail(query.value("EMAIL").toString());
        e.setMotDePasse(query.value("MOT_DE_PASSE").toString());
        e.setNTel(query.value("N_TEL").toInt());
        e.setPoste(query.value("POSTE").toString());
        e.setSalaire(query.value("SALAIRE").toDouble());

        employes.append(e);
    }

    return employes;
}

Employe Employe::rechercher(int cin)
{
    Employe e;
    QSqlQuery query;
    query.prepare("SELECT * FROM EMPLOYE WHERE CIN = :cin");
    query.bindValue(":cin", cin);

    if (query.exec() && query.next()) {
        e.setCin(query.value("CIN").toInt());
        e.setNomEmp(query.value("NOM_EMP").toString());
        e.setPrenom(query.value("PRENOM").toString());
        e.setEmail(query.value("EMAIL").toString());
        e.setMotDePasse(query.value("MOT_DE_PASSE").toString());
        e.setNTel(query.value("N_TEL").toInt());
        e.setPoste(query.value("POSTE").toString());
        e.setSalaire(query.value("SALAIRE").toDouble());
    }

    return e;
}

bool Employe::estValide() const
{
    if (cin <= 0 || cin > 99999999) {
        qDebug() << "CIN invalide:" << cin;
        return false;
    }
    if (nom_emp.isEmpty() || prenom.isEmpty()) {
        qDebug() << "Nom ou prénom vide";
        return false;
    }
    if (n_tel <= 0 || n_tel > 99999999) {
        qDebug() << "Numéro de téléphone invalide:" << n_tel;
        return false;
    }
    if (salaire < 0) {
        qDebug() << "Salaire invalide:" << salaire;
        return false;
    }

    return true;
}
