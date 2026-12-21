#include "reservationwindow.h"
#include "ui_reservationwindow.h"

#include <QMessageBox>
#include <QSqlQueryModel>
#include <QHeaderView>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDialog>
#include <QTableView>
#include <QVBoxLayout>
#include <QPixmap>
#include <QShowEvent>

ReservationWindow::ReservationWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::ReservationWindow)
{
    ui->setupUi(this);

    // ----- Valeurs de depart du formulaire et des filtres -----
    ui->comboBox_statut->addItems(Reservation::statuts());
    ui->comboBox_filtreStatut->addItem("Tous");
    ui->comboBox_filtreStatut->addItems(Reservation::statuts());
    ui->dateEdit_arrivee->setDate(QDate::currentDate());
    ui->dateEdit_depart->setDate(QDate::currentDate().addDays(1));
    ui->dateEdit_du->setDate(QDate::currentDate());
    ui->dateEdit_au->setDate(QDate::currentDate().addMonths(1));
    ui->dateEdit_du->setEnabled(false);
    ui->dateEdit_au->setEnabled(false);

    ui->tableView_reservations->horizontalHeader()->setStretchLastSection(true);
    ui->tableView_reservations->verticalHeader()->hide();

    chargerListes();

    // ----- Metiers 1, 2, 3 : la liste se met a jour des qu'un critere change -----
    connect(ui->lineEdit_recherche, &QLineEdit::textChanged, this, &ReservationWindow::rafraichir);
    connect(ui->comboBox_champRecherche, &QComboBox::currentIndexChanged, this, &ReservationWindow::rafraichir);
    connect(ui->comboBox_filtreStatut, &QComboBox::currentIndexChanged, this, &ReservationWindow::rafraichir);
    connect(ui->comboBox_tri, &QComboBox::currentIndexChanged, this, &ReservationWindow::rafraichir);
    connect(ui->comboBox_ordre, &QComboBox::currentIndexChanged, this, &ReservationWindow::rafraichir);
    connect(ui->dateEdit_du, &QDateEdit::dateChanged, this, &ReservationWindow::rafraichir);
    connect(ui->dateEdit_au, &QDateEdit::dateChanged, this, &ReservationWindow::rafraichir);
    connect(ui->checkBox_periode, &QCheckBox::toggled, this, [this](bool coche) {
        ui->dateEdit_du->setEnabled(coche);
        ui->dateEdit_au->setEnabled(coche);
        rafraichir();
    });

    // ----- Le prix total se recalcule quand la chambre ou les dates changent -----
    connect(ui->comboBox_chambre, &QComboBox::currentIndexChanged, this, &ReservationWindow::calculerPrix);
    connect(ui->dateEdit_arrivee, &QDateEdit::dateChanged, this, &ReservationWindow::calculerPrix);
    connect(ui->dateEdit_depart, &QDateEdit::dateChanged, this, &ReservationWindow::calculerPrix);

    afficherQr(QString());
    calculerPrix();
    rafraichir();
}

ReservationWindow::~ReservationWindow()
{
    delete ui;
}

// A chaque ouverture de la fenetre, on relit les clients et les chambres :
// un client ajoute dans le module de Wissem apparait donc tout de suite ici.
void ReservationWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    chargerListes();
    rafraichir();
}

// ======================= AFFICHAGE DE LA LISTE =======================

void ReservationWindow::afficherModele(QSqlQueryModel *modele)
{
    while (modele->canFetchMore())   // charge toutes les lignes (pour le compteur)
        modele->fetchMore();

    QAbstractItemModel *ancien = ui->tableView_reservations->model();
    modele->setParent(this);
    ui->tableView_reservations->setModel(modele);
    ui->tableView_reservations->resizeColumnsToContents();
    delete ancien;

    int n = modele->rowCount();
    ui->label_compteur->setText(QString::number(n) + (n > 1 ? " réservations" : " réservation"));
}

// Applique ensemble la recherche (metier 1), le tri (metier 2) et les filtres (metier 3)
void ReservationWindow::rafraichir()
{
    const QString champs[] = {"REFERENCE", "CLIENT", "CHAMBRE"};
    const QString tris[] = {"DATE_RESERVATION", "DATE_ARRIVEE", "PRIX_TOTAL"};

    CriteresReservation c;
    c.champRecherche = champs[qBound(0, ui->comboBox_champRecherche->currentIndex(), 2)];
    c.texte = ui->lineEdit_recherche->text().trimmed();
    if (ui->comboBox_filtreStatut->currentIndex() > 0)
        c.statut = ui->comboBox_filtreStatut->currentText();
    c.filtrePeriode = ui->checkBox_periode->isChecked();
    c.periodeDu = ui->dateEdit_du->date();
    c.periodeAu = ui->dateEdit_au->date();
    c.colonneTri = tris[qBound(0, ui->comboBox_tri->currentIndex(), 2)];
    c.croissant = (ui->comboBox_ordre->currentIndex() == 1);

    afficherModele(Reservation::afficher(c));
}

// Remplit les listes deroulantes "Client" et "Chambre" en gardant le choix en cours
void ReservationWindow::chargerListes()
{
    QString client = ui->comboBox_client->currentData().toString();
    QString chambre = ui->comboBox_chambre->currentData().toString();

    ui->comboBox_client->blockSignals(true);
    ui->comboBox_client->clear();
    for (const ChoixListe &c : Reservation::clients())
        ui->comboBox_client->addItem(c.libelle, c.valeur);
    ui->comboBox_client->setCurrentIndex(qMax(0, ui->comboBox_client->findData(client)));
    ui->comboBox_client->blockSignals(false);

    listeChambres = Reservation::chambres();
    ui->comboBox_chambre->blockSignals(true);
    ui->comboBox_chambre->clear();
    for (const ChoixListe &c : listeChambres)
        ui->comboBox_chambre->addItem(c.libelle, c.valeur);
    ui->comboBox_chambre->setCurrentIndex(qMax(0, ui->comboBox_chambre->findData(chambre)));
    ui->comboBox_chambre->blockSignals(false);

    calculerPrix();
}

void ReservationWindow::on_pushButton_reinitialiser_clicked()
{
    QList<QWidget *> widgets = {ui->lineEdit_recherche, ui->comboBox_champRecherche,
                                ui->comboBox_filtreStatut, ui->checkBox_periode,
                                ui->comboBox_tri, ui->comboBox_ordre};
    for (QWidget *w : widgets)
        w->blockSignals(true);
    ui->lineEdit_recherche->clear();
    ui->comboBox_champRecherche->setCurrentIndex(0);
    ui->comboBox_filtreStatut->setCurrentIndex(0);
    ui->checkBox_periode->setChecked(false);
    ui->comboBox_tri->setCurrentIndex(0);
    ui->comboBox_ordre->setCurrentIndex(0);
    for (QWidget *w : widgets)
        w->blockSignals(false);
    ui->dateEdit_du->setEnabled(false);
    ui->dateEdit_au->setEnabled(false);
    rafraichir();
}

// ======================= PRIX ET CONTROLE DE SAISIE =======================

// Prix total = nombre de nuits x prix d'une nuit de la chambre choisie
void ReservationWindow::calculerPrix()
{
    int i = ui->comboBox_chambre->currentIndex();
    int nuits = ui->dateEdit_arrivee->date().daysTo(ui->dateEdit_depart->date());
    prixCourant = (i >= 0 && i < listeChambres.size() && nuits > 0) ? nuits * listeChambres[i].prixNuit : 0;
    ui->label_prix->setText(QString::number(prixCourant, 'f', 2) + " DT"
                            + (nuits > 0 ? "   (" + QString::number(nuits) + (nuits > 1 ? " nuits)" : " nuit)")
                                         : QString()));
}

bool ReservationWindow::verifierSaisie(bool ajout)
{
    QStringList erreurs;
    QDate arrivee = ui->dateEdit_arrivee->date();
    QDate depart = ui->dateEdit_depart->date();
    int i = ui->comboBox_chambre->currentIndex();
    bool chambreChoisie = (i >= 0 && i < listeChambres.size());

    if (ui->comboBox_client->currentIndex() < 0)
        erreurs << "• Choisissez un client (ajoutez-le d'abord dans la gestion des clients).";
    if (!chambreChoisie)
        erreurs << "• Choisissez une chambre.";
    if (depart <= arrivee)
        erreurs << "• La date de départ doit être après la date d'arrivée.";
    if (ajout && arrivee < QDate::currentDate())
        erreurs << "• La date d'arrivée ne peut pas être dans le passé.";
    if (chambreChoisie && listeChambres[i].capacite > 0
        && ui->spinBox_personnes->value() > listeChambres[i].capacite)
        erreurs << "• Cette chambre accepte au maximum " + QString::number(listeChambres[i].capacite)
                       + " personne(s).";

    // Une reservation annulee ne bloque pas la chambre : pas de controle de disponibilite
    if (erreurs.isEmpty() && !Reservation::estAnnulee(ui->comboBox_statut->currentText())
        && !Reservation::chambreDisponible(listeChambres[i].valeur, arrivee, depart,
                                           ajout ? QString() : referenceSelectionnee))
        erreurs << "• La chambre " + listeChambres[i].valeur + " est déjà réservée sur ces dates.";

    if (!erreurs.isEmpty()) {
        QMessageBox::warning(this, "Saisie incorrecte", erreurs.join("\n"));
        return false;
    }
    return true;
}

Reservation ReservationWindow::reservationDuFormulaire() const
{
    return Reservation(ui->comboBox_client->currentData().toString(),
                       ui->comboBox_chambre->currentData().toString(),
                       ui->dateEdit_arrivee->date(), ui->dateEdit_depart->date(),
                       ui->spinBox_personnes->value(), prixCourant,
                       ui->comboBox_statut->currentText());
}

// ======================= CRUD =======================

void ReservationWindow::on_pushButton_ajouter_clicked()
{
    if (!verifierSaisie(true))
        return;

    Reservation r = reservationDuFormulaire();
    if (r.ajouter()) {
        QString message = "La réservation " + r.getReference() + " a été ajoutée.";
        if (!Reservation::tableHistoriqueExiste())
            message += "\n\nAttention : la table HISTORIQUE_RESERVATION n'existe pas encore, "
                       "l'historique n'a pas été enregistré (script sql/3_reservations.sql).";
        QMessageBox::information(this, "Ajout", message);
        rafraichir();
        referenceSelectionnee = r.getReference();
        ui->lineEdit_reference->setText(referenceSelectionnee);
        afficherQr(referenceSelectionnee);
    } else {
        QMessageBox::critical(this, "Ajout impossible",
                              "La réservation n'a pas été ajoutée.\n\n" + Reservation::derniereErreur);
    }
}

void ReservationWindow::on_pushButton_modifier_clicked()
{
    if (referenceSelectionnee.isEmpty()) {
        QMessageBox::warning(this, "Modifier", "Cliquez d'abord sur une réservation dans la liste.");
        return;
    }
    if (!verifierSaisie(false))
        return;

    Reservation r = reservationDuFormulaire();
    if (r.modifier(referenceSelectionnee)) {
        QMessageBox::information(this, "Modification", "La réservation a été modifiée.");
        rafraichir();
        afficherQr(referenceSelectionnee);
    } else {
        QMessageBox::critical(this, "Modification impossible",
                              "La réservation n'a pas été modifiée.\n\n" + Reservation::derniereErreur);
    }
}

void ReservationWindow::on_pushButton_supprimer_clicked()
{
    if (referenceSelectionnee.isEmpty()) {
        QMessageBox::warning(this, "Supprimer", "Cliquez d'abord sur une réservation dans la liste.");
        return;
    }
    if (QMessageBox::question(this, "Supprimer",
                              "Supprimer définitivement la réservation " + referenceSelectionnee
                              + " et son historique ?\n\nPour garder une trace, utilisez plutôt "
                                "« Annuler la réservation ».")
        != QMessageBox::Yes)
        return;

    if (Reservation::supprimer(referenceSelectionnee)) {
        on_pushButton_nouveau_clicked();
        rafraichir();
    } else {
        QMessageBox::critical(this, "Suppression impossible",
                              "La réservation n'a pas été supprimée (elle est peut-être liée à une "
                              "facture).\n\n" + Reservation::derniereErreur);
    }
}

void ReservationWindow::on_pushButton_nouveau_clicked()
{
    referenceSelectionnee.clear();
    ui->lineEdit_reference->clear();
    ui->comboBox_client->setCurrentIndex(ui->comboBox_client->count() > 0 ? 0 : -1);
    ui->comboBox_chambre->setCurrentIndex(ui->comboBox_chambre->count() > 0 ? 0 : -1);
    ui->dateEdit_arrivee->setDate(QDate::currentDate());
    ui->dateEdit_depart->setDate(QDate::currentDate().addDays(1));
    ui->spinBox_personnes->setValue(1);
    ui->comboBox_statut->setCurrentIndex(0);
    ui->tableView_reservations->clearSelection();
    afficherQr(QString());
    calculerPrix();
}

// Clic sur une ligne : le formulaire se remplit avec cette reservation
void ReservationWindow::on_tableView_reservations_clicked(const QModelIndex &index)
{
    QString ref = index.sibling(index.row(), 0).data().toString();
    Reservation r;
    if (!r.chargerDepuisBase(ref))
        return;

    referenceSelectionnee = ref;
    ui->lineEdit_reference->setText(ref);
    ui->comboBox_client->setCurrentIndex(ui->comboBox_client->findData(r.getIdClient()));
    ui->comboBox_chambre->setCurrentIndex(ui->comboBox_chambre->findData(r.getNumChambre()));
    ui->dateEdit_arrivee->setDate(r.getDateArrivee());
    ui->dateEdit_depart->setDate(r.getDateDepart());
    ui->spinBox_personnes->setValue(r.getNbPersonnes());
    if (ui->comboBox_statut->findText(r.getStatut()) < 0)
        ui->comboBox_statut->addItem(r.getStatut());      // statut ecrit autrement dans la base
    ui->comboBox_statut->setCurrentText(r.getStatut());
    calculerPrix();
    afficherQr(ref);
}

// ======================= METIER 4 : QR CODE =======================

void ReservationWindow::afficherQr(const QString &reference)
{
    QImage image = reference.isEmpty() ? QImage()
                                       : Reservation::imageQr(Reservation::contenuQr(reference));
    if (image.isNull()) {
        ui->label_qr->setPixmap(QPixmap());
        ui->label_qr->setText("QR code");
        return;
    }
    ui->label_qr->setPixmap(QPixmap::fromImage(image).scaled(ui->label_qr->size(), Qt::KeepAspectRatio));
}

void ReservationWindow::on_pushButton_enregistrerQr_clicked()
{
    if (referenceSelectionnee.isEmpty()) {
        QMessageBox::warning(this, "QR code", "Cliquez d'abord sur une réservation dans la liste.");
        return;
    }
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString fichier = QFileDialog::getSaveFileName(
        this, "Enregistrer le QR code", dossier + "/qr_reservation_" + referenceSelectionnee + ".png",
        "Image PNG (*.png)");
    if (fichier.isEmpty())
        return;

    QImage image = Reservation::imageQr(Reservation::contenuQr(referenceSelectionnee), 600);
    if (image.isNull() || !image.save(fichier, "PNG"))
        QMessageBox::critical(this, "QR code", "Le QR code n'a pas pu être enregistré.");
    else
        QMessageBox::information(this, "QR code", "Le QR code a été enregistré :\n" + fichier);
}

// ======================= METIER 5 : ANNULATION ET HISTORIQUE =======================

void ReservationWindow::on_pushButton_annuler_clicked()
{
    if (referenceSelectionnee.isEmpty()) {
        QMessageBox::warning(this, "Annuler", "Cliquez d'abord sur une réservation dans la liste.");
        return;
    }
    if (QMessageBox::question(this, "Annuler la réservation",
                              "Annuler la réservation " + referenceSelectionnee + " ?")
        != QMessageBox::Yes)
        return;

    if (Reservation::annuler(referenceSelectionnee)) {
        ui->comboBox_statut->setCurrentText(Reservation::STATUT_ANNULEE);
        rafraichir();
        afficherQr(referenceSelectionnee);
    } else {
        QMessageBox::critical(this, "Annulation impossible", Reservation::derniereErreur);
    }
}

void ReservationWindow::on_pushButton_historique_clicked()
{
    if (referenceSelectionnee.isEmpty()) {
        QMessageBox::warning(this, "Historique", "Cliquez d'abord sur une réservation dans la liste.");
        return;
    }
    ouvrirHistorique(referenceSelectionnee);
}

void ReservationWindow::on_pushButton_historiqueComplet_clicked()
{
    ouvrirHistorique(QString());
}

// Petite fenetre qui montre les lignes de HISTORIQUE_RESERVATION
void ReservationWindow::ouvrirHistorique(const QString &reference)
{
    if (!Reservation::tableHistoriqueExiste()) {
        QMessageBox::warning(this, "Historique",
                             "La table HISTORIQUE_RESERVATION n'existe pas encore.\n"
                             "Exécutez d'abord le script sql/3_reservations.sql.");
        return;
    }

    QDialog fenetre(this);
    fenetre.setWindowTitle(reference.isEmpty() ? QString("Historique de toutes les réservations")
                                               : "Historique de la réservation " + reference);
    fenetre.resize(900, 450);

    QTableView *table = new QTableView(&fenetre);
    QSqlQueryModel *modele = Reservation::historique(reference);
    modele->setParent(&fenetre);
    table->setModel(modele);
    table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setStretchLastSection(true);
    table->resizeColumnsToContents();

    QVBoxLayout *layout = new QVBoxLayout(&fenetre);
    layout->addWidget(table);
    fenetre.exec();
}
