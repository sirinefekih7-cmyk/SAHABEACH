#include "reservation.h"
#include "qrcodegen.hpp"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QPainter>
#include <utility>

Reservation::Reservation(const QString &idClient, const QString &numChambre, const QDate &dateArrivee,
                         const QDate &dateDepart, int nbPersonnes, double prixTotal, const QString &statut)
    : idClient(idClient), numChambre(numChambre), statut(statut),
      dateReservation(QDate::currentDate()), dateArrivee(dateArrivee), dateDepart(dateDepart),
      nbPersonnes(nbPersonnes), prixTotal(prixTotal)
{
}

// =============================== CRUD ===============================

bool Reservation::ajouter()
{
    QSqlDatabase db = QSqlDatabase::database();
    reference = prochaineReference();
    dateReservation = QDate::currentDate();

    db.transaction();
    QSqlQuery q;
    q.prepare("INSERT INTO RESERVATION (REFERENCE, DATE_RESERVATION, DATE_ARRIVEE, DATE_DEPART, "
              "NB_PERSONNES, PRIX_TOTAL, STATUT, ID_CLIENT, NUM_CHAMBRE) "
              "VALUES (:ref, TRUNC(SYSDATE), TO_DATE(:arrivee, 'YYYY-MM-DD'), "
              "TO_DATE(:depart, 'YYYY-MM-DD'), :nb, :prix, :statut, :client, :chambre)");
    q.bindValue(":ref", reference);
    q.bindValue(":arrivee", dateArrivee.toString("yyyy-MM-dd"));
    q.bindValue(":depart", dateDepart.toString("yyyy-MM-dd"));
    q.bindValue(":nb", nbPersonnes);
    q.bindValue(":prix", prixTotal);
    q.bindValue(":statut", statut);
    q.bindValue(":client", idClient);
    q.bindValue(":chambre", numChambre);

    if (!q.exec()) {
        derniereErreur = q.lastError().text();
        db.rollback();
        return false;
    }

    // Metier 5 : chaque action est enregistree automatiquement dans l'historique
    enregistrerHistorique(reference, "CREATION",
                          "Client " + nomClient(idClient) + ", chambre " + numChambre + ", du "
                          + dateArrivee.toString("dd/MM/yyyy") + " au " + dateDepart.toString("dd/MM/yyyy")
                          + ", " + QString::number(nbPersonnes) + " pers., "
                          + QString::number(prixTotal, 'f', 2) + " DT, statut " + statut);
    db.commit();

    // Metier 4 : le texte du QR code est range dans la colonne QR_CODE (si elle existe)
    if (colonneExiste("RESERVATION", "QR_CODE")) {
        QSqlQuery qr;
        qr.prepare("UPDATE RESERVATION SET QR_CODE = :qr WHERE REFERENCE = :ref");
        qr.bindValue(":qr", contenuQr(reference));
        qr.bindValue(":ref", reference);
        qr.exec();
    }
    derniereErreur.clear();
    return true;
}

// Lecture de la liste, avec la recherche (metier 1), le tri (metier 2)
// et les filtres (metier 3) appliques en une seule requete.
QSqlQueryModel *Reservation::afficher(const CriteresReservation &c)
{
    QString sql =
        "SELECT R.REFERENCE, C.NOM || ' ' || C.PRENOM, R.NUM_CHAMBRE, "
        "TO_CHAR(R.DATE_RESERVATION, 'DD/MM/YYYY'), TO_CHAR(R.DATE_ARRIVEE, 'DD/MM/YYYY'), "
        "TO_CHAR(R.DATE_DEPART, 'DD/MM/YYYY'), R.NB_PERSONNES, R.PRIX_TOTAL, R.STATUT "
        "FROM RESERVATION R JOIN CLIENT C ON C.ID_CLIENT = R.ID_CLIENT WHERE 1 = 1 ";

    // Metier 1 : recherche avancee par reference, nom du client ou numero de chambre
    if (!c.texte.isEmpty()) {
        if (c.champRecherche == "CLIENT")
            sql += "AND UPPER(C.NOM || ' ' || C.PRENOM) LIKE UPPER(:texte) ";
        else if (c.champRecherche == "CHAMBRE")
            sql += "AND UPPER(TO_CHAR(R.NUM_CHAMBRE)) LIKE UPPER(:texte) ";
        else
            sql += "AND UPPER(TO_CHAR(R.REFERENCE)) LIKE UPPER(:texte) ";
    }

    // Metier 3 : filtre par statut et par periode
    // (periode = les sejours qui touchent l'intervalle choisi)
    if (!c.statut.isEmpty())
        sql += "AND R.STATUT = :statut ";
    if (c.filtrePeriode)
        sql += "AND R.DATE_ARRIVEE <= TO_DATE(:au, 'YYYY-MM-DD') "
               "AND R.DATE_DEPART >= TO_DATE(:du, 'YYYY-MM-DD') ";

    // Metier 2 : tri selon 3 criteres
    QString tri = "R.DATE_RESERVATION";
    if (c.colonneTri == "DATE_ARRIVEE")
        tri = "R.DATE_ARRIVEE";
    else if (c.colonneTri == "PRIX_TOTAL")
        tri = "R.PRIX_TOTAL";
    sql += "ORDER BY " + tri + (c.croissant ? " ASC" : " DESC") + ", R.REFERENCE ASC";

    QSqlQuery q;
    q.prepare(sql);
    if (!c.texte.isEmpty())
        q.bindValue(":texte", "%" + c.texte + "%");
    if (!c.statut.isEmpty())
        q.bindValue(":statut", c.statut);
    if (c.filtrePeriode) {
        q.bindValue(":au", c.periodeAu.toString("yyyy-MM-dd"));
        q.bindValue(":du", c.periodeDu.toString("yyyy-MM-dd"));
    }
    q.exec();
    derniereErreur = q.lastError().text();

    QSqlQueryModel *modele = new QSqlQueryModel();
    modele->setQuery(std::move(q));
    modele->setHeaderData(0, Qt::Horizontal, "Référence");
    modele->setHeaderData(1, Qt::Horizontal, "Client");
    modele->setHeaderData(2, Qt::Horizontal, "Chambre");
    modele->setHeaderData(3, Qt::Horizontal, "Réservée le");
    modele->setHeaderData(4, Qt::Horizontal, "Arrivée");
    modele->setHeaderData(5, Qt::Horizontal, "Départ");
    modele->setHeaderData(6, Qt::Horizontal, "Personnes");
    modele->setHeaderData(7, Qt::Horizontal, "Prix total (DT)");
    modele->setHeaderData(8, Qt::Horizontal, "Statut");
    return modele;
}

bool Reservation::modifier(const QString &ref)
{
    Reservation avant;
    if (!avant.chargerDepuisBase(ref)) {
        derniereErreur = "Réservation introuvable.";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();
    QSqlQuery q;
    q.prepare("UPDATE RESERVATION SET DATE_ARRIVEE = TO_DATE(:arrivee, 'YYYY-MM-DD'), "
              "DATE_DEPART = TO_DATE(:depart, 'YYYY-MM-DD'), NB_PERSONNES = :nb, PRIX_TOTAL = :prix, "
              "STATUT = :statut, ID_CLIENT = :client, NUM_CHAMBRE = :chambre WHERE REFERENCE = :ref");
    q.bindValue(":arrivee", dateArrivee.toString("yyyy-MM-dd"));
    q.bindValue(":depart", dateDepart.toString("yyyy-MM-dd"));
    q.bindValue(":nb", nbPersonnes);
    q.bindValue(":prix", prixTotal);
    q.bindValue(":statut", statut);
    q.bindValue(":client", idClient);
    q.bindValue(":chambre", numChambre);
    q.bindValue(":ref", ref);

    if (!q.exec()) {
        derniereErreur = q.lastError().text();
        db.rollback();
        return false;
    }

    // Detail de ce qui a change (ancienne valeur -> nouvelle valeur)
    QStringList details;
    if (avant.idClient != idClient)
        details << "client : " + nomClient(avant.idClient) + " -> " + nomClient(idClient);
    if (avant.numChambre != numChambre)
        details << "chambre : " + avant.numChambre + " -> " + numChambre;
    if (avant.dateArrivee != dateArrivee)
        details << "arrivée : " + avant.dateArrivee.toString("dd/MM/yyyy") + " -> "
                       + dateArrivee.toString("dd/MM/yyyy");
    if (avant.dateDepart != dateDepart)
        details << "départ : " + avant.dateDepart.toString("dd/MM/yyyy") + " -> "
                       + dateDepart.toString("dd/MM/yyyy");
    if (avant.nbPersonnes != nbPersonnes)
        details << "personnes : " + QString::number(avant.nbPersonnes) + " -> "
                       + QString::number(nbPersonnes);
    if (qAbs(avant.prixTotal - prixTotal) > 0.001)
        details << "prix : " + QString::number(avant.prixTotal, 'f', 2) + " -> "
                       + QString::number(prixTotal, 'f', 2) + " DT";
    if (avant.statut != statut)
        details << "statut : " + avant.statut + " -> " + statut;

    // Si le statut passe a "Annulee", l'action enregistree est une annulation
    bool annulation = estAnnulee(statut) && !estAnnulee(avant.statut);
    enregistrerHistorique(ref, annulation ? "ANNULATION" : "MODIFICATION",
                          details.isEmpty() ? QString("Aucun changement") : details.join(" ; "));
    db.commit();

    reference = ref;
    if (colonneExiste("RESERVATION", "QR_CODE")) {
        QSqlQuery qr;
        qr.prepare("UPDATE RESERVATION SET QR_CODE = :qr WHERE REFERENCE = :ref");
        qr.bindValue(":qr", contenuQr(ref));
        qr.bindValue(":ref", ref);
        qr.exec();
    }
    derniereErreur.clear();
    return true;
}

bool Reservation::supprimer(const QString &ref)
{
    QSqlQuery q;
    q.prepare("DELETE FROM RESERVATION WHERE REFERENCE = :ref");
    q.bindValue(":ref", ref);
    bool ok = q.exec() && q.numRowsAffected() > 0;
    derniereErreur = q.lastError().text();
    return ok;
}

// =============================== METIERS ===============================

// Annulation : la reservation reste en base, seul son statut change
bool Reservation::annuler(const QString &ref)
{
    Reservation r;
    if (!r.chargerDepuisBase(ref)) {
        derniereErreur = "Réservation introuvable.";
        return false;
    }
    if (estAnnulee(r.statut)) {
        derniereErreur = "Cette réservation est déjà annulée.";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();
    QSqlQuery q;
    q.prepare("UPDATE RESERVATION SET STATUT = :statut WHERE REFERENCE = :ref");
    q.bindValue(":statut", STATUT_ANNULEE);
    q.bindValue(":ref", ref);
    if (!q.exec()) {
        derniereErreur = q.lastError().text();
        db.rollback();
        return false;
    }
    enregistrerHistorique(ref, "ANNULATION", "statut : " + r.statut + " -> " + STATUT_ANNULEE);
    db.commit();
    derniereErreur.clear();
    return true;
}

// Metier 4 : texte contenu dans le QR code. Il contient la reference,
// qui est unique, donc chaque reservation a un QR code different.
QString Reservation::contenuQr(const QString &ref)
{
    Reservation r;
    if (!r.chargerDepuisBase(ref))
        return QString();
    return "SAHA BEACH\nReservation : " + ref
           + "\nClient : " + nomClient(r.idClient)
           + "\nChambre : " + r.numChambre
           + "\nDu " + r.dateArrivee.toString("dd/MM/yyyy") + " au " + r.dateDepart.toString("dd/MM/yyyy")
           + "\nStatut : " + r.statut;
}

// Metier 4 : transforme un texte en image de QR code (petits carres noirs et blancs)
QImage Reservation::imageQr(const QString &texte, int taille)
{
    if (texte.isEmpty())
        return QImage();
    try {
        const qrcodegen::QrCode qr =
            qrcodegen::QrCode::encodeText(texte.toUtf8().constData(), qrcodegen::QrCode::Ecc::MEDIUM);
        const int marge = 4;                              // bord blanc obligatoire autour du QR code
        const int cases = qr.getSize() + 2 * marge;
        const int pas = qMax(1, taille / cases);          // taille d'un petit carre en pixels

        QImage image(cases * pas, cases * pas, QImage::Format_RGB32);
        image.fill(Qt::white);
        QPainter p(&image);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::black);
        for (int y = 0; y < qr.getSize(); y++)
            for (int x = 0; x < qr.getSize(); x++)
                if (qr.getModule(x, y))
                    p.drawRect((x + marge) * pas, (y + marge) * pas, pas, pas);
        p.end();
        return image;
    } catch (const std::exception &) {
        return QImage();    // texte trop long pour un QR code
    }
}

// Metier 5 : consultation de l'historique (d'une reservation, ou de toutes si reference vide)
QSqlQueryModel *Reservation::historique(const QString &ref)
{
    QString sql = "SELECT TO_CHAR(DATE_ACTION, 'DD/MM/YYYY HH24:MI'), REFERENCE, TYPE_ACTION, DETAILS "
                  "FROM HISTORIQUE_RESERVATION ";
    if (!ref.isEmpty())
        sql += "WHERE TO_CHAR(REFERENCE) = :ref ";
    sql += "ORDER BY DATE_ACTION DESC, ID_HISTO DESC";

    QSqlQuery q;
    q.prepare(sql);
    if (!ref.isEmpty())
        q.bindValue(":ref", ref);
    q.exec();
    derniereErreur = q.lastError().text();

    QSqlQueryModel *modele = new QSqlQueryModel();
    modele->setQuery(std::move(q));
    modele->setHeaderData(0, Qt::Horizontal, "Date");
    modele->setHeaderData(1, Qt::Horizontal, "Référence");
    modele->setHeaderData(2, Qt::Horizontal, "Action");
    modele->setHeaderData(3, Qt::Horizontal, "Détails");
    return modele;
}

bool Reservation::tableHistoriqueExiste()
{
    QSqlQuery q("SELECT COUNT(*) FROM USER_TABLES WHERE TABLE_NAME = 'HISTORIQUE_RESERVATION'");
    return q.next() && q.value(0).toInt() > 0;
}

bool Reservation::enregistrerHistorique(const QString &ref, const QString &typeAction,
                                        const QString &details)
{
    if (!tableHistoriqueExiste())
        return false;   // le script sql/3_reservations.sql n'a pas encore ete execute
    QSqlQuery q;
    q.prepare("INSERT INTO HISTORIQUE_RESERVATION (ID_HISTO, DATE_ACTION, TYPE_ACTION, DETAILS, REFERENCE) "
              "VALUES (SEQ_HISTO_RESERVATION.NEXTVAL, SYSDATE, :type, :details, :ref)");
    q.bindValue(":type", typeAction);
    q.bindValue(":details", details.left(300));
    q.bindValue(":ref", ref);
    return q.exec();
}

// =============================== REGLES DE GESTION ===============================

// Une chambre est libre si aucune autre reservation non annulee ne chevauche les dates.
// Deux sejours se chevauchent si l'un commence avant la fin de l'autre et finit apres son debut.
bool Reservation::chambreDisponible(const QString &numChambre, const QDate &arrivee,
                                    const QDate &depart, const QString &referenceIgnoree)
{
    QString sql = "SELECT COUNT(*) FROM RESERVATION WHERE NUM_CHAMBRE = :chambre "
                  "AND UPPER(STATUT) NOT LIKE 'ANNUL%' "
                  "AND DATE_ARRIVEE < TO_DATE(:depart, 'YYYY-MM-DD') "
                  "AND DATE_DEPART > TO_DATE(:arrivee, 'YYYY-MM-DD') ";
    if (!referenceIgnoree.isEmpty())
        sql += "AND REFERENCE <> :ref";

    QSqlQuery q;
    q.prepare(sql);
    q.bindValue(":chambre", numChambre);
    q.bindValue(":depart", depart.toString("yyyy-MM-dd"));
    q.bindValue(":arrivee", arrivee.toString("yyyy-MM-dd"));
    if (!referenceIgnoree.isEmpty())
        q.bindValue(":ref", referenceIgnoree);
    if (q.exec() && q.next())
        return q.value(0).toInt() == 0;
    derniereErreur = q.lastError().text();
    return false;
}

bool Reservation::estAnnulee(const QString &statut)
{
    return statut.toUpper().startsWith("ANNUL");
}

// =============================== OUTILS ===============================

bool Reservation::chargerDepuisBase(const QString &ref)
{
    QSqlQuery q;
    q.prepare("SELECT ID_CLIENT, NUM_CHAMBRE, TO_CHAR(DATE_RESERVATION, 'YYYY-MM-DD'), "
              "TO_CHAR(DATE_ARRIVEE, 'YYYY-MM-DD'), TO_CHAR(DATE_DEPART, 'YYYY-MM-DD'), "
              "NB_PERSONNES, PRIX_TOTAL, STATUT FROM RESERVATION WHERE REFERENCE = :ref");
    q.bindValue(":ref", ref);
    if (!q.exec() || !q.next())
        return false;

    reference = ref;
    idClient = q.value(0).toString();
    numChambre = q.value(1).toString();
    dateReservation = QDate::fromString(q.value(2).toString(), "yyyy-MM-dd");
    dateArrivee = QDate::fromString(q.value(3).toString(), "yyyy-MM-dd");
    dateDepart = QDate::fromString(q.value(4).toString(), "yyyy-MM-dd");
    nbPersonnes = q.value(5).toInt();
    prixTotal = q.value(6).toDouble();
    statut = q.value(7).toString();
    return true;
}

// Liste des clients pour le formulaire (lecture seule de la table de Wissem)
QList<ChoixListe> Reservation::clients()
{
    QList<ChoixListe> liste;
    QSqlQuery q("SELECT ID_CLIENT, NOM, PRENOM FROM CLIENT ORDER BY NOM, PRENOM");
    while (q.next()) {
        ChoixListe c;
        c.valeur = q.value(0).toString();
        c.libelle = q.value(1).toString() + " " + q.value(2).toString() + "  (n° " + c.valeur + ")";
        liste << c;
    }
    return liste;
}

// Liste des chambres pour le formulaire (lecture seule de la table de Yakine)
QList<ChoixListe> Reservation::chambres()
{
    QList<ChoixListe> liste;
    QSqlQuery q("SELECT NUM_CHAMBRE, CAPACITE, PRIX_NUIT FROM CHAMBRE ORDER BY NUM_CHAMBRE");
    while (q.next()) {
        ChoixListe c;
        c.valeur = q.value(0).toString();
        c.capacite = q.value(1).toInt();
        c.prixNuit = q.value(2).toDouble();
        c.libelle = "Chambre " + c.valeur + "  (" + QString::number(c.capacite) + " pers., "
                    + QString::number(c.prixNuit, 'f', 2) + " DT / nuit)";
        liste << c;
    }
    return liste;
}

QString Reservation::nomClient(const QString &id)
{
    QSqlQuery q;
    q.prepare("SELECT NOM || ' ' || PRENOM FROM CLIENT WHERE ID_CLIENT = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return "n° " + id;
}

bool Reservation::colonneExiste(const QString &table, const QString &colonne)
{
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM USER_TAB_COLUMNS WHERE TABLE_NAME = :t AND COLUMN_NAME = :c");
    q.bindValue(":t", table);
    q.bindValue(":c", colonne);
    return q.exec() && q.next() && q.value(0).toInt() > 0;
}

// Fabrique une reference unique. On regarde d'abord le type de la colonne REFERENCE :
//   - NUMBER   : plus grande reference + 1
//   - VARCHAR2 : "RES-AAAAMMJJ-001", "RES-AAAAMMJJ-002", ...
QString Reservation::prochaineReference()
{
    QString type = "VARCHAR2";
    int longueur = 30;
    QSqlQuery t("SELECT DATA_TYPE, DATA_LENGTH FROM USER_TAB_COLUMNS "
                "WHERE TABLE_NAME = 'RESERVATION' AND COLUMN_NAME = 'REFERENCE'");
    if (t.next()) {
        type = t.value(0).toString();
        longueur = t.value(1).toInt();
    }

    if (type == "NUMBER") {
        QSqlQuery q("SELECT NVL(MAX(REFERENCE), 0) + 1 FROM RESERVATION");
        return q.next() ? q.value(0).toString() : QString("1");
    }

    QString prefixe = longueur >= 16 ? "RES-" + QDate::currentDate().toString("yyyyMMdd") + "-"
                                     : QString("R");
    for (int n = 1; n < 100000; n++) {
        QString ref = prefixe + QString::number(n).rightJustified(3, '0');
        QSqlQuery q;
        q.prepare("SELECT COUNT(*) FROM RESERVATION WHERE REFERENCE = :ref");
        q.bindValue(":ref", ref);
        if (q.exec() && q.next() && q.value(0).toInt() == 0)
            return ref;
    }
    return prefixe + "99999";
}
