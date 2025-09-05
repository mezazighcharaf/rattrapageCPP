#ifndef CLIENT_H
#define CLIENT_H

#include <QString>
#include <QVariant>

QT_BEGIN_NAMESPACE
class QSqlQueryModel;
class QComboBox;
QT_END_NAMESPACE

class Client
{
private:
    int m_idClient;
    QString m_nom;
    QString m_telephone;
    QString m_email;
    QString m_adresse;

public:
    // Constructeurs
    Client();
    Client(int idClient, const QString &nom, const QString &telephone,
           const QString &email, const QString &adresse);

    // Getters
    int getIdClient() const { return m_idClient; }
    QString getNom() const { return m_nom; }
    QString getTelephone() const { return m_telephone; }
    QString getEmail() const { return m_email; }
    QString getAdresse() const { return m_adresse; }

    // Setters
    void setIdClient(int idClient) { m_idClient = idClient; }
    void setNom(const QString &nom) { m_nom = nom; }
    void setTelephone(const QString &telephone) { m_telephone = telephone; }
    void setEmail(const QString &email) { m_email = email; }
    void setAdresse(const QString &adresse) { m_adresse = adresse; }

    // Méthodes CRUD
    bool ajouter();
    bool modifier(int idClient);
    bool supprimer(int idClient);
    QSqlQueryModel* afficher() const;

    // Méthodes utilitaires pour l'interface
    void remplirComboBox(QComboBox* comboBox) const;
    bool emailExiste(const QString &email, int excludeId = -1) const;

    // Méthode statique pour vérifier l'existence d'un client
    static bool clientExiste(int idClient);

    // Méthode pour obtenir le nombre de commandes liées à un client
    static int getNombreCommandesLiees(int idClient);

private:
    // Méthodes privées de validation
    bool validerDonnees(QString &erreur) const;
    bool validerEmail(const QString &email) const;
    bool validerTelephone(const QString &telephone) const;
};

#endif // CLIENT_H
