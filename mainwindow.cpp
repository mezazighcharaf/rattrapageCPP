#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "database.h"
#include "models/livreur.h"
#include "models/commande.h"

#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

static void highlight(QWidget* w, bool bad) {
    w->setStyleSheet(bad ? "border:1px solid #e11d48;border-radius:4px;" : "");
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Validateurs basiques (UI)
    ui->lineEdit_telLivreur->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^\\+?\\d{8,15}$"), this));
    ui->lineEdit_emailLivreur->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$"), this));
    ui->doubleSpinBox_montant->setDecimals(2);
    ui->doubleSpinBox_montant->setMinimum(0.0);

    // Test DB (requête préparée pour respecter la contrainte)
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT 1 FROM DUAL");
    if (q.exec() && q.next()) {
        statusBar()->showMessage("DB OK (driver: " + Database::instance().db().driverName() + ")", 5000);
    } else {
        QMessageBox::warning(this, "Test DB", "SELECT 1 échoué : " + q.lastError().text());
    }

    // Remplir les tables au lancement
    refreshLivreurs();
    refreshCommandes();
}

MainWindow::~MainWindow() { delete ui; }

// =================== LIVREURS ===================

bool MainWindow::validerFormLivreur(QString &err) {
    err.clear();
    bool ok = true;

    const QString nom  = ui->lineEdit_nomLivreur->text().trimmed();
    const QString tel  = ui->lineEdit_telLivreur->text().trimmed();
    const QString mail = ui->lineEdit_emailLivreur->text().trimmed();
    const QString type = ui->comboBox_typeContrat->currentText().trimmed();

    highlight(ui->lineEdit_nomLivreur, false);
    highlight(ui->lineEdit_telLivreur, false);
    highlight(ui->lineEdit_emailLivreur, false);

    if (nom.isEmpty()) { ok = false; err += "Nom obligatoire.\n"; highlight(ui->lineEdit_nomLivreur, true); }
    if (!QRegularExpression("^\\+?\\d{8,15}$").match(tel).hasMatch()) {
        ok = false; err += "Téléphone invalide (8–15 chiffres, option +).\n"; highlight(ui->lineEdit_telLivreur, true);
    }
    if (!QRegularExpression("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$").match(mail).hasMatch()) {
        ok = false; err += "Email invalide.\n"; highlight(ui->lineEdit_emailLivreur, true);
    }
    if (!(type=="CDI" || type=="CDD" || type=="Freelance")) {
        ok = false; err += "Type de contrat invalide.\n";
    }
    return ok;
}

void MainWindow::on_pushButton_ajouterLivreur_clicked() {
    QString err;
    if (!validerFormLivreur(err)) {
        QMessageBox::warning(this, "Champs invalides", err.trimmed());
        return;
    }

    // Lire champs
    QString nom  = ui->lineEdit_nomLivreur->text().trimmed();
    QString tel  = ui->lineEdit_telLivreur->text().trimmed();
    QString mail = ui->lineEdit_emailLivreur->text().trimmed();
    QString type = ui->comboBox_typeContrat->currentText().trimmed();
    int actif    = ui->checkBox_actif->isChecked() ? 1 : 0;

    // INSERT (id auto via trigger)
    Livreur l(0, nom, tel, mail, type, actif);
    if (l.ajouter()) {
        QMessageBox::information(this, "Succès", "Livreur ajouté.");
        refreshLivreurs();
        ui->lineEdit_nomLivreur->clear();
        ui->lineEdit_telLivreur->clear();
        ui->lineEdit_emailLivreur->clear();
        ui->comboBox_typeContrat->setCurrentIndex(0);
        ui->checkBox_actif->setChecked(true);
    } else {
        QMessageBox::critical(this, "Erreur", "Ajout refusé (unicité email ? règles BD ?).");
    }
}

void MainWindow::on_pushButton_supprimerLivreur_clicked() {
    // Récupérer l'id sélectionné en première colonne de la table
    auto *m = ui->tableViewLivreurs->model();
    auto idx = ui->tableViewLivreurs->currentIndex();
    if (!idx.isValid()) { QMessageBox::warning(this,"Suppression","Sélectionne une ligne."); return; }
    int row = idx.row();
    int id = m->index(row, 0).data().toInt();

    Livreur l;
    if (l.supprimer(id)) {
        QMessageBox::information(this, "Succès", "Livreur supprimé.");
        refreshLivreurs();
    } else {
        QMessageBox::critical(this, "Erreur", "Suppression échouée.");
    }
}

void MainWindow::refreshLivreurs() {
    Livreur l;
    ui->tableViewLivreurs->setModel(l.afficher()); // modèle sans parent (ok pour démo)
    ui->tableViewLivreurs->resizeColumnsToContents();
}

// =================== COMMANDES ===================

bool MainWindow::validerFormCommande(QString &err) {
    err.clear();
    bool ok = true;

    const bool sansDate = ui->checkBox_dls_null->isChecked();
    // adresse
    const QString adr = ui->lineEdit_adresseCmd->text().trimmed();
    if (adr.isEmpty()) { ok = false; err += "Adresse obligatoire.\n"; highlight(ui->lineEdit_adresseCmd, true); }
    else highlight(ui->lineEdit_adresseCmd, false);

    // montant
    const double m = ui->doubleSpinBox_montant->value();
    if (m < 0.0) { ok = false; err += "Montant doit être ≥ 0.\n"; }

    // idClient
    if (ui->spinBox_idClient->value() <= 0) { ok = false; err += "ID Client > 0 requis.\n"; }

    // statut
    const QString st = ui->comboBox_statut->currentText();
    if (!(st=="EN_ATTENTE" || st=="EN_COURS" || st=="LIVREE" || st=="ANNULEE")) {
        ok = false; err += "Statut invalide.\n";
    }

    Q_UNUSED(sansDate);
    return ok;
}

void MainWindow::on_pushButton_ajouterCommande_clicked() {
    QString err;
    if (!validerFormCommande(err)) {
        QMessageBox::warning(this, "Champs invalides", err.trimmed());
        return;
    }

    // Lire champs
    QVariant dls;
    if (!ui->checkBox_dls_null->isChecked())
        dls = ui->dateEdit_dls->date();

    QString statut = ui->comboBox_statut->currentText();
    double montant = ui->doubleSpinBox_montant->value();
    QString adresse = ui->lineEdit_adresseCmd->text().trimmed();
    QString com = ui->lineEdit_commentaires->text().trimmed();
    int idClient = ui->spinBox_idClient->value();

    QVariant idLiv;
    if (!ui->checkBox_idLivreur_null->isChecked())
        idLiv = ui->spinBox_idLivreur->value(); // sinon NULL

    Commande c(0, QVariant() /*dateCreation*/, dls, statut, montant, adresse, com, idClient, idLiv);
    if (c.ajouter()) {
        QMessageBox::information(this, "Succès", "Commande ajoutée.");
        refreshCommandes();
        // reset minimal
        ui->lineEdit_adresseCmd->clear();
        ui->lineEdit_commenta_
