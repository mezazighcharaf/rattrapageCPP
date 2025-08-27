#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Livreurs
    void on_pushButton_ajouterLivreur_clicked();
    void on_pushButton_supprimerLivreur_clicked();

    // Commandes
    void on_pushButton_ajouterCommande_clicked();
    void on_pushButton_supprimerCommande_clicked();

private:
    Ui::MainWindow *ui;

    // Helpers validation
    bool validerFormLivreur(QString &err);
    bool validerFormCommande(QString &err);
    void refreshLivreurs();
    void refreshCommandes();
};
#endif // MAINWINDOW_H
