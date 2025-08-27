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
#include <QDate>
#include <QAbstractItemView>

static void highlight(QWidget* w, bool bad) {
    w->setStyleSheet(bad ? "border:1px solid #e11d48;border-radius:4px;" : "");
}

/* ===================== Helpers de rafraîchissement ===================== */
void MainWindow::refreshLivreurs() {
    Livreur l;
    ui->tableViewLivreurs->setModel(l.afficher());
    ui->tableViewLivreurs->resizeColumnsToContents();
    ui->tableViewLivreurs->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableViewLivreurs->setSelectionMode(QAbstractItemView::SingleSelection);
}

void MainWindow::refreshCommandes() {
    Commande c;
    ui->tableViewCommandes->setModel(c.afficher());
    ui->tableViewCommandes->resizeColumnsToContents();
    ui->tableViewCommandes->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableViewCommandes->setSelectionMode(QAbstractItemView::SingleSelection);
}

/* ============================== Constructeur ============================== */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    /* Validateurs basiques (UI) */
    ui->lineEdit_telLivreur->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^\\+?\\d{8,15}$"), this));
    ui->lineEdit_emailLivreur->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$"), this));
    ui->doubleSpinBox_montant->setDecimals(2);
    ui->doubleSpinBox_montant->setMinimum(0.0);

    /* Test DB (requête préparée) */
    {
        QSqlQuery q(Database::instance().db());
        q.prepare("SELECT 1 FROM DUAL");
        if (q.exec() && q.next()) {
            statusBar()->showMessage("DB OK (driver: " + Database::instance().db().driverName() + ")", 5000);
        } else {
            QMessageBox::warning(this, "Test DB", "SELECT 1 échoué : " + q.lastError().text());
        }
    }

    /* Remplir les tables au lancement */
    refreshLivreurs();
    refreshCommandes();

    /* Double-clic sur une ligne ⇒ remplir formulaire */
    connect(ui->tableViewLivreurs, &QTableView::doubleClicked, this,
            [this](const QModelIndex &idx){
                if (!idx.isValid()) return;
                fillLivreurFormFromRow(idx.row());
            });

    connect(ui->tableViewCommandes, &QTableView::doubleClicked, this,
            [this](const QModelIndex &idx){
                if (!idx.isValid()) return;
                fillCommandeFormFromRow(idx.row());
            });
}

MainWindow::~MainWindow() {
    delete ui;
}

/* =========================== Validation formulaires =========================== */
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

bool MainWindow::validerFormCommande(QString &err) {
    err.clear();
    bool ok = true;

    const bool sansDate = ui->checkBox_dls_null->isChecked();
    Q_UNUSED(sansDate);

    // Adresse
    const QString adr = ui->lineEdit_adresseCmd->text().trimmed();
    if (adr.isEmpty()) { ok = false; err += "Adresse obligatoire.\n"; highlight(ui->lineEdit_adresseCmd, true); }
    else highlight(ui->lineEdit_adresseCmd, false);

    // Montant
    const double m = ui->doubleSpinBox_montant->value();
    if (m < 0.0) { ok = false; err += "Montant doit être ≥ 0.\n"; }

    // idClient
    if (ui->spinBox_idClient->value() <= 0) { ok = false; err += "ID Client > 0 requis.\n"; }

    // Statut
    const QString st = ui->comboBox_statut->currentText();
    if (!(st=="EN_ATTENTE" || st=="EN_COURS" || st=="LIVREE" || st=="ANNULEE")) {
        ok = false; err += "Statut invalide.\n";
    }
    return ok;
}

/* =============================== Slots LIVREURS =============================== */
void MainWindow::on_pushButton_ajouterLivreur_clicked() {
    QString err;
    if (!validerFormLivreur(err)) {
        QMessageBox::warning(this, "Champs invalides", err.trimmed());
        return;
    }

    const QString nom  = ui->lineEdit_nomLivreur->text().trimmed();
    const QString tel  = ui->lineEdit_telLivreur->text().trimmed();
    const QString mail = ui->lineEdit_emailLivreur->text().trimmed();
    const QString type = ui->comboBox_typeContrat->currentText().trimmed();
    const int     actif= ui->checkBox_actif->isChecked() ? 1 : 0;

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
    auto *m = ui->tableViewLivreurs->model();
    auto idx = ui->tableViewLivreurs->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::warning(this,"Suppression","Sélectionne une ligne.");
        return;
    }
    const int row = idx.row();
    const int id  = m->index(row, 0).data().toInt();

    Livreur l;
    if (l.supprimer(id)) {
        QMessageBox::information(this, "Succès", "Livreur supprimé.");
        refreshLivreurs();
    } else {
        QMessageBox::critical(this, "Erreur", "Suppression échouée.");
    }
}

void MainWindow::on_pushButton_modifierLivreur_clicked() {
    const int id = ui->tableViewLivreurs->property("currentIdLivreur").toInt();
    if (id <= 0) {
        QMessageBox::warning(this, "Modification", "Double-clique une ligne du tableau pour charger le formulaire.");
        return;
    }

    const QString nom  = ui->lineEdit_nomLivreur->text().trimmed();
    const QString tel  = ui->lineEdit_telLivreur->text().trimmed();
    const QString mail = ui->lineEdit_emailLivreur->text().trimmed();
    const QString type = ui->comboBox_typeContrat->currentText().trimmed();
    const int     actif= ui->checkBox_actif->isChecked() ? 1 : 0;

    Livreur l(0, nom, tel, mail, type, actif);
    if (l.modifier(id)) {
        QMessageBox::information(this, "Succès", "Livreur modifié.");
        refreshLivreurs();
    } else {
        QMessageBox::critical(this, "Erreur", "Échec modification (unicité email ?).");
    }
}

/* ================ Remplissage formulaire depuis la table (Livreur) ================ */
void MainWindow::fillLivreurFormFromRow(int row) {
    auto *m = ui->tableViewLivreurs->model();
    if (!m || row < 0 || row >= m->rowCount()) return;

    const int id          = m->index(row, 0).data().toInt();
    const QString nom     = m->index(row, 1).data().toString();
    const QString tel     = m->index(row, 2).data().toString();
    const QString email   = m->index(row, 3).data().toString();
    const QString contrat = m->index(row, 4).data().toString();
    const int actif       = m->index(row, 5).data().toInt();

    ui->lineEdit_nomLivreur->setText(nom);
    ui->lineEdit_telLivreur->setText(tel);
    ui->lineEdit_emailLivreur->setText(email);
    ui->comboBox_typeContrat->setCurrentText(contrat);
    ui->checkBox_actif->setChecked(actif == 1);

    ui->tableViewLivreurs->setProperty("currentIdLivreur", id);
}

/* =============================== Slots COMMANDES =============================== */
void MainWindow::on_pushButton_ajouterCommande_clicked() {
    QString err;
    if (!validerFormCommande(err)) {
        QMessageBox::warning(this, "Champs invalides", err.trimmed());
        return;
    }

    QVariant dls;
    if (!ui->checkBox_dls_null->isChecked())
        dls = ui->dateEdit_dls->date();

    const QString statut   = ui->comboBox_statut->currentText();
    const double  montant  = ui->doubleSpinBox_montant->value();
    const QString adresse  = ui->lineEdit_adresseCmd->text().trimmed();
    const QString com      = ui->lineEdit_commentaires->text().trimmed();
    const int     idClient = ui->spinBox_idClient->value();

    QVariant idLiv; // nullable
    if (!ui->checkBox_idLivreur_null->isChecked())
        idLiv = ui->spinBox_idLivreur->value();

    Commande c(0, QVariant() /* dateCreation */, dls, statut, montant, adresse, com, idClient, idLiv);
    if (c.ajouter()) {
        QMessageBox::information(this, "Succès", "Commande ajoutée.");
        refreshCommandes();
        ui->lineEdit_adresseCmd->clear();
        ui->lineEdit_commentaires->clear();
        ui->doubleSpinBox_montant->setValue(0.0);
        ui->comboBox_statut->setCurrentIndex(0);
        ui->checkBox_dls_null->setChecked(false);
        ui->checkBox_idLivreur_null->setChecked(true);
    } else {
        QMessageBox::critical(this, "Erreur", "Ajout refusé (FK client/livreur ? règles BD ?).");
    }
}

void MainWindow::on_pushButton_supprimerCommande_clicked() {
    auto *m = ui->tableViewCommandes->model();
    auto idx = ui->tableViewCommandes->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::warning(this, "Suppression", "Sélectionne une ligne dans la table.");
        return;
    }
    const int row = idx.row();
    const int id  = m->index(row, 0).data().toInt(); // idCommande en col 0

    Commande c;
    if (c.supprimer(id)) {
        QMessageBox::information(this, "Succès", "Commande supprimée.");
        refreshCommandes();
    } else {
        QMessageBox::critical(this, "Erreur", "Suppression échouée (clé étrangère ou autre).");
    }
}

void MainWindow::on_pushButton_modifierCommande_clicked() {
    const int id = ui->tableViewCommandes->property("currentIdCommande").toInt();
    if (id <= 0) {
        QMessageBox::warning(this, "Modification", "Double-clique une ligne du tableau pour charger le formulaire.");
        return;
    }

    QVariant dls;
    if (!ui->checkBox_dls_null->isChecked())
        dls = ui->dateEdit_dls->date();

    const QString statut   = ui->comboBox_statut->currentText();
    const double  montant  = ui->doubleSpinBox_montant->value();
    const QString adresse  = ui->lineEdit_adresseCmd->text().trimmed();
    const QString com      = ui->lineEdit_commentaires->text().trimmed();
    const int     idClient = ui->spinBox_idClient->value();

    QVariant idLiv;
    if (!ui->checkBox_idLivreur_null->isChecked())
        idLiv = ui->spinBox_idLivreur->value();

    Commande c(0, QVariant(), dls, statut, montant, adresse, com, idClient, idLiv);
    if (c.modifier(id)) {
        QMessageBox::information(this, "Succès", "Commande modifiée.");
        refreshCommandes();
    } else {
        QMessageBox::critical(this, "Erreur", "Échec modification (FK client/livreur ?).");
    }
}

/* ============ Remplissage formulaire depuis la table (Commande) ============ */
/* ATTENTION : indices de colonnes supposés alignés avec Commande::afficher()
   0:idCommande 1:dateCreation 2:dateLivSouhaitee 3:statut 4:montant
   5:adresseLivraison 6:commentaires 7:idClient 8:idLivreur */
void MainWindow::fillCommandeFormFromRow(int row) {
    auto *m = ui->tableViewCommandes->model();
    if (!m || row < 0 || row >= m->rowCount()) return;

    const int      id         = m->index(row, 0).data().toInt();
    const QDate    dls        = m->index(row, 2).data().toDate();
    const QString  statut     = m->index(row, 3).data().toString();
    const double   montant    = m->index(row, 4).data().toDouble();
    const QString  adresse    = m->index(row, 5).data().toString();
    const QString  com        = m->index(row, 6).data().toString();
    const int      idClient   = m->index(row, 7).data().toInt();
    const QVariant idLivreurV = m->index(row, 8).data();

    if (dls.isValid()) {
        ui->checkBox_dls_null->setChecked(false);
        ui->dateEdit_dls->setDate(dls);
    } else {
        ui->checkBox_dls_null->setChecked(true);
        ui->dateEdit_dls->setDate(QDate::currentDate());
    }

    ui->comboBox_statut->setCurrentText(statut);
    ui->doubleSpinBox_montant->setValue(montant);
    ui->lineEdit_adresseCmd->setText(adresse);
    ui->lineEdit_commentaires->setText(com);
    ui->spinBox_idClient->setValue(idClient);

    if (idLivreurV.isNull()) {
        ui->checkBox_idLivreur_null->setChecked(true);
    } else {
        ui->checkBox_idLivreur_null->setChecked(false);
        ui->spinBox_idLivreur->setValue(idLivreurV.toInt());
    }

    ui->tableViewCommandes->setProperty("currentIdCommande", id);
}
