#ifndef LIVREUR_H
#define LIVREUR_H

#include <QString>
#include <QSqlQueryModel>

class Livreur {
public:
    Livreur() = default;
    Livreur(int id, QString nom, QString tel, QString email, QString typeContrat, int actif);

    bool ajouter();
    bool modifier(int id);            // 🔹 update
    QSqlQueryModel* afficher();
    bool supprimer(int id);

private:
    int     m_id = 0;
    QString m_nom;
    QString m_tel;
    QString m_email;
    QString m_typeContrat;
    int     m_actif = 1;
};

#endif // LIVREUR_H
