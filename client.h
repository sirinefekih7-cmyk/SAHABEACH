#ifndef CLIENT_H
#define CLIENT_H

#include <QString>
#include <QStringList>
#include <QDate>
#include <QSqlQueryModel>

// Criteres combines des metiers : recherche + filtre + tri
struct CriteresClient
{
    QString champRecherche = "NOM";   // NOM, PRENOM, TELEPHONE ou EMAIL
    QString texte;                    // texte recherche (vide = pas de recherche)
    QString nationalite;              // vide = toutes
    QString statut;                   // vide = tous
    int historique = 0;               // 0 = tous, 1 = avec reservations, 2 = sans reservation
    QString colonneTri = "NOM";       // NOM, DATE_INSCRIPTION ou NB_SEJOURS
    bool croissant = true;
};

class Client
{
public:
    Client() {}
    Client(const QString &nom, const QString &prenom, const QString &telephone,
           const QString &email, const QString &adresse, const QString &nationalite,
           const QString &statut, const QDate &dateInscription, const QString &photo);

    // ----- CRUD -----
    bool ajouter();                                                    // Create
    static QSqlQueryModel *afficher(const CriteresClient &c = {});     // Read (+ metiers 1, 2, 3)
    bool modifier(int id);                                             // Update
    static bool supprimer(int id);                                     // Delete

    // ----- Metiers -----
    static QStringList nationalites();                  // valeurs du filtre par nationalite
    static int nombreSejours(int id);                   // calcule depuis RESERVATION
    static bool exporterFiche(int id, const QString &fichier, bool formatWord); // metier 5
    static QString dossierPhotos();                     // metier 4 : ou sont rangees les photos

    // ----- Outils -----
    bool chargerDepuisBase(int id);
    inline static QString derniereErreur;

    // ----- Getters -----
    QString getNom() const { return nom; }
    QString getPrenom() const { return prenom; }
    QString getTelephone() const { return telephone; }
    QString getEmail() const { return email; }
    QString getAdresse() const { return adresse; }
    QString getNationalite() const { return nationalite; }
    QString getStatut() const { return statut; }
    QDate getDateInscription() const { return dateInscription; }
    QString getPhoto() const { return photo; }

private:
    QString nom, prenom, telephone, email, adresse, nationalite, statut, photo;
    QDate dateInscription;
};

#endif // CLIENT_H
