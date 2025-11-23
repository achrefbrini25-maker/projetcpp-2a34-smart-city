#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlQueryModel>
#include <QSystemTrayIcon>
#include <QTimer>

// Inclure les headers Qt Charts
#include <QtCharts>
#include <QChartView>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // ÉQUIPEMENTS - CRUD
    void on_pushButton_13_clicked(); // Ajouter équipement
    void on_pushButton_15_clicked(); // Modifier équipement
    void on_pushButton_4_clicked();  // Supprimer équipement
    void on_pushButton_12_clicked(); // Afficher équipements
    void on_pushButton_16_clicked(); // Annuler modification
    void on_pushButton_14_clicked(); // Annuler ajout

    // STATISTIQUES DE CONSOMMATION
    void on_pushButton_statistiques_clicked(); // Bouton statistique

    // NOTIFICATIONS
    void on_pushButton_notifications_clicked(); // Bouton notifications
    void on_pushButton_test_notifications_clicked(); // Bouton test notifications
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);

    void on_tableView_clicked(const QModelIndex &index);

private:
    Ui::MainWindow *ui;
    QSqlQueryModel *modelEquipements;
    QSystemTrayIcon *trayIcon;
    QTimer *notificationTimer;

    void setupTableView();
    void afficherEquipements();
    void clearAjouterEquipementForm();
    void clearModifierEquipementForm();
    bool validerFormulaireAjoutEquipement();
    bool validerFormulaireModificationEquipement();

    // Méthodes des statistiques avec diagrammes
    void afficherDiagrammeConsommationParType();
    void afficherDiagrammeConsommationParZone();
    void afficherTopConsommateursDiagramme();
    void afficherRepartitionConsommation();

    // Méthodes de notification
    void setupSystemTray();
    void setupNotifications();
    void verifierConsommationsElevees();
    void verifierSeuilsDepasses();
    void verifierEquipementsDefectueux();
    void envoyerNotification(const QString &titre, const QString &message, QSystemTrayIcon::MessageIcon icon = QSystemTrayIcon::Information);
    void afficherAlerteConsommation(const QString &equipement, double consommation, double seuil);
    void afficherRapportQuotidien();
    void creerDonneesTest();
    void testUltraSimple();

    // Configuration des seuils
    double getSeuilConsommationType(const QString &type);
    double getSeuilConsommationGlobale();
};

#endif // MAINWINDOW_H
