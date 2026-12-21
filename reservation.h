#ifndef RESERVATION_H
#define RESERVATION_H

#include <QString>
#include <QStringList>
#include <QDate>
#include <QImage>
#include <QSqlQueryModel>

// Criteres combines des metiers : recherche + filtre + tri
struct CriteresReservation
{
    QString champRecherche = "REFERENCE";   // REFERENCE, CLIENT ou CHAMBRE
    QString texte;                          // texte recherche (vide = pas de recherche)
    QString statut;                         // vide = tous
    bool filtrePeriode = false;             // true = on filtre entre periodeDu et periodeAu
    QDate periodeDu, periodeAu;
    QString colonneTri = "DATE_RESERVATION"; // DATE_RESERVATION, DATE_ARRIVEE ou PRIX_TOTAL
    bool croissant = false;
};

// Une ligne des listes deroulantes "Client" et "Chambre" du formulaire
struct ChoixListe
{
    QString valeur;     // ce qui est enregistre en base (id du client, numero de chambre)
    QString libelle;    // ce que l'utilisateur voit
    int capacite = 0;   // chambre seulement
    double prixNuit = 0; // chambre seulement
};

class Reservation
{
public:
    // Les 3 statuts du cahier des charges (un seul endroit a changer si la base ecrit autrement)
    inline static const QString STATUT_CONFIRMEE = "Confirmée";
    inline static const QString STATUT_ATTENTE = "En attente";
    inline static const QString STATUT_ANNULEE = "Annulée";
    static QStringList statuts() { return {STATUT_CONFIRMEE, STATUT_ATTENTE, STATUT_ANNULEE}; }

    Reservation() {}
    Reservation(const QString &idClient, const QString &numChambre, const QDate &dateArrivee,
                const QDate &dateDepart, int nbPersonnes, double prixTotal, const QString &statut);

    // ----- CRUD -----
    bool ajouter();                                                         // Create
    static QSqlQueryModel *afficher(const CriteresReservation &c = {});     // Read (+ metiers 1, 2, 3)
    bool modifier(const QString &reference);                                // Update
    static bool supprimer(const QString &reference);                        // Delete

    // ----- Metiers -----
    static bool annuler(const QString &reference);                          // annulation (metier 5)
    static QString contenuQr(const QString &reference);                     // metier 4 : texte du QR code
    static QImage imageQr(const QString &texte, int taille = 300);          // metier 4 : dessin du QR code
    static QSqlQueryModel *historique(const QString &reference = QString()); // metier 5 : consultation
    static bool tableHistoriqueExiste();

    // ----- Regles de gestion -----
    static bool chambreDisponible(const QString &numChambre, const QDate &arrivee,
                                  const QDate &depart, const QString &referenceIgnoree = QString());
    static bool estAnnulee(const QString &statut);

    // ----- Outils -----
    bool chargerDepuisBase(const QString &reference);
    static QList<ChoixListe> clients();
    static QList<ChoixListe> chambres();
    inline static QString derniereErreur;

    // ----- Getters -----
    QString getReference() const { return reference; }
    QString getIdClient() const { return idClient; }
    QString getNumChambre() const { return numChambre; }
    QDate getDateReservation() const { return dateReservation; }
    QDate getDateArrivee() const { return dateArrivee; }
    QDate getDateDepart() const { return dateDepart; }
    int getNbPersonnes() const { return nbPersonnes; }
    double getPrixTotal() const { return prixTotal; }
    QString getStatut() const { return statut; }

private:
    QString reference, idClient, numChambre, statut;
    QDate dateReservation, dateArrivee, dateDepart;
    int nbPersonnes = 1;
    double prixTotal = 0;

    static QString prochaineReference();
    static bool colonneExiste(const QString &table, const QString &colonne);
    static bool enregistrerHistorique(const QString &reference, const QString &typeAction,
                                      const QString &details);
    static QString nomClient(const QString &idClient);
};

#endif // RESERVATION_H
