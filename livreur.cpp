#include "models/livreur.h"
#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QObject>

Livreur::Livreur(int id, QString nom, QString tel, QString email, QString typeContrat, int actif)
    : m_id(id), m_nom(nom), m_tel(tel), m_email(email), m_typeContrat(typeContrat), m_actif(actif) {}

bool Livreur::ajouter() {
    QSqlQuery q(Database::instance().db());
    q.prepare("INSERT INTO LIVREURS(nom, tel, email, typeContrat, statutActif) "
              "VALUES(:nom, :tel, :email, :type, :actif)");
    q.bindValue(":nom", m_nom);
    q.bindValue(":tel", m_tel);
    q.bindValue(":email", m_email);
    q.bindValue(":type", m_typeContrat);
    q.bindValue(":actif", m_actif);
    return q.exec();
}

bool Livreur::modifier(int id) {
    QSqlQuery q(Database::instance().db());
    q.prepare("UPDATE LIVREURS SET nom=:nom, tel=:tel, email=:email, "
              "typeContrat=:type, statutActif=:actif WHERE idLivreur=:id");
    q.bindValue(":nom", m_nom);
    q.bindValue(":tel", m_tel);
    q.bindValue(":email", m_email);
    q.bindValue(":type", m_typeContrat);
    q.bindValue(":actif", m_actif);
    q.bindValue(":id", id);
    return q.exec();
}

QSqlQueryModel* Livreur::afficher() {
    auto *model = new QSqlQueryModel();
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT idLivreur, nom, tel, email, typeContrat, statutActif FROM LIVREURS");
    q.exec();
    model->setQuery(q);
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Téléphone"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Email"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Contrat"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Actif"));
    return model;
}

bool Livreur::supprimer(int id) {
    // Garde-fou : ref. dans COMMANDES → refuser proprement
    QSqlQuery chk(Database::instance().db());
    chk.prepare("SELECT COUNT(*) FROM COMMANDES WHERE idLivreur=:id AND ROWNUM=1");
    chk.bindValue(":id", id);
    if (chk.exec() && chk.next() && chk.value(0).toInt() > 0) {
        return false;
    }
    QSqlQuery q(Database::instance().db());
    q.prepare("DELETE FROM LIVREURS WHERE idLivreur=:id");
    q.bindValue(":id", id);
    return q.exec();
}
