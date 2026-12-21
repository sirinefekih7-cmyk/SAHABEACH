#include "client.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QUrl>
#include <QTextDocument>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QMarginsF>
#include <utility>

Client::Client(const QString &nom, const QString &prenom, const QString &telephone,
               const QString &email, const QString &adresse, const QString &nationalite,
               const QString &statut, const QDate &dateInscription, const QString &photo)
    : nom(nom), prenom(prenom), telephone(telephone), email(email), adresse(adresse),
      nationalite(nationalite), statut(statut), photo(photo), dateInscription(dateInscription)
{
}

// =============================== CRUD ===============================

bool Client::ajouter()
{
    QSqlQuery q;
    q.prepare("INSERT INTO CLIENT (ID_CLIENT, NOM, PRENOM, TELEPHONE, EMAIL, ADRESSE, "
              "NATIONALITE, STATUT, DATE_INSCRIPTION, PHOTO) "
              "VALUES (SEQ_CLIENT.NEXTVAL, :nom, :prenom, :tel, :email, :adresse, "
              ":nat, :statut, TO_DATE(:date, 'YYYY-MM-DD'), :photo)");
    q.bindValue(":nom", nom);
    q.bindValue(":prenom", prenom);
    q.bindValue(":tel", telephone);
    q.bindValue(":email", email);
    q.bindValue(":adresse", adresse);
    q.bindValue(":nat", nationalite);
    q.bindValue(":statut", statut);
    q.bindValue(":date", dateInscription.toString("yyyy-MM-dd"));
    q.bindValue(":photo", photo);

    bool ok = q.exec();
    derniereErreur = q.lastError().text();
    return ok;
}

// Lecture de la liste, avec la recherche (metier 1), le tri (metier 2)
// et les filtres (metier 3) appliques en une seule requete.
QSqlQueryModel *Client::afficher(const CriteresClient &c)
{
    QString sql =
        "SELECT C.ID_CLIENT, C.NOM, C.PRENOM, C.TELEPHONE, C.EMAIL, C.NATIONALITE, C.STATUT, "
        "TO_CHAR(C.DATE_INSCRIPTION, 'DD/MM/YYYY'), "
        "(SELECT COUNT(*) FROM RESERVATION R WHERE R.ID_CLIENT = C.ID_CLIENT) AS NB_SEJOURS "
        "FROM CLIENT C WHERE 1 = 1 ";

    // Metier 1 : recherche avancee (colonne choisie dans une liste fermee)
    QString champ = "NOM";
    if (c.champRecherche == "PRENOM" || c.champRecherche == "TELEPHONE" || c.champRecherche == "EMAIL")
        champ = c.champRecherche;
    if (!c.texte.isEmpty())
        sql += "AND UPPER(C." + champ + ") LIKE UPPER(:texte) ";

    // Metier 3 : filtres par nationalite, statut et historique de reservation
    if (!c.nationalite.isEmpty())
        sql += "AND C.NATIONALITE = :nat ";
    if (!c.statut.isEmpty())
        sql += "AND C.STATUT = :statut ";
    if (c.historique == 1)
        sql += "AND EXISTS (SELECT 1 FROM RESERVATION R WHERE R.ID_CLIENT = C.ID_CLIENT) ";
    else if (c.historique == 2)
        sql += "AND NOT EXISTS (SELECT 1 FROM RESERVATION R WHERE R.ID_CLIENT = C.ID_CLIENT) ";

    // Metier 2 : tri selon 3 criteres
    QString tri = "C.NOM";
    if (c.colonneTri == "DATE_INSCRIPTION")
        tri = "C.DATE_INSCRIPTION";
    else if (c.colonneTri == "NB_SEJOURS")
        tri = "NB_SEJOURS";
    sql += "ORDER BY " + tri + (c.croissant ? " ASC" : " DESC") + ", C.NOM ASC";

    QSqlQuery q;
    q.prepare(sql);
    if (!c.texte.isEmpty())
        q.bindValue(":texte", "%" + c.texte + "%");
    if (!c.nationalite.isEmpty())
        q.bindValue(":nat", c.nationalite);
    if (!c.statut.isEmpty())
        q.bindValue(":statut", c.statut);
    q.exec();
    derniereErreur = q.lastError().text();

    QSqlQueryModel *modele = new QSqlQueryModel();
    modele->setQuery(std::move(q));
    modele->setHeaderData(0, Qt::Horizontal, "ID");
    modele->setHeaderData(1, Qt::Horizontal, "Nom");
    modele->setHeaderData(2, Qt::Horizontal, "Prénom");
    modele->setHeaderData(3, Qt::Horizontal, "Téléphone");
    modele->setHeaderData(4, Qt::Horizontal, "E-mail");
    modele->setHeaderData(5, Qt::Horizontal, "Nationalité");
    modele->setHeaderData(6, Qt::Horizontal, "Statut");
    modele->setHeaderData(7, Qt::Horizontal, "Inscription");
    modele->setHeaderData(8, Qt::Horizontal, "Séjours");
    return modele;
}

bool Client::modifier(int id)
{
    QSqlQuery q;
    q.prepare("UPDATE CLIENT SET NOM = :nom, PRENOM = :prenom, TELEPHONE = :tel, EMAIL = :email, "
              "ADRESSE = :adresse, NATIONALITE = :nat, STATUT = :statut, "
              "DATE_INSCRIPTION = TO_DATE(:date, 'YYYY-MM-DD'), PHOTO = :photo "
              "WHERE ID_CLIENT = :id");
    q.bindValue(":nom", nom);
    q.bindValue(":prenom", prenom);
    q.bindValue(":tel", telephone);
    q.bindValue(":email", email);
    q.bindValue(":adresse", adresse);
    q.bindValue(":nat", nationalite);
    q.bindValue(":statut", statut);
    q.bindValue(":date", dateInscription.toString("yyyy-MM-dd"));
    q.bindValue(":photo", photo);
    q.bindValue(":id", id);

    bool ok = q.exec();
    derniereErreur = q.lastError().text();
    return ok;
}

bool Client::supprimer(int id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM CLIENT WHERE ID_CLIENT = :id");
    q.bindValue(":id", id);
    bool ok = q.exec() && q.numRowsAffected() > 0;
    derniereErreur = q.lastError().text();
    return ok;
}

// =============================== METIERS ===============================

QStringList Client::nationalites()
{
    QStringList liste;
    QSqlQuery q("SELECT DISTINCT NATIONALITE FROM CLIENT ORDER BY NATIONALITE");
    while (q.next())
        liste << q.value(0).toString();
    return liste;
}

int Client::nombreSejours(int id)
{
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM RESERVATION WHERE ID_CLIENT = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

QString Client::dossierPhotos()
{
    QString dossier = QCoreApplication::applicationDirPath() + "/photos_clients";
    QDir().mkpath(dossier);
    return dossier;
}

// Metier 5 : fiche client (informations + historique des reservations) en PDF ou Word
bool Client::exporterFiche(int id, const QString &fichier, bool formatWord)
{
    Client c;
    if (!c.chargerDepuisBase(id))
        return false;

    QString cheminPhoto = c.photo.isEmpty() ? QString() : dossierPhotos() + "/" + c.photo;
    bool aPhoto = !cheminPhoto.isEmpty() && QFile::exists(cheminPhoto);
    QString sourcePhoto = formatWord ? QUrl::fromLocalFile(cheminPhoto).toString()
                                     : QString("photo_client");

    // ---------- Informations ----------
    auto ligne = [](const QString &titre, const QString &valeur) {
        return "<tr><td width='170' style='color:#55606b;'><b>" + titre + "</b></td><td>"
               + valeur.toHtmlEscaped() + "</td></tr>";
    };

    QString html =
        "<h1 style='color:#0e4d6e;'>SAHA BEACH</h1>"
        "<p style='color:#55606b;'>Fiche client &mdash; éditée le "
        + QDate::currentDate().toString("dd/MM/yyyy") + "</p><hr/>"
        "<table width='100%' cellspacing='0' cellpadding='6'><tr>";
    if (aPhoto)
        html += "<td width='150' valign='top'><img src='" + sourcePhoto + "' width='140'/></td>";
    html += "<td valign='top'><table cellspacing='0' cellpadding='4'>"
            + ligne("Client n°", QString::number(id))
            + ligne("Nom", c.nom)
            + ligne("Prénom", c.prenom)
            + ligne("Téléphone", c.telephone)
            + ligne("E-mail", c.email)
            + ligne("Adresse", c.adresse)
            + ligne("Nationalité", c.nationalite)
            + ligne("Statut", c.statut)
            + ligne("Date d'inscription", c.dateInscription.toString("dd/MM/yyyy"))
            + ligne("Nombre de séjours", QString::number(nombreSejours(id)))
            + "</table></td></tr></table>";

    // ---------- Historique des reservations ----------
    html += "<h2 style='color:#0e4d6e;'>Historique des réservations</h2>";
    QSqlQuery q;
    q.prepare("SELECT REFERENCE, TO_CHAR(DATE_RESERVATION, 'DD/MM/YYYY'), "
              "TO_CHAR(DATE_ARRIVEE, 'DD/MM/YYYY'), TO_CHAR(DATE_DEPART, 'DD/MM/YYYY'), "
              "NUM_CHAMBRE, NB_PERSONNES, PRIX_TOTAL, STATUT "
              "FROM RESERVATION WHERE ID_CLIENT = :id ORDER BY DATE_ARRIVEE DESC");
    q.bindValue(":id", id);
    q.exec();

    QString lignes;
    while (q.next()) {
        lignes += "<tr>";
        for (int i = 0; i < 6; i++)
            lignes += "<td>" + q.value(i).toString().toHtmlEscaped() + "</td>";
        lignes += "<td align='right'>" + QString::number(q.value(6).toDouble(), 'f', 2) + " DT</td>";
        lignes += "<td>" + q.value(7).toString().toHtmlEscaped() + "</td></tr>";
    }
    if (lignes.isEmpty()) {
        html += "<p>Aucune réservation pour ce client.</p>";
    } else {
        html += "<table width='100%' border='1' cellspacing='0' cellpadding='5' "
                "style='border-collapse:collapse; border-color:#c9d3dd;'>"
                "<tr style='background-color:#e8eef3;'><th>Référence</th><th>Réservée le</th>"
                "<th>Arrivée</th><th>Départ</th><th>Chambre</th><th>Personnes</th>"
                "<th>Prix total</th><th>Statut</th></tr>"
                + lignes + "</table>";
    }

    // ---------- Ecriture du fichier ----------
    if (formatWord) {
        // Word ouvre directement un document HTML enregistre en .doc
        QFile f(fichier);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        QString doc =
            "<html xmlns:o='urn:schemas-microsoft-com:office:office' "
            "xmlns:w='urn:schemas-microsoft-com:office:word' "
            "xmlns='http://www.w3.org/TR/REC-html40'><head>"
            "<meta http-equiv='Content-Type' content='text/html; charset=utf-8'>"
            "<title>Fiche client</title>"
            "<style>body{font-family:Calibri,Arial,sans-serif;font-size:11pt;}"
            "th{background:#e8eef3;text-align:left;}</style></head><body>"
            + html + "</body></html>";
        f.write(doc.toUtf8());
        return true;
    }

    QTextDocument document;
    if (aPhoto)
        document.addResource(QTextDocument::ImageResource, QUrl("photo_client"), QImage(cheminPhoto));
    document.setHtml(html);

    QPdfWriter pdf(fichier);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
    document.print(&pdf);
    return true;
}

// =============================== OUTILS ===============================

bool Client::chargerDepuisBase(int id)
{
    QSqlQuery q;
    q.prepare("SELECT NOM, PRENOM, TELEPHONE, EMAIL, ADRESSE, NATIONALITE, STATUT, "
              "TO_CHAR(DATE_INSCRIPTION, 'YYYY-MM-DD'), PHOTO FROM CLIENT WHERE ID_CLIENT = :id");
    q.bindValue(":id", id);
    if (!q.exec() || !q.next())
        return false;

    nom = q.value(0).toString();
    prenom = q.value(1).toString();
    telephone = q.value(2).toString();
    email = q.value(3).toString();
    adresse = q.value(4).toString();
    nationalite = q.value(5).toString();
    statut = q.value(6).toString();
    dateInscription = QDate::fromString(q.value(7).toString(), "yyyy-MM-dd");
    photo = q.value(8).toString();
    return true;
}
