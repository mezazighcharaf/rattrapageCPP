#include "mainwindow.h"
#include "database.h"
#include "models/livreur.h"
#include "models/commande.h"
#include "client.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QAbstractItemView>
#include <QMenu>
#include <QAction>
#include <QDate>
#include <QDateTime>
#include <QHeaderView>
#include <QComboBox>
#include <QFileDialog>
#include <QPdfWriter>
#include <QPainter>
#include <QPageSize>
#include <QFontMetrics>
#include <QTableView>
#include <QSortFilterProxyModel>
#include <QTimer>

/* ========= Helpers UI ========= */
static void highlight(QWidget* w, bool bad) {
    if (!w) return;
    w->setStyleSheet(bad ? "border:1px solid #e11d48;border-radius:4px;" : "");
}

static bool rowExists(const QString &table, const QString &pkName, int id) {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT 1 FROM " + table + " WHERE " + pkName + " = :id");
    q.bindValue(":id", id);
    return q.exec() && q.next();
}

static void resetLivreurForm(Ui::MainWindow* ui) {
    ui->lineEdit_nomLivreur->clear();
    ui->lineEdit_telLivreur->clear();
    ui->lineEdit_emailLivreur->clear();
    ui->comboBox_typeContrat->setCurrentIndex(0);
    ui->checkBox_actif->setChecked(true);
    if (ui->pushButton_modifierLivreur)  ui->pushButton_modifierLivreur->setEnabled(false);
    if (ui->pushButton_supprimerLivreur) ui->pushButton_supprimerLivreur->setEnabled(false);
}

static void resetCommandeForm(Ui::MainWindow* ui) {
    ui->lineEdit_adresseCmd->clear();
    ui->lineEdit_commentaires->clear();
    ui->doubleSpinBox_montant->setValue(0.0);
    ui->comboBox_statut->setCurrentIndex(0);
    ui->checkBox_dls_null->setChecked(false);
    ui->checkBox_idLivreur_null->setChecked(true);
    if (ui->pushButton_modifierCommande) ui->pushButton_modifierCommande->setEnabled(false);
    if (ui->pushButton_supprimerCommande)ui->pushButton_supprimerCommande->setEnabled(false);
}

/* ========= Export PDF structuré ========= */
static bool exportViewToPdfStructured(QTableView *view, QWidget* parent, const QString &title)
{
    if (!view || !view->model()) return false;

    QString fn = QFileDialog::getSaveFileName(parent, "Enregistrer en PDF", "", "PDF (*.pdf)");
    if (fn.isEmpty()) return false;
    if (!fn.endsWith(".pdf", Qt::CaseInsensitive)) fn += ".pdf";

    QPdfWriter pdf(fn);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QPainter p(&pdf);
    if (!p.isActive()) return false;

    QFont fTitle = parent ? parent->font() : QFont(); fTitle.setBold(true); fTitle.setPointSizeF(14);
    QFont fHeader = parent ? parent->font() : QFont(); fHeader.setBold(true);
    QFont fCell = parent ? parent->font() : QFont();

    const QRect full(0, 0, pdf.width(), pdf.height());
    const int margin = 20;
    QRect content = full.adjusted(margin, margin, -margin, -margin);

    auto drawPageHeader = [&](int /*pageNo*/){
        p.save();
        p.setFont(fTitle);
        p.drawText(QRect(content.left(), content.top(), content.width(), 30), Qt::AlignCenter, title);
        p.setFont(fCell);
        const QString meta = "Généré le " + QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm");
        p.drawText(QRect(content.left(), content.top()+32, content.width(), 18), Qt::AlignRight|Qt::AlignVCenter, meta);
        p.restore();
    };
    auto drawPageFooter = [&](int pageNo){
        p.save();
        p.drawText(QRect(content.left(), full.bottom()-margin-15, content.width(), 15),
                   Qt::AlignRight|Qt::AlignVCenter, QString("Page %1").arg(pageNo));
        p.restore();
    };

    // Largeurs selon le QTableView
    QVector<int> colW; colW.reserve(view->model()->columnCount());
    int totalW = 0;
    for (int c=0;c<view->model()->columnCount();++c) {
        int w = view->isColumnHidden(c) ? 0 : qMax(60, view->columnWidth(c));
        colW << w; totalW += w;
    }
    if (totalW==0) { p.end(); return false; }

    QVector<int> colPx; colPx.reserve(colW.size());
    for (int w: colW) colPx << qRound(double(w)/double(totalW) * content.width());
    int s=0; for (int v: colPx) s+=v; if(!colPx.isEmpty()) colPx.last() += (content.width()-s);

    const int rowH = 22, headerH = 26;
    int y = content.top()+60, pageNo = 1;

    auto drawHeaderRow = [&](){
        p.save(); p.setFont(fHeader);
        int x = content.left();
        for (int c=0;c<view->model()->columnCount();++c) {
            if (view->isColumnHidden(c) || colPx[c]<=0) continue;
            const QString hd = view->model()->headerData(c, Qt::Horizontal).toString();
            p.drawRect(QRect(x, y, colPx[c], headerH));
            p.drawText(QRect(x+4, y, colPx[c]-8, headerH), Qt::AlignLeft|Qt::AlignVCenter, hd);
            x += colPx[c];
        }
        p.restore();
        y += headerH;
    };
    auto ensureSpace = [&](int need){
        if (y + need > content.bottom()-20) {
            drawPageFooter(pageNo);
            pdf.newPage(); pageNo++;
            drawPageHeader(pageNo);
            y = content.top()+60;
            drawHeaderRow();
        }
    };

    drawPageHeader(pageNo);
    drawHeaderRow();

    p.setFont(fCell);
    QFontMetrics fm(fCell);
    for (int r=0;r<view->model()->rowCount();++r) {
        ensureSpace(rowH);
        int x = content.left();
        for (int c=0;c<view->model()->columnCount();++c) {
            if (view->isColumnHidden(c) || colPx[c]<=0) continue;
            const QString raw = view->model()->index(r,c).data().toString();
            const QString txt = fm.elidedText(raw, Qt::ElideRight, colPx[c]-8);
            QRect cell(x, y, colPx[c], rowH);
            p.drawRect(cell);
            p.drawText(cell.adjusted(4,0,-4,0), Qt::AlignLeft|Qt::AlignVCenter, txt);
            x += colPx[c];
        }
        y += rowH;
    }
    drawPageFooter(pageNo);
    p.end();
    return true;
}

/* ========= Stats simple (dialog) ========= */
static void showStatsDialog(QWidget* parent) {
    QSqlQuery q(Database::instance().db());
    q.exec("SELECT COUNT(*), NVL(SUM(montant),0) FROM COMMANDES");
    int total=0; double sum=0.0; if (q.next()) { total=q.value(0).toInt(); sum=q.value(1).toDouble(); }

    QSqlQuery s(Database::instance().db());
    s.exec("SELECT statut, COUNT(*) FROM COMMANDES GROUP BY statut");
    QString repart;
    while (s.next()) {
        repart += QString("%1 : %2\n").arg(s.value(0).toString(), QString::number(s.value(1).toInt()));
    }

    QMessageBox::information(parent, "Statistiques",
        QString("Commandes totales : %1\nMontant total : %2\n\nPar statut:\n%3")
        .arg(total).arg(sum).arg(repart));
}

/* ============================== Constructeur ============================== */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Validateurs
    ui->lineEdit_telLivreur->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^\\+?\\d{8,15}$"), this));
    ui->lineEdit_emailLivreur->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$"), this));
    ui->doubleSpinBox_montant->setDecimals(2);
    ui->doubleSpinBox_montant->setMinimum(0.0);

    // Test DB
    {
        QSqlQuery q(Database::instance().db());
        q.prepare("SELECT 1 FROM DUAL");
        if (q.exec() && q.next()) {
            statusBar()->showMessage("DB OK (driver: " + Database::instance().db().driverName() + ")", 5000);
        } else {
            QMessageBox::warning(this, "Test DB", "SELECT 1 échoué : " + q.lastError().text());
        }
    }

    // Remplissage listes
    refreshLivreurs();
    refreshCommandes();

    ui->tableViewLivreurs->horizontalHeader()->setStretchLastSection(true);
    ui->tableViewCommandes->horizontalHeader()->setStretchLastSection(true);

    // Désactiver Modifier/Supprimer par défaut
    if (ui->pushButton_modifierLivreur)  ui->pushButton_modifierLivreur->setEnabled(false);
    if (ui->pushButton_supprimerLivreur) ui->pushButton_supprimerLivreur->setEnabled(false);
    if (ui->pushButton_modifierCommande) ui->pushButton_modifierCommande->setEnabled(false);
    if (ui->pushButton_supprimerCommande)ui->pushButton_supprimerCommande->setEnabled(false);

    // Double-clic -> remplit formulaire + active boutons
    connect(ui->tableViewLivreurs, &QTableView::doubleClicked, this,
            [this](const QModelIndex &idx){
                if (!idx.isValid()) return;
                fillLivreurFormFromRow(idx.row());
                if (ui->pushButton_modifierLivreur)  ui->pushButton_modifierLivreur->setEnabled(true);
                if (ui->pushButton_supprimerLivreur) ui->pushButton_supprimerLivreur->setEnabled(true);
            });

    connect(ui->tableViewCommandes, &QTableView::doubleClicked, this,
            [this](const QModelIndex &idx){
                if (!idx.isValid()) return;
                fillCommandeFormFromRow(idx.row());
                if (ui->pushButton_modifierCommande) ui->pushButton_modifierCommande->setEnabled(true);
                if (ui->pushButton_supprimerCommande)ui->pushButton_supprimerCommande->setEnabled(true);
            });

    // Recherche live
    connect(ui->lineEdit_searchLivreurs, &QLineEdit::textChanged, this, [this](const QString& s){
        if (m_proxyLivreurs)
            m_proxyLivreurs->setFilterRegularExpression(
                QRegularExpression(s, QRegularExpression::CaseInsensitiveOption));
    });
    connect(ui->lineEdit_searchCommandes, &QLineEdit::textChanged, this, [this](const QString& s){
        if (m_proxyCommandes)
            m_proxyCommandes->setFilterRegularExpression(
                QRegularExpression(s, QRegularExpression::CaseInsensitiveOption));
    });

    /* ===== Menus contextuels ===== */
    ui->tableViewLivreurs->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->tableViewLivreurs, &QWidget::customContextMenuRequested, this,
            [this](const QPoint& pos){
                QMenu m(this);
                QAction *aExport = m.addAction("Exporter PDF…");
                QAction *aReset  = m.addAction("Réinitialiser formulaire");
                QAction *sel = m.exec(ui->tableViewLivreurs->viewport()->mapToGlobal(pos));
                if (!sel) return;
                if (sel == aExport) {
                    on_pushButton_exportLivreursPdf_clicked();
                } else if (sel == aReset) {
                    resetLivreurForm(ui);
                }
            });

    ui->tableViewCommandes->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->tableViewCommandes, &QWidget::customContextMenuRequested, this,
            [this](const QPoint& pos){
                QMenu m(this);
                QAction *aExport = m.addAction("Exporter PDF…");
                QAction *aReset  = m.addAction("Réinitialiser formulaire");
                QAction *aStats  = m.addAction("Voir statistiques");
                QAction *sel = m.exec(ui->tableViewCommandes->viewport()->mapToGlobal(pos));
                if (!sel) return;
                if (sel == aExport) {
                    on_pushButton_exportCommandesPdf_clicked();
                } else if (sel == aReset) {
                    resetCommandeForm(ui);
                } else if (sel == aStats) {
                    showStatsDialog(this);
                }
            });

    /* ===== Dashboard temps réel ===== */
    if (ui->tabDashboard) {
        // Valeurs initiales
        ui->lcdTotalCommandes->display(0);
        ui->lcdChiffreAffaires->display("0.00");
        ui->progressBarLivrees->setRange(0, 1);
        ui->progressBarLivrees->setValue(0);
        ui->labelLivreursActifs->setText("Livreurs Actifs: 0");
        ui->labelClientsTotal->setText("Clients: 0");
        ui->labelDerniereMAJ->setText("Dernière MAJ: --:--");

        auto flash = [](QWidget* w){
            if (!w) return;
            const QString base = w->property("_baseStyle").toString().isEmpty()
                                 ? w->styleSheet()
                                 : w->property("_baseStyle").toString();
            w->setProperty("_baseStyle", base);
            w->setStyleSheet(base + "; border: 2px solid #f1c40f; border-radius:6px;");
            QTimer::singleShot(220, w, [w,base]{ w->setStyleSheet(base); });
        };

        auto refreshDashboard = [this, flash]() {
            QSqlQuery q(Database::instance().db());

            // Total commandes
            int totalCmd = 0;
            q.prepare("SELECT COUNT(*) FROM COMMANDES");
            if (q.exec() && q.next()) totalCmd = q.value(0).toInt();

            // Commandes livrées
            int livrees = 0;
            q.prepare("SELECT COUNT(*) FROM COMMANDES WHERE statut='LIVREE'");
            if (q.exec() && q.next()) livrees = q.value(0).toInt();

            // CA total (only LIVREE)
            double ca = 0.0;
            q.prepare("SELECT NVL(SUM(montant),0) FROM COMMANDES WHERE statut='LIVREE'");
            if (q.exec() && q.next()) ca = q.value(0).toDouble();

            // Livreurs actifs
            int livreursActifs = 0;
            q.prepare("SELECT COUNT(*) FROM LIVREURS WHERE statutActif=1");
            if (q.exec() && q.next()) livreursActifs = q.value(0).toInt();

            // Clients
            int clients = 0;
            q.prepare("SELECT COUNT(*) FROM CLIENTS");
            if (q.exec() && q.next()) clients = q.value(0).toInt();

            // Affichage + mini animation si changement
            int lastTotal = ui->lcdTotalCommandes->property("_last").toInt();
            if (totalCmd != lastTotal) { ui->lcdTotalCommandes->display(totalCmd); flash(ui->lcdTotalCommandes); ui->lcdTotalCommandes->setProperty("_last", totalCmd); }
            else ui->lcdTotalCommandes->display(totalCmd);

            double lastCa = ui->lcdChiffreAffaires->property("_last").toDouble();
            if (qFabs(lastCa - ca) > 0.009) { ui->lcdChiffreAffaires->display(QString::number(ca, 'f', 2)); flash(ui->lcdChiffreAffaires); ui->lcdChiffreAffaires->setProperty("_last", ca); }
            else ui->lcdChiffreAffaires->display(QString::number(ca, 'f', 2));

            if (totalCmd <= 0) { ui->progressBarLivrees->setRange(0,1); ui->progressBarLivrees->setValue(0); }
            else { ui->progressBarLivrees->setRange(0,totalCmd); ui->progressBarLivrees->setValue(livrees); }

            ui->labelLivreursActifs->setText(QString("Livreurs Actifs: %1").arg(livreursActifs));
            ui->labelClientsTotal->setText(QString("Clients: %1").arg(clients));
            ui->labelDerniereMAJ->setText("Dernière MAJ: " + QTime::currentTime().toString("HH:mm:ss"));
        };

        // Timer 5s
        QTimer *dashTimer = new QTimer(this);
        dashTimer->setInterval(5000);
        connect(dashTimer, &QTimer::timeout, this, refreshDashboard);
        dashTimer->start();
        // Premier chargement
        refreshDashboard();
    }
}

MainWindow::~MainWindow() { delete ui; }

/* ===================== Helpers de rafraîchissement ===================== */
void MainWindow::refreshLivreurs() {
    auto *src = (new Livreur())->afficher();
    if (!m_proxyLivreurs) {
        m_proxyLivreurs = new QSortFilterProxyModel(this);
        m_proxyLivreurs->setFilterCaseSensitivity(Qt::CaseInsensitive);
        m_proxyLivreurs->setFilterKeyColumn(-1);
        m_proxyLivreurs->setDynamicSortFilter(true);
        ui->tableViewLivreurs->setModel(m_proxyLivreurs);
        ui->tableViewLivreurs->setSortingEnabled(true);
        ui->tableViewLivreurs->setSelectionBehavior(QAbstractItemView::SelectRows);
        ui->tableViewLivreurs->setSelectionMode(QAbstractItemView::SingleSelection);
    }
    m_proxyLivreurs->setSourceModel(src);
    ui->tableViewLivreurs->resizeColumnsToContents();
    // Combo livreurs actifs (Commandes)
    loadLivreursCombo();
}

void MainWindow::refreshCommandes() {
    auto *src = (new Commande())->afficher();
    if (!m_proxyCommandes) {
        m_proxyCommandes = new QSortFilterProxyModel(this);
        m_proxyCommandes->setFilterCaseSensitivity(Qt::CaseInsensitive);
        m_proxyCommandes->setFilterKeyColumn(-1);
        m_proxyCommandes->setDynamicSortFilter(true);
        ui->tableViewCommandes->setModel(m_proxyCommandes);
        ui->tableViewCommandes->setSortingEnabled(true);
        ui->tableViewCommandes->setSelectionBehavior(QAbstractItemView::SelectRows);
        ui->tableViewCommandes->setSelectionMode(QAbstractItemView::SingleSelection);
    }
    m_proxyCommandes->setSourceModel(src);
    ui->tableViewCommandes->resizeColumnsToContents();
    // Combo clients (Commandes)
    loadClientsCombo();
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

    const QString adr = ui->lineEdit_adresseCmd->text().trimmed();
    if (adr.isEmpty()) { ok = false; err += "Adresse obligatoire.\n"; highlight(ui->lineEdit_adresseCmd, true); }
    else highlight(ui->lineEdit_adresseCmd, false);

    const double m = ui->doubleSpinBox_montant->value();
    if (m < 0.0) { ok = false; err += "Montant doit être ≥ 0.\n"; }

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

    Livreur l(0,
              ui->lineEdit_nomLivreur->text().trimmed(),
              ui->lineEdit_telLivreur->text().trimmed(),
              ui->lineEdit_emailLivreur->text().trimmed(),
              ui->comboBox_typeContrat->currentText().trimmed(),
              ui->checkBox_actif->isChecked() ? 1 : 0);
    if (l.ajouter()) {
        QMessageBox::information(this, "Succès", "Livreur ajouté.");
        refreshLivreurs();
        resetLivreurForm(ui);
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
        resetLivreurForm(ui);
    } else {
        QMessageBox::warning(this, "Suppression refusée",
                             "Ce livreur est peut-être lié à des commandes.\n"
                             "Désassigne/traites les commandes avant de supprimer.");
    }
}

void MainWindow::on_pushButton_modifierLivreur_clicked() {
    const int id = ui->tableViewLivreurs->property("currentIdLivreur").toInt();
    if (id <= 0) {
        QMessageBox::warning(this, "Modification", "Double-clique une ligne du tableau pour charger le formulaire.");
        return;
    }

    Livreur l(0,
              ui->lineEdit_nomLivreur->text().trimmed(),
              ui->lineEdit_telLivreur->text().trimmed(),
              ui->lineEdit_emailLivreur->text().trimmed(),
              ui->comboBox_typeContrat->currentText().trimmed(),
              ui->checkBox_actif->isChecked() ? 1 : 0);
    if (l.modifier(id)) {
        QMessageBox::information(this, "Succès", "Livreur modifié.");
        refreshLivreurs();
        resetLivreurForm(ui);
    } else {
        QMessageBox::critical(this, "Erreur", "Échec modification (unicité email ?).");
    }
}

/* Boutons : RESET & EXPORT (Livreurs) */
void MainWindow::on_pushButton_resetLivreur_clicked() { resetLivreurForm(ui); }
void MainWindow::on_pushButton_exportLivreursPdf_clicked() {
    exportViewToPdfStructured(ui->tableViewLivreurs, this, "Liste des Livreurs");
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
    QString fkErr;
    if (!checkFKCommande(fkErr)) {
        QMessageBox::warning(this, "Référence invalide", fkErr);
        return;
    }

    QVariant dls;
    if (!ui->checkBox_dls_null->isChecked())
        dls = ui->dateEdit_dls->date();

    QVariant idLiv;
    if (!ui->checkBox_idLivreur_null->isChecked() && ui->comboBox_livreur->count() > 0)
        idLiv = ui->comboBox_livreur->currentData().toInt();

    Commande c(0, QVariant(), dls,
               ui->comboBox_statut->currentText(),
               ui->doubleSpinBox_montant->value(),
               ui->lineEdit_adresseCmd->text().trimmed(),
               ui->lineEdit_commentaires->text().trimmed(),
               ui->comboBox_client->currentData().toInt(),
               idLiv);
    if (c.ajouter()) {
        QMessageBox::information(this, "Succès", "Commande ajoutée.");
        refreshCommandes();
        resetCommandeForm(ui);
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
    const int id  = m->index(row, 0).data().toInt();

    Commande c;
    if (c.supprimer(id)) {
        QMessageBox::information(this, "Succès", "Commande supprimée.");
        refreshCommandes();
        resetCommandeForm(ui);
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
    QString fkErr;
    if (!checkFKCommande(fkErr)) {
        QMessageBox::warning(this, "Référence invalide", fkErr);
        return;
    }

    QVariant dls;
    if (!ui->checkBox_dls_null->isChecked())
        dls = ui->dateEdit_dls->date();

    QVariant idLiv;
    if (!ui->checkBox_idLivreur_null->isChecked() && ui->comboBox_livreur->count() > 0)
        idLiv = ui->comboBox_livreur->currentData().toInt();

    Commande c(0, QVariant(), dls,
               ui->comboBox_statut->currentText(),
               ui->doubleSpinBox_montant->value(),
               ui->lineEdit_adresseCmd->text().trimmed(),
               ui->lineEdit_commentaires->text().trimmed(),
               ui->comboBox_client->currentData().toInt(),
               idLiv);
    if (c.modifier(id)) {
        QMessageBox::information(this, "Succès", "Commande modifiée.");
        refreshCommandes();
        resetCommandeForm(ui);
    } else {
        QMessageBox::critical(this, "Erreur", "Échec modification (FK client/livreur ?).");
    }
}

/* Boutons : RESET & EXPORT (Commandes) */
void MainWindow::on_pushButton_resetCommande_clicked() { resetCommandeForm(ui); }
void MainWindow::on_pushButton_exportCommandesPdf_clicked() {
    exportViewToPdfStructured(ui->tableViewCommandes, this, "Liste des Commandes");
}

/* ============ Remplissage depuis la table (Commande) ============ */
/* Indices alignés avec Commande::afficher()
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

    setComboById(ui->comboBox_client, idClient);
    if (idLivreurV.isNull()) {
        ui->checkBox_idLivreur_null->setChecked(true);
        ui->comboBox_livreur->setCurrentIndex(-1);
    } else {
        ui->checkBox_idLivreur_null->setChecked(false);
        setComboById(ui->comboBox_livreur, idLivreurV.toInt());
    }

    ui->tableViewCommandes->setProperty("currentIdCommande", id);
}

/* =========================== Chargement Combos & Utils =========================== */
void MainWindow::loadClientsCombo() {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT idClient, nom FROM CLIENTS ORDER BY nom");
    ui->comboBox_client->clear();
    if (q.exec()) {
        while (q.next()) {
            const int id = q.value(0).toInt();
            const QString nom = q.value(1).toString();
            ui->comboBox_client->addItem(QString::number(id) + " - " + nom, id);
        }
    }
    ui->comboBox_client->setEnabled(ui->comboBox_client->count() > 0);
}

void MainWindow::loadLivreursCombo() {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT idLivreur, nom FROM LIVREURS WHERE statutActif = 1 ORDER BY nom");
    ui->comboBox_livreur->clear();
    if (q.exec()) {
        while (q.next()) {
            const int id = q.value(0).toInt();
            const QString nom = q.value(1).toString();
            ui->comboBox_livreur->addItem(QString::number(id) + " - " + nom, id);
        }
    }
    ui->comboBox_livreur->setEnabled(ui->comboBox_livreur->count() > 0);
}

void MainWindow::setComboById(QComboBox* cb, int id) {
    for (int i = 0; i < cb->count(); ++i) {
        if (cb->itemData(i).toInt() == id) {
            cb->setCurrentIndex(i);
            return;
        }
    }
}

bool MainWindow::checkFKCommande(QString &err) {
    err.clear();
    if (ui->comboBox_client->count() == 0) {
        err = "Aucun client disponible. Créez un client dans la base.";
        return false;
    }
    const int idClient = ui->comboBox_client->currentData().toInt();
    if (!rowExists("CLIENTS", "idClient", idClient)) {
        err = "Client inexistant (ID " + QString::number(idClient) + ").";
        return false;
    }
    if (!ui->checkBox_idLivreur_null->isChecked()) {
        if (ui->comboBox_livreur->count() == 0) {
            err = "Aucun livreur actif disponible.";
            return false;
        }
        const int idLiv = ui->comboBox_livreur->currentData().toInt();
        if (!rowExists("LIVREURS", "idLivreur", idLiv)) {
            err = "Livreur inexistant (ID " + QString::number(idLiv) + ").";
            return false;
        }
    }
    return true;
}

static void resetClientForm(Ui::MainWindow* ui) {
    ui->lineEdit_nomClient->clear();
    ui->lineEdit_telClient->clear();
    ui->lineEdit_emailClient->clear();
    ui->lineEdit_adresseClient->clear();
    if (ui->pushButton_modifierClient)  ui->pushButton_modifierClient->setEnabled(false);
    if (ui->pushButton_supprimerClient) ui->pushButton_supprimerClient->setEnabled(false);
}

// === Export PDF (réutilisé) ===
static bool exportViewToPdfStructured(QTableView *view, QWidget* parent, const QString &title);

// ==================== Clients ====================
void MainWindow::refreshClients() {
    auto *src = (new Client())->afficher();
    if (!m_proxyClients) {
        m_proxyClients = new QSortFilterProxyModel(this);
        m_proxyClients->setFilterCaseSensitivity(Qt::CaseInsensitive);
        m_proxyClients->setFilterKeyColumn(-1);
        m_proxyClients->setDynamicSortFilter(true);
        ui->tableViewClients->setModel(m_proxyClients);
        ui->tableViewClients->setSortingEnabled(true);
        ui->tableViewClients->setSelectionBehavior(QAbstractItemView::SelectRows);
        ui->tableViewClients->setSelectionMode(QAbstractItemView::SingleSelection);
    }
    m_proxyClients->setSourceModel(src);
    ui->tableViewClients->resizeColumnsToContents();
    loadClientsCombo();
}

void MainWindow::fillClientFormFromRow(int row) {
    auto *m = ui->tableViewClients->model();
    if (!m || row < 0 || row >= m->rowCount()) return;

    const int id = m->index(row, 0).data().toInt();
    const QString nom = m->index(row, 1).data().toString();
    const QString tel = m->index(row, 2).data().toString();
    const QString email = m->index(row, 3).data().toString();
    const QString adr = m->index(row, 4).data().toString();

    ui->lineEdit_nomClient->setText(nom);
    ui->lineEdit_telClient->setText(tel);
    ui->lineEdit_emailClient->setText(email);
    ui->lineEdit_adresseClient->setText(adr);

    ui->tableViewClients->setProperty("currentIdClient", id);
}

void MainWindow::on_pushButton_ajouterClient_clicked() {
    Client c(0,
             ui->lineEdit_nomClient->text().trimmed(),
             ui->lineEdit_telClient->text().trimmed(),
             ui->lineEdit_emailClient->text().trimmed(),
             ui->lineEdit_adresseClient->text().trimmed());
    if (c.ajouter()) {
        QMessageBox::information(this, "Succès", "Client ajouté.");
        refreshClients();
        resetClientForm(ui);
    } else {
        QMessageBox::critical(this, "Erreur", "Échec ajout client.");
    }
}

void MainWindow::on_pushButton_supprimerClient_clicked() {
    auto *m = ui->tableViewClients->model();
    auto idx = ui->tableViewClients->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::warning(this, "Suppression", "Sélectionne une ligne.");
        return;
    }
    const int id = m->index(idx.row(), 0).data().toInt();
    Client c;
    if (c.supprimer(id)) {
        QMessageBox::information(this, "Succès", "Client supprimé.");
        refreshClients();
        resetClientForm(ui);
    } else {
        QMessageBox::warning(this, "Suppression refusée", "Client lié à des commandes.");
    }
}

void MainWindow::on_pushButton_modifierClient_clicked() {
    const int id = ui->tableViewClients->property("currentIdClient").toInt();
    if (id <= 0) {
        QMessageBox::warning(this, "Modification", "Double-clique une ligne pour charger.");
        return;
    }
    Client c(0,
             ui->lineEdit_nomClient->text().trimmed(),
             ui->lineEdit_telClient->text().trimmed(),
             ui->lineEdit_emailClient->text().trimmed(),
             ui->lineEdit_adresseClient->text().trimmed());
    if (c.modifier(id)) {
        QMessageBox::information(this, "Succès", "Client modifié.");
        refreshClients();
        resetClientForm(ui);
    } else {
        QMessageBox::critical(this, "Erreur", "Échec modification client.");
    }
}

void MainWindow::on_pushButton_resetClient_clicked() { resetClientForm(ui); }

void MainWindow::on_pushButton_exportClientsPdf_clicked() {
    exportViewToPdfStructured(ui->tableViewClients, this, "Liste des Clients");
}
