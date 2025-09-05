#include "client.h"
#include "database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QComboBox>
#include <QRegularExpression>
#include <QDebug>

// Constructeurs
Client::Client()
    : m_idClient(0), m_nom(""), m_telephone(""), m_email(""), m_adresse("")
{
}

Client::Client(int idClient, const QString &nom, const QString &telephone,
               const QString &email, const QString &adresse)
    : m_idClient(idClient), m_nom(nom.trimmed()), m_telephone(telephone.trimmed()),
      m_email(email.trimmed()), m_adresse(adresse.trimmed())
{
}

// Méthodes CRUD
bool Client::ajouter()
{
    QString erreur;
    if (!validerDonnees(erreur)) {
        qDebug() << "Validation échouée:" << erreur;
        return false;
    }

    // Vérification unicité email si non vide
    if (!m_email.isEmpty() && emailExiste(m_email)) {
        qDebug() << "Email déjà existant:" << m_email;
        return false;
    }

    QSqlQuery query(Database::instance().db());
    query.prepare("INSERT INTO CLIENTS (nom, telephone, email, adresse) VALUES (:nom, :tel, :email, :adresse)");

    query.bindValue(":nom", m_nom.isEmpty() ? QVariant() : m_nom);
    query.bindValue(":tel", m_telephone.isEmpty() ? QVariant() : m_telephone);
    query.bindValue(":email", m_email.isEmpty() ? QVariant() : m_email);
    query.bindValue(":adresse", m_adresse.isEmpty() ? QVariant() : m_adresse);

    bool success = query.exec();
    if (!success) {
        qDebug() << "Erreur ajout client:" << query.lastError().text();
    }

    return success;
}

bool Client::modifier(int idClient)
{
    QString erreur;
    if (!validerDonnees(erreur)) {
        qDebug() << "Validation échouée:" << erreur;
        return false;
    }

    // Vérification unicité email si non vide (exclure l'ID actuel)
    if (!m_email.isEmpty() && emailExiste(m_email, idClient)) {
        qDebug() << "Email déjà existant pour un autre client:" << m_email;
        return false;
    }

    QSqlQuery query(Database::instance().db());
    query.prepare("UPDATE CLIENTS SET nom = :nom, telephone = :tel, email = :email, adresse = :adresse WHERE idClient = :id");

    query.bindValue(":nom", m_nom.isEmpty() ? QVariant() : m_nom);
    query.bindValue(":tel", m_telephone.isEmpty() ? QVariant() : m_telephone);
    query.bindValue(":email", m_email.isEmpty() ? QVariant() : m_email);
    query.bindValue(":adresse", m_adresse.isEmpty() ? QVariant() : m_adresse);
    query.bindValue(":id", idClient);

    bool success = query.exec();
    if (!success) {
        qDebug() << "Erreur modification client:" << query.lastError().text();
    }

    return success;
}

bool Client::supprimer(int idClient)
{
    // Vérifier s'il y a des commandes liées
    int nombreCommandesLiees = getNombreCommandesLiees(idClient);
    if (nombreCommandesLiees > 0) {
        qDebug() << "Impossible de supprimer le client: il a" << nombreCommandesLiees << "commande(s) liée(s)";
        return false;
    }

    QSqlQuery query(Database::instance().db());
    query.prepare("DELETE FROM CLIENTS WHERE idClient = :id");
    query.bindValue(":id", idClient);

    bool success = query.exec();
    if (!success) {
        qDebug() << "Erreur suppression client:" << query.lastError().text();
    }

    return success;
}

QSqlQueryModel* Client::afficher() const
{
    QSqlQueryModel* model = new QSqlQueryModel();

    model->setQuery("SELECT idClient AS \"ID\", "
                   "nom AS \"Nom\", "
                   "telephone AS \"Téléphone\", "
                   "email AS \"Email\", "
                   "adresse AS \"Adresse\" "
                   "FROM CLIENTS ORDER BY nom", Database::instance().db());

    if (model->lastError().isValid()) {
        qDebug() << "Erreur lors de l'affichage des clients:" << model->lastError().text();
    }

    return model;
}

// Méthodes utilitaires pour l'interface
void Client::remplirComboBox(QComboBox* comboBox) const
{
    if (!comboBox) return;

    comboBox->clear();

    QSqlQuery query(Database::instance().db());
    query.prepare("SELECT idClient, nom FROM CLIENTS ORDER BY nom");

    if (query.exec()) {
        while (query.next()) {
            int id = query.value(0).toInt();
            QString nom = query.value(1).toString();
            QString displayText = QString::number(id) + " - " + (nom.isEmpty() ? "Sans nom" : nom);
            comboBox->addItem(displayText, id);
        }
    } else {
        qDebug() << "Erreur lors du remplissage de la ComboBox clients:" << query.lastError().text();
    }

    comboBox->setEnabled(comboBox->count() > 0);
}

bool Client::emailExiste(const QString &email, int excludeId) const
{
    if (email.isEmpty()) return false;

    QSqlQuery query(Database::instance().db());

    if (excludeId > 0) {
        query.prepare("SELECT 1 FROM CLIENTS WHERE UPPER(email) = UPPER(:email) AND idClient != :excludeId");
        query.bindValue(":excludeId", excludeId);
    } else {
        query.prepare("SELECT 1 FROM CLIENTS WHERE UPPER(email) = UPPER(:email)");
    }

    query.bindValue(":email", email);

    return query.exec() && query.next();
}

// Méthodes statiques
bool Client::clientExiste(int idClient)
{
    QSqlQuery query(Database::instance().db());
    query.prepare("SELECT 1 FROM CLIENTS WHERE idClient = :id");
    query.bindValue(":id", idClient);

    return query.exec() && query.next();
}

int Client::getNombreCommandesLiees(int idClient)
{
    QSqlQuery query(Database::instance().db());
    query.prepare("SELECT COUNT(*) FROM COMMANDES WHERE idClient = :id");
    query.bindValue(":id", idClient);

    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }

    return 0;
}

// Méthodes privées de validation
bool Client::validerDonnees(QString &erreur) const
{
    erreur.clear();
    bool isValid = true;

    // Le nom est optionnel dans la base mais recommandé
    if (m_nom.isEmpty()) {
        // Juste un warning, pas bloquant
        qDebug() << "Warning: Nom client vide";
    }

    // Validation téléphone (si fourni)
    if (!m_telephone.isEmpty() && !validerTelephone(m_telephone)) {
        erreur += "Format téléphone invalide (attendu: 8-15 chiffres avec + optionnel).\n";
        isValid = false;
    }

    // Validation email (si fourni)
    if (!m_email.isEmpty() && !validerEmail(m_email)) {
        erreur += "Format email invalide.\n";
        isValid = false;
    }

    return isValid;
}

bool Client::validerEmail(const QString &email) const
{
    if (email.isEmpty()) return true; // Email optionnel

    QRegularExpression regex("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$");
    return regex.match(email).hasMatch();
}

bool Client::validerTelephone(const QString &telephone) const
{
    if (telephone.isEmpty()) return true; // Téléphone optionnel

    QRegularExpression regex("^\\+?\\d{8,15}$");
    return regex.match(telephone).hasMatch();
}
