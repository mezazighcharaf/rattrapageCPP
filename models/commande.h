#ifndef COMMANDE_H
#define COMMANDE_H

#include <QString>
#include <QVariant>
#include <QSqlQueryModel>

class Commande {
public:
    Commande() = default;
    Commande(int id,
             const QVariant& dateCreation,
             const QVariant& dateLivSouhaitee,
             const QString& statut,
             double montant,
             const QString& adresse,
             const QString& commentaires,
             int idClient,
             const QVariant& idLivreurNullable);

    bool ajouter();
    bool modifier(int id);             // 🔹 update
    QSqlQueryModel* afficher();
    bool supprimer(int id);

private:
    int       m_id = 0;
    QVariant  m_dateCreation;
    QVariant  m_dls;
    QString   m_statut;
    double    m_montant = 0.0;
    QString   m_adresse;
    QString   m_commentaires;
    int       m_idClient = 0;
    QVariant  m_idLivreur;
};

#endif // COMMANDE_H
