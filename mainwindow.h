#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlTableModel>
#include <QSortFilterProxyModel>
#include <QTimer>
#include <QItemSelectionModel>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // === LIVREURS ===
    void on_pushButton_ajouterLivreur_clicked();
    void on_pushButton_modifierLivreur_clicked();
    void on_pushButton_supprimerLivreur_clicked();
    void on_pushButton_resetLivreur_clicked();
    void on_pushButton_exportLivreursPdf_clicked();

    // === COMMANDES ===
    void on_pushButton_ajouterCommande_clicked();
    void on_pushButton_modifierCommande_clicked();
    void on_pushButton_supprimerCommande_clicked();
    void on_pushButton_resetCommande_clicked();
    void on_pushButton_exportCommandesPdf_clicked();
    void on_checkBox_dls_null_toggled(bool checked);
    void on_checkBox_idLivreur_null_toggled(bool checked);

    // === CLIENTS ===
    void on_pushButton_ajouterClient_clicked();
    void on_pushButton_modifierClient_clicked();
    void on_pushButton_supprimerClient_clicked();
    void on_pushButton_resetClient_clicked();
    void on_pushButton_exportClientsPdf_clicked();

    // === MENU ===
    void on_actionQuitter_triggered();

private:
    Ui::MainWindow *ui;

    // === MODELS ===
    QSqlTableModel *m_modelLivreurs;
    QSqlTableModel *m_modelCommandes;
    QSqlTableModel *m_modelClients;

    // === PROXY MODELS POUR RECHERCHE ===
    QSortFilterProxyModel *m_proxyLivreurs;
    QSortFilterProxyModel *m_proxyCommandes;
    QSortFilterProxyModel *m_proxyClients;

    // === VARIABLES DE SELECTION ===
    int m_selectedLivreurId;
    int m_selectedCommandeId;
    int m_selectedClientId;

    // === DASHBOARD TIMER ===
    QTimer *m_dashboardTimer;

    // === METHODES PRIVEES ===
    void setupDatabase();
    void setupModels();
    void setupDashboard();
    void setupConnections();
    void setupValidators();

    // === REFRESH METHODS ===
    void refreshLivreurs();
    void refreshCommandes();
    void refreshClients();
    void loadClientsCombo();
    void loadLivreursCombo();

    // === FORM METHODS ===
    void clearLivreurForm();
    void clearCommandeForm();
    void clearClientForm();
    void fillLivreurForm(int id);
    void fillCommandeForm(int id);
    void fillClientForm(int id);

    // === VALIDATION ===
    bool validateLivreurForm();
    bool validateCommandeForm();
    bool validateClientForm();

    // === EXPORT PDF ===
    void exportToPdf(const QString &title, QSqlTableModel *model, const QString &fileName);

    // === UTILITIES ===
    void showMessage(const QString &message, bool isError = false);
    int getSelectedId(QTableView *tableView, QSortFilterProxyModel *proxyModel);
    void highlightWidget(QWidget *widget, bool isError);
};

#endif // MAINWINDOW_H
