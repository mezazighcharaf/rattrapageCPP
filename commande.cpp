#include "models/commande.h"
#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QObject>
#include <QMetaType>

Commande::Commande(int id, const QVariant& dateCreation, const QVariant& dateLivSouhaitee,
                   const QString& statut, double montant, const QString& adresse,
                   const QString& commentaires, int idClient, const QVariant& idLivreurNullable)
    : m_id(id), m_dateCreation(dateCreation), m_dls(dateLivSouhaitee), m_statut(statut),
      m_montant(montant), m_adresse(adresse), m_commentaires(commentaires),
      m_idClient(idClient), m_idLivreur(idLivreurNullable) {}

bool Commande::ajouter() {
    QSqlQuery q(Database::instance().db());
    q.prepare("INSERT INTO COMMANDES(dateLivraisonSouhaitee, statut, montant, adresseLivraison, "
              "commentaires, idClient, idLivreur) "
              "VALUES(:dls, :statut, :montant, :adresse, :com, :idClient, :idLivreur)");

    if (m_dls.isNull()) q.bindValue(":dls", QVariant(QMetaType(QMetaType::QDate)));
    else q.bindValue(":dls", m_dls);

    q.bindValue(":statut", m_statut);
    q.bindValue(":montant", m_montant);
    q.bindValue(":adresse", m_adresse);
    q.bindValue(":com", m_commentaires);
    q.bindValue(":idClient", m_idClient);

    if (m_idLivreur.isNull()) q.bindValue(":idLivreur", QVariant(QMetaType(QMetaType::Int)));
    else q.bindValue(":idLivreur", m_idLivreur);

    return q.exec();
}

bool Commande::modifier(int id) {
    QSqlQuery q(Database::instance().db());
    q.prepare("UPDATE COMMANDES SET dateLivraisonSouhaitee=:dls, statut=:statut, montant=:montant, "
              "adresseLivraison=:adresse, commentaires=:com, idClient=:idClient, idLivreur=:idLivreur "
              "WHERE idCommande=:id");

    if (m_dls.isNull()) q.bindValue(":dls", QVariant(QMetaType(QMetaType::QDate)));
    else q.bindValue(":dls", m_dls);

    q.bindValue(":statut", m_statut);
    q.bindValue(":montant", m_montant);
    q.bindValue(":adresse", m_adresse);
    q.bindValue(":com", m_commentaires);
    q.bindValue(":idClient", m_idClient);

    if (m_idLivreur.isNull()) q.bindValue(":idLivreur", QVariant(QMetaType(QMetaType::Int)));
    else q.bindValue(":idLivreur", m_idLivreur);

    q.bindValue(":id", id);
    return q.exec();
}

QSqlQueryModel* Commande::afficher() {
    auto *model = new QSqlQueryModel();
    QSqlQuery q(Database::instance().db());

    // Ordre des colonnes pensé pour l'UI (indices 0..8) — utilisé par MainWindow::fillCommandeFormFromRow
    q.prepare(R"(SELECT
                    idCommande,                -- 0
                    dateCreation,              -- 1
                    dateLivraisonSouhaitee,    -- 2
                    statut,                    -- 3
                    montant,                   -- 4
                    adresseLivraison,          -- 5
                    commentaires,              -- 6
                    idClient,                  -- 7
                    idLivreur                  -- 8
                 FROM COMMANDES
                 ORDER BY idCommande DESC)");
    q.exec();
    model->setQuery(q);

    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Création"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Liv. souhaitée"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Statut"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Montant"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Adresse"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("Commentaires"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("ID Client"));
    model->setHeaderData(8, Qt::Horizontal, QObject::tr("ID Livreur"));

    return model;
}

bool Commande::supprimer(int id) {
    QSqlQuery q(Database::instance().db());
    q.prepare("DELETE FROM COMMANDES WHERE idCommande=:id");
    q.bindValue(":id", id);
    return q.exec();
}
