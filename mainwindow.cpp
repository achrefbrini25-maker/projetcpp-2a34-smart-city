#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"
#include "equipement.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QSqlQueryModel>
#include <QDebug>
#include <QModelIndex>
#include <QTimer>
#include <QVariant>
#include <QDialog>
#include <QTableView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QBarSet>
#include <QBarSeries>
#include <QHorizontalBarSeries>
#include <QPieSeries>
#include <QPieSlice>
#include <QBarCategoryAxis>
#include <QValueAxis>
#include <QChart>
#include <QChartView>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QCloseEvent>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    modelEquipements(nullptr),
    trayIcon(nullptr),
    notificationTimer(nullptr)
{
    ui->setupUi(this);

    qDebug() << "=== Initialisation de MainWindow ===";

    // Établir la connexion à la base de données
    Connection c;
    bool connexionReussie = c.createconnect();

    qDebug() << "Tentative de connexion:" << connexionReussie;

    if (!connexionReussie) {
        QMessageBox::critical(this, "Erreur de connexion",
                              "Impossible de se connecter à la base de données.");
        return;
    }

    // Vérifier que la connexion est active
    if (!QSqlDatabase::database().isOpen()) {
        QMessageBox::critical(this, "Erreur", "La connexion à la base de données n'est pas active.");
        return;
    }

    qDebug() << "Connexion à la base de données réussie!";

    // Créer des données de test
    creerDonneesTest();

    // Initialiser le modèle
    modelEquipements = new QSqlQueryModel(this);

    // Configurer le tableView
    setupTableView();

    // Configurer le système de notifications
    setupSystemTray();
    setupNotifications();

    // Connecter le signal de clic sur le tableau
    connect(ui->tableView, &QTableView::clicked, this, &MainWindow::on_tableView_clicked);

    // Afficher les équipements après un court délai
    QTimer::singleShot(100, this, &MainWindow::afficherEquipements);

    qDebug() << "=== Initialisation terminée ===";
}

void MainWindow::creerDonneesTest()
{
    qDebug() << "Création de données de test...";

    QSqlQuery query;

    // Équipement avec consommation normale
    query.exec("INSERT OR IGNORE INTO EQUIPEMENT (ID, NOM, TYPE_EQUIPEMENT, ZONE, ETAT, CONSOMMATION, DATE_INSTALLATION) "
               "VALUES (9991, 'Lumière Bureau', 'Éclairage', 'Bureau', 'Actif', 50.0, date('now'))");

    // Équipement avec consommation élevée (déclenchera une alerte)
    query.exec("INSERT OR IGNORE INTO EQUIPEMENT (ID, NOM, TYPE_EQUIPEMENT, ZONE, ETAT, CONSOMMATION, DATE_INSTALLATION) "
               "VALUES (9992, 'Clim Salle Réunion', 'Climatiseur', 'Salle Réunion', 'Actif', 2500.0, date('now'))");

    // Équipement défectueux
    query.exec("INSERT OR IGNORE INTO EQUIPEMENT (ID, NOM, TYPE_EQUIPEMENT, ZONE, ETAT, CONSOMMATION, DATE_INSTALLATION) "
               "VALUES (9993, 'Serveur Principal', 'Serveur', 'Data Center', 'Défectueux', 0.0, date('now'))");

    qDebug() << "Données de test créées";
}

void MainWindow::setupSystemTray()
{
    qDebug() << "Configuration du System Tray...";

    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qDebug() << "ATTENTION: System Tray non disponible sur ce système";
        QMessageBox::warning(this, "Information",
                             "Le system tray n'est pas disponible.\n"
                             "Les notifications utiliseront des boîtes de dialogue.");
        return;
    }

    trayIcon = new QSystemTrayIcon(this);

    // Utiliser une icône par défaut
    trayIcon->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
    trayIcon->setToolTip("Gestionnaire d'Équipements - Surveillance de Consommation");

    // Créer le menu contextuel
    QMenu *trayMenu = new QMenu(this);

    QAction *showAction = new QAction("🖥️ Afficher", this);
    QAction *statsAction = new QAction("📊 Statistiques", this);
    QAction *notificationsAction = new QAction("🔔 Vérifier Alertes", this);
    QAction *testAction = new QAction("🧪 Test Notifications", this);
    QAction *quitAction = new QAction("❌ Quitter", this);

    connect(showAction, &QAction::triggered, this, &QWidget::show);
    connect(statsAction, &QAction::triggered, this, &MainWindow::on_pushButton_statistiques_clicked);
    connect(notificationsAction, &QAction::triggered, this, &MainWindow::verifierConsommationsElevees);
    connect(testAction, &QAction::triggered, this, &MainWindow::testUltraSimple);
    connect(quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);

    trayMenu->addAction(showAction);
    trayMenu->addSeparator();
    trayMenu->addAction(statsAction);
    trayMenu->addAction(notificationsAction);
    trayMenu->addAction(testAction);
    trayMenu->addSeparator();
    trayMenu->addAction(quitAction);

    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();

    connect(trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::onTrayIconActivated);

    qDebug() << "System Tray configuré avec succès";

    // Notification de bienvenue
    QTimer::singleShot(1000, this, [this]() {
        envoyerNotification("🚀 Système Activé", "Surveillance de consommation démarrée!\nCliquez sur 🔔 pour tester.", QSystemTrayIcon::Information);
    });
}

void MainWindow::setupNotifications()
{
    qDebug() << "=== CONFIGURATION DES NOTIFICATIONS ===";

    // Test immédiat après 3 secondes
    QTimer::singleShot(3000, this, [this]() {
        qDebug() << ">>> Test automatique après 3 secondes";
        verifierConsommationsElevees();
    });

    // Timer pour vérifier les consommations toutes les 2 minutes (pour test)
    notificationTimer = new QTimer(this);
    connect(notificationTimer, &QTimer::timeout, this, [this]() {
        qDebug() << ">>> Vérification automatique périodique";
        verifierConsommationsElevees();
        verifierEquipementsDefectueux();
    });
    notificationTimer->start(120000); // 2 minutes pour les tests

    qDebug() << "Timer de notifications configuré - Actif:" << notificationTimer->isActive();
    qDebug() << "Intervalle:" << notificationTimer->interval() / 1000 << "secondes";

    // Timer pour le rapport quotidien (toutes les 5 minutes pour test)
    QTimer *testTimer = new QTimer(this);
    connect(testTimer, &QTimer::timeout, this, [this]() {
        qDebug() << ">>> Rapport de test";
        afficherRapportQuotidien();
    });
    testTimer->start(300000); // 5 minutes pour les tests

    qDebug() << "=== SYSTÈME DE NOTIFICATIONS PRÊT ===";
}

void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    qDebug() << "Clic sur l'icône système - Raison:" << reason;

    if (reason == QSystemTrayIcon::DoubleClick) {
        this->show();
        this->activateWindow();
        this->raise();
    }
}

void MainWindow::verifierConsommationsElevees()
{
    qDebug() << ">>> Début de vérification des consommations élevées";

    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "ERREUR: Base de données non connectée";
        envoyerNotification("❌ Erreur", "Connexion base de données perdue", QSystemTrayIcon::Critical);
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT NOM, TYPE_EQUIPEMENT, CONSOMMATION, ZONE FROM EQUIPEMENT WHERE ETAT = 'Actif'";

    qDebug() << "Exécution de la requête:" << requete;

    if (!query.exec(requete)) {
        qDebug() << "ERREUR requête:" << query.lastError().text();
        return;
    }

    int alertes = 0;
    int totalEquipements = 0;

    while (query.next()) {
        totalEquipements++;
        QString nom = query.value("NOM").toString();
        QString type = query.value("TYPE_EQUIPEMENT").toString();
        double consommation = query.value("CONSOMMATION").toDouble();
        QString zone = query.value("ZONE").toString();

        qDebug() << "🔍 Équipement" << totalEquipements << ":" << nom << "-" << type << "-" << consommation << "kWh - Zone:" << zone;

        double seuil = getSeuilConsommationType(type);

        if (consommation > seuil) {
            qDebug() << "🚨 ALERTE:" << nom << "dépasse le seuil (" << consommation << " > " << seuil << ")";
            afficherAlerteConsommation(nom, consommation, seuil);
            alertes++;
        }
    }

    qDebug() << "✅ Vérification terminée - Équipements:" << totalEquipements << "- Alertes:" << alertes;

    if (alertes == 0 && totalEquipements > 0) {
        qDebug() << "✅ Toutes les consommations sont normales";
        // envoyerNotification("✅ Tout va bien", "Aucune consommation élevée détectée", QSystemTrayIcon::Information);
    }

    // Vérifier la consommation globale
    verifierSeuilsDepasses();
}

double MainWindow::getSeuilConsommationType(const QString &type)
{
    // Définir les seuils par type d'équipement
    QMap<QString, double> seuils;
    seuils["Climatiseur"] = 2000.0;
    seuils["Chauffage"] = 1500.0;
    seuils["Éclairage"] = 100.0;
    seuils["Ordinateur"] = 300.0;
    seuils["Serveur"] = 500.0;
    seuils["Imprimante"] = 50.0;
    seuils["Photocopieuse"] = 150.0;
    seuils["Ascenseur"] = 1000.0;
    seuils["Ventilation"] = 200.0;

    double seuil = seuils.value(type, 100.0); // Seuil par défaut
    qDebug() << "Seuil pour" << type << ":" << seuil << "kWh";
    return seuil;
}

double MainWindow::getSeuilConsommationGlobale()
{
    return 10000.0; // 10 kWh de seuil global
}

void MainWindow::afficherAlerteConsommation(const QString &equipement, double consommation, double seuil)
{
    double pourcentage = ((consommation - seuil) / seuil) * 100;

    QString message = QString("L'équipement '%1' consomme %2 kWh\n"
                              "Seuil recommandé: %3 kWh\n"
                              "Dépassement: +%4%")
                          .arg(equipement)
                          .arg(consommation, 0, 'f', 2)
                          .arg(seuil, 0, 'f', 2)
                          .arg(pourcentage, 0, 'f', 1);

    qDebug() << "Envoi alerte consommation:" << message;
    envoyerNotification("⚠️ Alerte de Consommation", message, QSystemTrayIcon::Warning);
}

void MainWindow::verifierSeuilsDepasses()
{
    if (!QSqlDatabase::database().isOpen()) {
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT SUM(CONSOMMATION) as total FROM EQUIPEMENT WHERE ETAT = 'Actif'";

    if (query.exec(requete) && query.next()) {
        double consommationTotale = query.value("total").toDouble();
        double seuilGlobal = getSeuilConsommationGlobale();

        qDebug() << "Consommation totale:" << consommationTotale << "kWh - Seuil global:" << seuilGlobal << "kWh";

        if (consommationTotale > seuilGlobal) {
            QString message = QString("Consommation totale élevée: %1 kWh\n"
                                      "Seuil recommandé: %2 kWh\n"
                                      "Économisez l'énergie !")
                                  .arg(consommationTotale, 0, 'f', 2)
                                  .arg(seuilGlobal, 0, 'f', 2);

            qDebug() << "🚨 Alerte consommation globale";
            envoyerNotification("🏭 Consommation Globale Élevée", message, QSystemTrayIcon::Critical);
        } else {
            qDebug() << "✅ Consommation globale normale";
        }
    }
}

void MainWindow::verifierEquipementsDefectueux()
{
    qDebug() << ">>> Vérification des équipements défectueux";

    if (!QSqlDatabase::database().isOpen()) {
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT COUNT(*) as defectueux FROM EQUIPEMENT WHERE ETAT = 'Défectueux' OR ETAT = 'En Panne'";

    if (query.exec(requete) && query.next()) {
        int equipementsDefectueux = query.value("defectueux").toInt();

        qDebug() << "Équipements défectueux:" << equipementsDefectueux;

        if (equipementsDefectueux > 0) {
            QString message = QString("%1 équipement(s) signalé(s) comme défectueux\n"
                                      "Veuillez planifier une maintenance.")
                                  .arg(equipementsDefectueux);

            qDebug() << "🚨 Alerte équipements défectueux";
            envoyerNotification("🔧 Équipements Défectueux", message, QSystemTrayIcon::Critical);
        } else {
            qDebug() << "✅ Aucun équipement défectueux";
        }
    }
}

void MainWindow::envoyerNotification(const QString &titre, const QString &message, QSystemTrayIcon::MessageIcon icon)
{
    qDebug() << ">>> Envoi notification:" << titre << "-" << message;

    if (trayIcon && QSystemTrayIcon::isSystemTrayAvailable()) {
        trayIcon->showMessage(titre, message, icon, 10000); // 10 secondes
        qDebug() << "✅ Notification envoyée au system tray";
    } else {
        qDebug() << "⚠️ System tray non disponible - Utilisation fallback";
        // Fallback: message box si le system tray n'est pas disponible
        QMessageBox msgBox;
        msgBox.setWindowTitle(titre);
        msgBox.setText(message);

        switch (icon) {
        case QSystemTrayIcon::Critical:
            msgBox.setIcon(QMessageBox::Critical);
            break;
        case QSystemTrayIcon::Warning:
            msgBox.setIcon(QMessageBox::Warning);
            break;
        default:
            msgBox.setIcon(QMessageBox::Information);
        }

        msgBox.exec();
        qDebug() << "✅ Notification affichée en boîte de dialogue";
    }
}

void MainWindow::afficherRapportQuotidien()
{
    qDebug() << ">>> Génération rapport quotidien";

    if (!QSqlDatabase::database().isOpen()) {
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT "
                      "COUNT(*) as total_equipements, "
                      "SUM(CONSOMMATION) as consommation_totale, "
                      "AVG(CONSOMMATION) as consommation_moyenne, "
                      "SUM(CASE WHEN ETAT = 'Défectueux' OR ETAT = 'En Panne' THEN 1 ELSE 0 END) as equipements_defectueux "
                      "FROM EQUIPEMENT";

    if (query.exec(requete) && query.next()) {
        int totalEquipements = query.value("total_equipements").toInt();
        double consommationTotale = query.value("consommation_totale").toDouble();
        double consommationMoyenne = query.value("consommation_moyenne").toDouble();
        int equipementsDefectueux = query.value("equipements_defectueux").toInt();

        QString message = QString("📊 RAPPORT QUOTIDIEN\n\n"
                                  "Équipements totaux: %1\n"
                                  "Consommation totale: %2 kWh\n"
                                  "Consommation moyenne: %3 kWh\n"
                                  "Équipements défectueux: %4")
                              .arg(totalEquipements)
                              .arg(consommationTotale, 0, 'f', 2)
                              .arg(consommationMoyenne, 0, 'f', 2)
                              .arg(equipementsDefectueux);

        qDebug() << "Rapport quotidien généré";
        envoyerNotification("📅 Rapport Quotidien", message, QSystemTrayIcon::Information);
    }
}

void MainWindow::on_pushButton_notifications_clicked()
{
    qDebug() << "=== BOUTON NOTIFICATIONS CLIQUE ===";

    // Vérifier manuellement toutes les alertes
    verifierConsommationsElevees();
    verifierEquipementsDefectueux();

    // Afficher le statut actuel
    if (!QSqlDatabase::database().isOpen()) {
        QMessageBox::warning(this, "Erreur", "Base de données non connectée");
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT "
                      "COUNT(*) as total, "
                      "SUM(CONSOMMATION) as total_consommation, "
                      "SUM(CASE WHEN CONSOMMATION > 100 THEN 1 ELSE 0 END) as eleves "
                      "FROM EQUIPEMENT WHERE ETAT = 'Actif'";

    if (query.exec(requete) && query.next()) {
        int total = query.value("total").toInt();
        double totalConsommation = query.value("total_consommation").toDouble();
        int consommationsElevees = query.value("eleves").toInt();

        QString message = QString("🔍 ÉTAT DU SYSTÈME\n\n"
                                  "Équipements actifs: %1\n"
                                  "Consommation totale: %2 kWh\n"
                                  "Consommations élevées: %3\n\n"
                                  "Les vérifications automatiques fonctionnent!")
                              .arg(total)
                              .arg(totalConsommation, 0, 'f', 2)
                              .arg(consommationsElevees);

        QMessageBox::information(this, "🔔 État du Système", message);
    }

    qDebug() << "=== VÉRIFICATION MANUELLE TERMINÉE ===";
}

void MainWindow::on_pushButton_test_notifications_clicked()
{
    qDebug() << "=== TEST MANUEL DES NOTIFICATIONS ===";

    // Test 1: Notification simple
    envoyerNotification("🧪 Test Réussi", "Les notifications fonctionnent correctement!", QSystemTrayIcon::Information);

    // Test 2: Vérification des données
    QTimer::singleShot(2000, this, [this]() {
        verifierConsommationsElevees();
    });

    // Test 3: Rapport
    QTimer::singleShot(4000, this, [this]() {
        afficherRapportQuotidien();
    });

    QMessageBox::information(this, "Test Lancé",
                             "🧪 Les tests de notifications ont été lancés!\n\n"
                             "Vérifiez:\n"
                             "1. L'icône dans la barre système\n"
                             "2. Les notifications qui apparaissent\n"
                             "3. La console de débogage");
}

void MainWindow::testUltraSimple()
{
    qDebug() << "=== TEST ULTRA SIMPLE ===";

    // Test le plus basique possible
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        QSystemTrayIcon *testTray = new QSystemTrayIcon(this);
        testTray->setIcon(style()->standardIcon(QStyle::SP_MessageBoxInformation));
        testTray->show();
        testTray->showMessage("🧪 Test Ultra Simple",
                              "Si vous voyez ce message, les notifications SYSTEM TRAY fonctionnent!",
                              QSystemTrayIcon::Information,
                              5000);

        qDebug() << "✅ Test ultra simple envoyé au system tray";
    } else {
        QMessageBox::information(this, "🧪 Test",
                                 "System Tray non disponible\n"
                                 "Les notifications utilisent les boîtes de dialogue");
        qDebug() << "⚠️ System tray non disponible";
    }
}

// ============================================================================
// METHODES DES DIAGRAMMES
// ============================================================================

void MainWindow::on_pushButton_statistiques_clicked()
{
    // Créer un dialogue pour choisir le type de statistiques
    QDialog dialog(this);
    dialog.setWindowTitle("📊 Statistiques de Consommation - Diagrammes");
    dialog.setFixedSize(500, 400);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);

    QLabel *title = new QLabel("Choisissez le type de diagramme:", &dialog);
    title->setStyleSheet("font-weight: bold; font-size: 16px; margin-bottom: 20px; color: #2c3e50;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    QPushButton *btnParType = new QPushButton("📈 Diagramme par Type", &dialog);
    QPushButton *btnParZone = new QPushButton("🏢 Diagramme par Zone", &dialog);
    QPushButton *btnTopConsommateurs = new QPushButton("🏆 Top Consommateurs", &dialog);
    QPushButton *btnRepartition = new QPushButton("🥧 Répartition Consommation", &dialog);

    // Style des boutons
    QString buttonStyle = "QPushButton { padding: 15px; font-size: 14px; text-align: left; "
                          "background-color: #3498db; color: white; border: none; "
                          "border-radius: 5px; margin: 5px; }"
                          "QPushButton:hover { background-color: #2980b9; }";

    btnParType->setStyleSheet(buttonStyle);
    btnParZone->setStyleSheet(buttonStyle);
    btnTopConsommateurs->setStyleSheet(buttonStyle);
    btnRepartition->setStyleSheet(buttonStyle);

    layout->addWidget(btnParType);
    layout->addWidget(btnParZone);
    layout->addWidget(btnTopConsommateurs);
    layout->addWidget(btnRepartition);

    // Connexions
    connect(btnParType, &QPushButton::clicked, [&]() {
        dialog.close();
        afficherDiagrammeConsommationParType();
    });

    connect(btnParZone, &QPushButton::clicked, [&]() {
        dialog.close();
        afficherDiagrammeConsommationParZone();
    });

    connect(btnTopConsommateurs, &QPushButton::clicked, [&]() {
        dialog.close();
        afficherTopConsommateursDiagramme();
    });

    connect(btnRepartition, &QPushButton::clicked, [&]() {
        dialog.close();
        afficherRepartitionConsommation();
    });

    dialog.exec();
}

void MainWindow::afficherDiagrammeConsommationParType()
{
    if (!QSqlDatabase::database().isOpen()) {
        QMessageBox::critical(this, "Erreur", "Connexion à la base de données perdue.");
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT TYPE_EQUIPEMENT, SUM(CONSOMMATION) as total_consommation "
                      "FROM EQUIPEMENT "
                      "GROUP BY TYPE_EQUIPEMENT "
                      "ORDER BY total_consommation DESC";

    if (!query.exec(requete)) {
        QMessageBox::critical(this, "Erreur", "Erreur lors du calcul des statistiques: " + query.lastError().text());
        return;
    }

    QBarSeries *series = new QBarSeries();
    QStringList categories;

    while (query.next()) {
        QString type = query.value("TYPE_EQUIPEMENT").toString();
        double consommation = query.value("total_consommation").toDouble();

        QBarSet *set = new QBarSet(type);
        *set << consommation;
        series->append(set);
        categories << type;
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Consommation par Type d'Équipement");
    chart->setAnimationOptions(QChart::SeriesAnimations);

    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("Consommation (kWh)");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);

    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("Consommation par Type");
    dialog->setMinimumSize(800, 600);
    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->addWidget(chartView);
    dialog->exec();
}

void MainWindow::afficherDiagrammeConsommationParZone()
{
    if (!QSqlDatabase::database().isOpen()) {
        QMessageBox::critical(this, "Erreur", "Connexion à la base de données perdue.");
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT ZONE, SUM(CONSOMMATION) as total_consommation "
                      "FROM EQUIPEMENT "
                      "GROUP BY ZONE "
                      "ORDER BY total_consommation DESC";

    if (!query.exec(requete)) {
        QMessageBox::critical(this, "Erreur", "Erreur lors du calcul des statistiques: " + query.lastError().text());
        return;
    }

    QHorizontalBarSeries *series = new QHorizontalBarSeries();
    QStringList categories;

    while (query.next()) {
        QString zone = query.value("ZONE").toString();
        double consommation = query.value("total_consommation").toDouble();

        QBarSet *set = new QBarSet(zone);
        *set << consommation;
        series->append(set);
        categories << zone;
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Consommation par Zone");
    chart->setAnimationOptions(QChart::SeriesAnimations);

    QBarCategoryAxis *axisY = new QBarCategoryAxis();
    axisY->append(categories);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QValueAxis *axisX = new QValueAxis();
    axisX->setTitleText("Consommation (kWh)");
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);

    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("Consommation par Zone");
    dialog->setMinimumSize(800, 500);
    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->addWidget(chartView);
    dialog->exec();
}

void MainWindow::afficherTopConsommateursDiagramme()
{
    if (!QSqlDatabase::database().isOpen()) {
        QMessageBox::critical(this, "Erreur", "Connexion à la base de données perdue.");
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT NOM, CONSOMMATION, TYPE_EQUIPEMENT "
                      "FROM EQUIPEMENT "
                      "ORDER BY CONSOMMATION DESC "
                      "LIMIT 10";

    if (!query.exec(requete)) {
        QMessageBox::critical(this, "Erreur", "Erreur lors de la récupération des données: " + query.lastError().text());
        return;
    }

    QBarSeries *series = new QBarSeries();
    QStringList categories;

    while (query.next()) {
        QString nom = query.value("NOM").toString();
        double consommation = query.value("CONSOMMATION").toDouble();
        QString type = query.value("TYPE_EQUIPEMENT").toString();

        QBarSet *set = new QBarSet(QString("%1\n(%2)").arg(nom).arg(type));
        *set << consommation;
        series->append(set);
        categories << QString("%1").arg(nom);
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Top 10 des Équipements les Plus Consommateurs");
    chart->setAnimationOptions(QChart::SeriesAnimations);

    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("Consommation (kWh)");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);

    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("Top Consommateurs");
    dialog->setMinimumSize(900, 600);
    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->addWidget(chartView);
    dialog->exec();
}

void MainWindow::afficherRepartitionConsommation()
{
    if (!QSqlDatabase::database().isOpen()) {
        QMessageBox::critical(this, "Erreur", "Connexion à la base de données perdue.");
        return;
    }

    QSqlQuery query;
    QString requete = "SELECT TYPE_EQUIPEMENT, SUM(CONSOMMATION) as total_consommation "
                      "FROM EQUIPEMENT "
                      "GROUP BY TYPE_EQUIPEMENT "
                      "ORDER BY total_consommation DESC";

    if (!query.exec(requete)) {
        QMessageBox::critical(this, "Erreur", "Erreur lors du calcul des statistiques: " + query.lastError().text());
        return;
    }

    QPieSeries *series = new QPieSeries();

    double totalGlobal = 0;
    while (query.next()) {
        totalGlobal += query.value("total_consommation").toDouble();
    }

    // Réexécuter la requête pour créer les segments
    query.exec(requete);

    while (query.next()) {
        QString type = query.value("TYPE_EQUIPEMENT").toString();
        double consommation = query.value("total_consommation").toDouble();
        double pourcentage = (consommation / totalGlobal) * 100;

        QPieSlice *slice = series->append(QString("%1\n%2%").arg(type).arg(pourcentage, 0, 'f', 1), consommation);
        slice->setLabelVisible(true);
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Répartition de la Consommation par Type");
    chart->setAnimationOptions(QChart::SeriesAnimations);

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);

    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("Répartition de la Consommation");
    dialog->setMinimumSize(800, 600);
    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->addWidget(chartView);
    dialog->exec();
}

// ============================================================================
// METHODES CRUD COMPLÈTES
// ============================================================================

void MainWindow::setupTableView()
{
    // Configuration de base du tableView
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->setSortingEnabled(true);

    qDebug() << "TableView configuré";
}

MainWindow::~MainWindow()
{
    if (notificationTimer) {
        notificationTimer->stop();
    }
    delete ui;
}

void MainWindow::afficherEquipements()
{
    qDebug() << "=== Début de afficherEquipements() ===";

    // Vérifier la connexion
    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "Erreur: Base de données non connectée";
        QMessageBox::critical(this, "Erreur", "Connexion à la base de données perdue.");
        return;
    }

    // Vérifier le modèle
    if (!modelEquipements) {
        qDebug() << "Erreur: Modèle non initialisé";
        modelEquipements = new QSqlQueryModel(this);
    }

    // Préparer et exécuter la requête
    QSqlQuery query;
    QString requete = "SELECT ID, NOM, TYPE_EQUIPEMENT, ZONE, ETAT, DATE_INSTALLATION, CONSOMMATION FROM EQUIPEMENT ORDER BY ID";

    qDebug() << "Exécution de la requête:" << requete;

    if (!query.exec(requete)) {
        qDebug() << "Erreur lors de l'exécution de la requête:" << query.lastError().text();
        QMessageBox::critical(this, "Erreur",
                              "Erreur lors du chargement des équipements: " + query.lastError().text());
        return;
    }

    qDebug() << "Requête SQL exécutée avec succès";

    // Utiliser setQuery avec le résultat
    modelEquipements->setQuery(std::move(query));

    // Vérifier les erreurs du modèle
    if (modelEquipements->lastError().isValid()) {
        qDebug() << "Erreur du modèle:" << modelEquipements->lastError().text();
        QMessageBox::critical(this, "Erreur", "Erreur du modèle: " + modelEquipements->lastError().text());
        return;
    }

    qDebug() << "Modèle chargé - lignes:" << modelEquipements->rowCount() << "- colonnes:" << modelEquipements->columnCount();

    // Définir les en-têtes des colonnes
    modelEquipements->setHeaderData(0, Qt::Horizontal, tr("ID"));
    modelEquipements->setHeaderData(1, Qt::Horizontal, tr("Nom"));
    modelEquipements->setHeaderData(2, Qt::Horizontal, tr("Type"));
    modelEquipements->setHeaderData(3, Qt::Horizontal, tr("Zone"));
    modelEquipements->setHeaderData(4, Qt::Horizontal, tr("État"));
    modelEquipements->setHeaderData(5, Qt::Horizontal, tr("Date Installation"));
    modelEquipements->setHeaderData(6, Qt::Horizontal, tr("Consommation"));

    qDebug() << "En-têtes des colonnes définis";

    // Appliquer le modèle au tableView
    ui->tableView->setModel(modelEquipements);
    qDebug() << "Modèle appliqué au tableView";

    // Redimensionner les colonnes
    ui->tableView->resizeColumnsToContents();
    qDebug() << "Colonnes redimensionnées";

    qDebug() << "=== Fin de afficherEquipements() ===";
}

void MainWindow::on_pushButton_13_clicked()
{
    qDebug() << "Bouton Ajouter cliqué";

    if (!validerFormulaireAjoutEquipement()) {
        return;
    }

    // Récupérer les données du formulaire
    int id = ui->lineEdit_30->text().toInt();
    QString nom = ui->lineEdit_31->text().trimmed();
    QString type = ui->lineEdit_32->text().trimmed();
    QString zone = ui->lineEdit_33->text().trimmed();
    QString etat = ui->lineEdit_34->text().trimmed();
    QDate date = QDate::currentDate();
    double consommation = ui->lineEdit_36->text().toDouble();

    qDebug() << "Données récupérées - ID:" << id << "Nom:" << nom;

    // Vérifier si l'ID existe déjà
    if (Equipement::existe(id)) {
        QMessageBox::warning(this, "ID existant",
                             QString("L'ID %1 existe déjà dans la base de données.").arg(id));
        return;
    }

    // Créer et ajouter l'équipement
    Equipement eq(id, nom, type, zone, etat, date, consommation);

    if (eq.ajouter()) {
        QMessageBox::information(this, "Succès", "Équipement ajouté avec succès!");
        clearAjouterEquipementForm();
        afficherEquipements();

        // Vérifier si la nouvelle consommation déclenche une alerte
        double seuil = getSeuilConsommationType(type);
        if (consommation > seuil) {
            afficherAlerteConsommation(nom, consommation, seuil);
        }
    } else {
        QMessageBox::critical(this, "Erreur", "Erreur lors de l'ajout de l'équipement.");
    }
}

void MainWindow::on_pushButton_15_clicked()
{
    qDebug() << "Bouton Modifier cliqué";

    if (!validerFormulaireModificationEquipement()) {
        return;
    }

    // Récupérer l'ancien ID
    int ancienId = ui->lineEdit_37->text().toInt();

    // Récupérer les nouvelles données
    int nouveauId = ui->lineEdit_37->text().toInt();
    QString nom = ui->lineEdit_42->text().trimmed();
    QString type = ui->lineEdit_40->text().trimmed();
    QString zone = ui->lineEdit_38->text().trimmed();
    QString etat = ui->lineEdit_41->text().trimmed();
    QDate date = QDate::currentDate();
    double consommation = ui->lineEdit_39->text().toDouble();

    qDebug() << "Modification - Ancien ID:" << ancienId << "Nouvel ID:" << nouveauId;

    // Créer et modifier l'équipement
    Equipement eq(nouveauId, nom, type, zone, etat, date, consommation);

    if (eq.modifier(ancienId)) {
        QMessageBox::information(this, "Succès", "Équipement modifié avec succès!");
        clearModifierEquipementForm();
        afficherEquipements();
    } else {
        QMessageBox::critical(this, "Erreur", "Erreur lors de la modification de l'équipement.");
    }
}

void MainWindow::on_pushButton_4_clicked()
{
    qDebug() << "Bouton Supprimer cliqué";

    // Récupérer la ligne sélectionnée
    QModelIndexList selectedIndexes = ui->tableView->selectionModel()->selectedRows();
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, "Aucune sélection", "Veuillez sélectionner un équipement à supprimer.");
        return;
    }

    int row = selectedIndexes.first().row();
    int id = modelEquipements->data(modelEquipements->index(row, 0)).toInt();
    QString nom = modelEquipements->data(modelEquipements->index(row, 1)).toString();

    qDebug() << "Suppression - ID:" << id << "Nom:" << nom;

    // Demander confirmation
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Confirmation",
                                  QString("Êtes-vous sûr de vouloir supprimer l'équipement:\n%1 (ID: %2)?")
                                      .arg(nom).arg(id),
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        if (Equipement::supprimer(id)) {
            QMessageBox::information(this, "Succès", "Équipement supprimé avec succès!");
            afficherEquipements();
        } else {
            QMessageBox::critical(this, "Erreur", "Erreur lors de la suppression de l'équipement.");
        }
    }
}

void MainWindow::on_pushButton_12_clicked()
{
    qDebug() << "Bouton Afficher cliqué";
    afficherEquipements();
    QMessageBox::information(this, "Actualisation", "Liste des équipements actualisée.");
}

void MainWindow::on_pushButton_16_clicked()
{
    qDebug() << "Bouton Annuler modification cliqué";
    clearModifierEquipementForm();
}

void MainWindow::on_pushButton_14_clicked()
{
    qDebug() << "Bouton Annuler ajout cliqué";
    clearAjouterEquipementForm();
}

void MainWindow::on_tableView_clicked(const QModelIndex &index)
{
    if (!index.isValid()) {
        qDebug() << "Index invalide!";
        return;
    }

    if (!modelEquipements) {
        qDebug() << "Modèle non initialisé!";
        return;
    }

    int row = index.row();
    qDebug() << "Clic sur la ligne:" << row;

    // Vérifier que la ligne existe
    if (row < 0 || row >= modelEquipements->rowCount()) {
        qDebug() << "Ligne hors limites:" << row;
        return;
    }

    // Récupérer les données avec vérification
    QVariant id = modelEquipements->data(modelEquipements->index(row, 0));
    QVariant nom = modelEquipements->data(modelEquipements->index(row, 1));
    QVariant type = modelEquipements->data(modelEquipements->index(row, 2));
    QVariant zone = modelEquipements->data(modelEquipements->index(row, 3));
    QVariant etat = modelEquipements->data(modelEquipements->index(row, 4));
    QVariant consommation = modelEquipements->data(modelEquipements->index(row, 6));

    // Vérifier que les données sont valides
    if (!id.isValid() || !nom.isValid()) {
        qDebug() << "Données invalides pour la ligne:" << row;
        return;
    }

    ui->lineEdit_37->setText(id.toString());
    ui->lineEdit_42->setText(nom.toString());
    ui->lineEdit_40->setText(type.toString());
    ui->lineEdit_38->setText(zone.toString());
    ui->lineEdit_41->setText(etat.toString());
    ui->lineEdit_39->setText(consommation.toString());

    qDebug() << "Formulaire de modification rempli avec ID:" << id.toString();
}

void MainWindow::clearAjouterEquipementForm()
{
    ui->lineEdit_30->clear();
    ui->lineEdit_31->clear();
    ui->lineEdit_32->clear();
    ui->lineEdit_33->clear();
    ui->lineEdit_34->clear();
    ui->lineEdit_36->clear();
    qDebug() << "Formulaire d'ajout vidé";
}

void MainWindow::clearModifierEquipementForm()
{
    ui->lineEdit_37->clear();
    ui->lineEdit_42->clear();
    ui->lineEdit_40->clear();
    ui->lineEdit_38->clear();
    ui->lineEdit_41->clear();
    ui->lineEdit_39->clear();
    qDebug() << "Formulaire de modification vidé";
}

bool MainWindow::validerFormulaireAjoutEquipement()
{
    if (ui->lineEdit_30->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Champ vide", "L'ID est obligatoire.");
        ui->lineEdit_30->setFocus();
        return false;
    }
    if (ui->lineEdit_31->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Champ vide", "Le nom est obligatoire.");
        ui->lineEdit_31->setFocus();
        return false;
    }
    if (ui->lineEdit_32->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Champ vide", "Le type est obligatoire.");
        ui->lineEdit_32->setFocus();
        return false;
    }
    if (ui->lineEdit_36->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Champ vide", "La consommation est obligatoire.");
        ui->lineEdit_36->setFocus();
        return false;
    }

    // Validation numérique
    bool ok;
    ui->lineEdit_30->text().toInt(&ok);
    if (!ok) {
        QMessageBox::warning(this, "Format invalide", "L'ID doit être un nombre.");
        ui->lineEdit_30->setFocus();
        return false;
    }

    ui->lineEdit_36->text().toDouble(&ok);
    if (!ok) {
        QMessageBox::warning(this, "Format invalide", "La consommation doit être un nombre.");
        ui->lineEdit_36->setFocus();
        return false;
    }

    return true;
}

bool MainWindow::validerFormulaireModificationEquipement()
{
    if (ui->lineEdit_37->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Champ vide", "L'ID est obligatoire.");
        ui->lineEdit_37->setFocus();
        return false;
    }
    if (ui->lineEdit_42->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Champ vide", "Le nom est obligatoire.");
        ui->lineEdit_42->setFocus();
        return false;
    }
    if (ui->lineEdit_39->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Champ vide", "La consommation est obligatoire.");
        ui->lineEdit_39->setFocus();
        return false;
    }

    // Validation numérique
    bool ok;
    ui->lineEdit_37->text().toInt(&ok);
    if (!ok) {
        QMessageBox::warning(this, "Format invalide", "L'ID doit être un nombre.");
        ui->lineEdit_37->setFocus();
        return false;
    }

    ui->lineEdit_39->text().toDouble(&ok);
    if (!ok) {
        QMessageBox::warning(this, "Format invalide", "La consommation doit être un nombre.");
        ui->lineEdit_39->setFocus();
        return false;
    }

    return true;
}
