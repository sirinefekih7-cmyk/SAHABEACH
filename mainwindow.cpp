#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "client.h"
#include "cameradialog.h"

#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSqlQueryModel>
#include <QHeaderView>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QDateTime>
#include <QImage>
#include <QPixmap>
#include <QFile>
#include <QUrl>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // ----- Controle de saisie : on ne peut pas taper n'importe quoi -----
    QRegularExpression lettres("[A-Za-zÀ-ÖØ-öø-ÿ' -]{0,40}");
    ui->lineEdit_nom->setValidator(new QRegularExpressionValidator(lettres, this));
    ui->lineEdit_prenom->setValidator(new QRegularExpressionValidator(lettres, this));
    ui->lineEdit_telephone->setValidator(
        new QRegularExpressionValidator(QRegularExpression("\\+?[0-9]{0,15}"), this));
    ui->lineEdit_adresse->setMaxLength(150);
    ui->lineEdit_email->setMaxLength(80);
    ui->dateEdit_inscription->setDate(QDate::currentDate());
    ui->dateEdit_inscription->setMaximumDate(QDate::currentDate());

    ui->tableView_clients->horizontalHeader()->setStretchLastSection(true);
    ui->tableView_clients->verticalHeader()->hide();

    chargerNationalites();

    // ----- Metiers 1, 2, 3 : la liste se met a jour des qu'un critere change -----
    connect(ui->lineEdit_recherche, &QLineEdit::textChanged, this, &MainWindow::rafraichir);
    connect(ui->comboBox_champRecherche, &QComboBox::currentIndexChanged, this, &MainWindow::rafraichir);
    connect(ui->comboBox_filtreNationalite, &QComboBox::currentIndexChanged, this, &MainWindow::rafraichir);
    connect(ui->comboBox_filtreStatut, &QComboBox::currentIndexChanged, this, &MainWindow::rafraichir);
    connect(ui->comboBox_filtreHistorique, &QComboBox::currentIndexChanged, this, &MainWindow::rafraichir);
    connect(ui->comboBox_tri, &QComboBox::currentIndexChanged, this, &MainWindow::rafraichir);
    connect(ui->comboBox_ordre, &QComboBox::currentIndexChanged, this, &MainWindow::rafraichir);

    afficherPhoto(QString());
    rafraichir();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ======================= AFFICHAGE DE LA LISTE =======================

void MainWindow::afficherModele(QSqlQueryModel *modele)
{
    while (modele->canFetchMore())   // charge toutes les lignes (pour le compteur)
        modele->fetchMore();

    QAbstractItemModel *ancien = ui->tableView_clients->model();
    modele->setParent(this);
    ui->tableView_clients->setModel(modele);
    ui->tableView_clients->resizeColumnsToContents();
    delete ancien;

    int n = modele->rowCount();
    ui->label_compteur->setText(QString::number(n) + (n > 1 ? " clients" : " client"));
}

// Applique ensemble la recherche (metier 1), le tri (metier 2) et les filtres (metier 3)
void MainWindow::rafraichir()
{
    const QString champs[] = {"NOM", "PRENOM", "TELEPHONE", "EMAIL"};
    const QString tris[] = {"NOM", "DATE_INSCRIPTION", "NB_SEJOURS"};

    CriteresClient c;
    c.champRecherche = champs[qMax(0, ui->comboBox_champRecherche->currentIndex())];
    c.texte = ui->lineEdit_recherche->text().trimmed();
    if (ui->comboBox_filtreNationalite->currentIndex() > 0)
        c.nationalite = ui->comboBox_filtreNationalite->currentText();
    if (ui->comboBox_filtreStatut->currentIndex() > 0)
        c.statut = ui->comboBox_filtreStatut->currentText();
    c.historique = qMax(0, ui->comboBox_filtreHistorique->currentIndex());
    c.colonneTri = tris[qMax(0, ui->comboBox_tri->currentIndex())];
    c.croissant = (ui->comboBox_ordre->currentIndex() == 0);

    afficherModele(Client::afficher(c));
}

// Remplit le filtre "Nationalite" avec les nationalites presentes en base
void MainWindow::chargerNationalites()
{
    QString choix = ui->comboBox_filtreNationalite->currentText();
    ui->comboBox_filtreNationalite->blockSignals(true);
    ui->comboBox_filtreNationalite->clear();
    ui->comboBox_filtreNationalite->addItem("Toutes");
    ui->comboBox_filtreNationalite->addItems(Client::nationalites());
    int index = ui->comboBox_filtreNationalite->findText(choix);
    ui->comboBox_filtreNationalite->setCurrentIndex(index > 0 ? index : 0);
    ui->comboBox_filtreNationalite->blockSignals(false);
}

void MainWindow::on_pushButton_reinitialiser_clicked()
{
    QList<QWidget *> widgets = {ui->lineEdit_recherche, ui->comboBox_champRecherche,
                                ui->comboBox_filtreNationalite, ui->comboBox_filtreStatut,
                                ui->comboBox_filtreHistorique, ui->comboBox_tri, ui->comboBox_ordre};
    for (QWidget *w : widgets)
        w->blockSignals(true);
    ui->lineEdit_recherche->clear();
    ui->comboBox_champRecherche->setCurrentIndex(0);
    ui->comboBox_filtreNationalite->setCurrentIndex(0);
    ui->comboBox_filtreStatut->setCurrentIndex(0);
    ui->comboBox_filtreHistorique->setCurrentIndex(0);
    ui->comboBox_tri->setCurrentIndex(0);
    ui->comboBox_ordre->setCurrentIndex(0);
    for (QWidget *w : widgets)
        w->blockSignals(false);
    rafraichir();
}

// ======================= CONTROLE DE SAISIE =======================

bool MainWindow::verifierSaisie()
{
    QStringList erreurs;
    QRegularExpression email("^[\\w.%+-]+@[\\w.-]+\\.[A-Za-z]{2,}$");
    QRegularExpression telephone("^\\+?[0-9]{8,15}$");

    if (ui->lineEdit_nom->text().trimmed().length() < 2)
        erreurs << "• Le nom doit contenir au moins 2 lettres.";
    if (ui->lineEdit_prenom->text().trimmed().length() < 2)
        erreurs << "• Le prénom doit contenir au moins 2 lettres.";
    if (!telephone.match(ui->lineEdit_telephone->text()).hasMatch())
        erreurs << "• Le téléphone doit contenir 8 à 15 chiffres (le + est permis au début).";
    if (!email.match(ui->lineEdit_email->text().trimmed()).hasMatch())
        erreurs << "• L'adresse e-mail n'est pas valide.";
    if (ui->lineEdit_adresse->text().trimmed().length() < 5)
        erreurs << "• L'adresse doit contenir au moins 5 caractères.";
    if (ui->comboBox_nationalite->currentText().trimmed().isEmpty())
        erreurs << "• La nationalité est obligatoire.";

    if (!erreurs.isEmpty()) {
        QMessageBox::warning(this, "Saisie incorrecte", erreurs.join("\n"));
        return false;
    }
    return true;
}

// ======================= CRUD =======================

void MainWindow::on_pushButton_ajouter_clicked()
{
    if (!verifierSaisie())
        return;

    Client c(ui->lineEdit_nom->text().trimmed(), ui->lineEdit_prenom->text().trimmed(),
             ui->lineEdit_telephone->text(), ui->lineEdit_email->text().trimmed(),
             ui->lineEdit_adresse->text().trimmed(), ui->comboBox_nationalite->currentText().trimmed(),
             ui->comboBox_statut->currentText(), ui->dateEdit_inscription->date(), photoCourante);

    if (c.ajouter()) {
        QMessageBox::information(this, "Ajout", "Le client " + c.getPrenom() + " " + c.getNom()
                                                    + " a été ajouté.");
        on_pushButton_nouveau_clicked();
        chargerNationalites();
        rafraichir();
    } else {
        QMessageBox::critical(this, "Ajout impossible",
                              "Le client n'a pas été ajouté (cet e-mail est peut-être déjà utilisé).\n\n"
                              + Client::derniereErreur);
    }
}

void MainWindow::on_pushButton_modifier_clicked()
{
    if (idSelectionne < 0) {
        QMessageBox::warning(this, "Modifier", "Cliquez d'abord sur un client dans la liste.");
        return;
    }
    if (!verifierSaisie())
        return;

    Client c(ui->lineEdit_nom->text().trimmed(), ui->lineEdit_prenom->text().trimmed(),
             ui->lineEdit_telephone->text(), ui->lineEdit_email->text().trimmed(),
             ui->lineEdit_adresse->text().trimmed(), ui->comboBox_nationalite->currentText().trimmed(),
             ui->comboBox_statut->currentText(), ui->dateEdit_inscription->date(), photoCourante);

    if (c.modifier(idSelectionne)) {
        QMessageBox::information(this, "Modification", "Le client a été modifié.");
        chargerNationalites();
        rafraichir();
    } else {
        QMessageBox::critical(this, "Modification impossible",
                              "Le client n'a pas été modifié.\n\n" + Client::derniereErreur);
    }
}

void MainWindow::on_pushButton_supprimer_clicked()
{
    if (idSelectionne < 0) {
        QMessageBox::warning(this, "Supprimer", "Cliquez d'abord sur un client dans la liste.");
        return;
    }

    // Regle de gestion : on ne supprime pas un client qui a des reservations
    int sejours = Client::nombreSejours(idSelectionne);
    if (sejours > 0) {
        QMessageBox::warning(this, "Suppression impossible",
                             "Ce client a " + QString::number(sejours)
                             + " réservation(s) enregistrée(s).\n"
                               "Passez plutôt son statut à « Inactif ».");
        return;
    }

    QString nom = ui->lineEdit_prenom->text() + " " + ui->lineEdit_nom->text();
    if (QMessageBox::question(this, "Supprimer", "Supprimer définitivement le client " + nom + " ?")
        != QMessageBox::Yes)
        return;

    if (Client::supprimer(idSelectionne)) {
        if (!photoCourante.isEmpty())
            QFile::remove(Client::dossierPhotos() + "/" + photoCourante);
        on_pushButton_nouveau_clicked();
        chargerNationalites();
        rafraichir();
    } else {
        QMessageBox::critical(this, "Suppression impossible", Client::derniereErreur);
    }
}

void MainWindow::on_pushButton_nouveau_clicked()
{
    idSelectionne = -1;
    ui->lineEdit_nom->clear();
    ui->lineEdit_prenom->clear();
    ui->lineEdit_telephone->clear();
    ui->lineEdit_email->clear();
    ui->lineEdit_adresse->clear();
    ui->comboBox_nationalite->setCurrentIndex(0);
    ui->comboBox_statut->setCurrentIndex(0);
    ui->dateEdit_inscription->setDate(QDate::currentDate());
    ui->tableView_clients->clearSelection();
    photoCourante.clear();
    afficherPhoto(QString());
}

// Clic sur une ligne : le formulaire se remplit avec ce client
void MainWindow::on_tableView_clients_clicked(const QModelIndex &index)
{
    int id = index.sibling(index.row(), 0).data().toInt();
    Client c;
    if (!c.chargerDepuisBase(id))
        return;

    idSelectionne = id;
    ui->lineEdit_nom->setText(c.getNom());
    ui->lineEdit_prenom->setText(c.getPrenom());
    ui->lineEdit_telephone->setText(c.getTelephone());
    ui->lineEdit_email->setText(c.getEmail());
    ui->lineEdit_adresse->setText(c.getAdresse());
    ui->comboBox_nationalite->setCurrentText(c.getNationalite());
    ui->comboBox_statut->setCurrentText(c.getStatut());
    ui->dateEdit_inscription->setDate(c.getDateInscription());
    photoCourante = c.getPhoto();
    afficherPhoto(photoCourante);
}

// ======================= METIER 4 : PHOTO DU CLIENT =======================

void MainWindow::afficherPhoto(const QString &fichier)
{
    QString chemin = Client::dossierPhotos() + "/" + fichier;
    if (fichier.isEmpty() || !QFile::exists(chemin)) {
        ui->label_photo->setPixmap(QPixmap());
        ui->label_photo->setText("Aucune photo");
        return;
    }
    QPixmap image(chemin);
    ui->label_photo->setPixmap(image.scaled(ui->label_photo->size(), Qt::KeepAspectRatio,
                                            Qt::SmoothTransformation));
}

// Enregistre l'image dans le dossier photos_clients et la met dans le formulaire
bool MainWindow::enregistrerPhoto(const QImage &image)
{
    if (image.isNull())
        return false;
    QImage reduite = image.width() > 600 || image.height() > 600
                         ? image.scaled(600, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation)
                         : image;
    QString nom = "client_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz") + ".jpg";
    if (!reduite.save(Client::dossierPhotos() + "/" + nom, "JPG", 90))
        return false;
    photoCourante = nom;
    afficherPhoto(nom);
    return true;
}

void MainWindow::on_pushButton_capturer_clicked()
{
    if (!CameraDialog::webcamDisponible()) {
        QMessageBox::warning(this, "Webcam", "Aucune webcam n'a été détectée sur cet ordinateur.\n"
                                             "Utilisez « Importer une photo ».");
        return;
    }
    CameraDialog camera(this);
    if (camera.exec() == QDialog::Accepted && enregistrerPhoto(camera.photo()))
        QMessageBox::information(this, "Photo",
                                 "Photo prise. Cliquez sur Ajouter ou Modifier pour l'enregistrer.");
}

void MainWindow::on_pushButton_importer_clicked()
{
    QString fichier = QFileDialog::getOpenFileName(
        this, "Choisir la photo du client",
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        "Images (*.png *.jpg *.jpeg *.bmp)");
    if (fichier.isEmpty())
        return;
    if (!enregistrerPhoto(QImage(fichier)))
        QMessageBox::warning(this, "Photo", "Impossible de lire cette image.");
}

void MainWindow::on_pushButton_retirerPhoto_clicked()
{
    photoCourante.clear();
    afficherPhoto(QString());
}

// ======================= METIER 5 : FICHE CLIENT PDF / WORD =======================

void MainWindow::exporterFiche(bool formatWord)
{
    if (idSelectionne < 0) {
        QMessageBox::warning(this, "Fiche client", "Cliquez d'abord sur un client dans la liste.");
        return;
    }

    QString extension = formatWord ? "doc" : "pdf";
    QString nomFichier = "fiche_client_" + ui->lineEdit_nom->text().simplified().replace(' ', '_')
                         + "_" + ui->lineEdit_prenom->text().simplified().replace(' ', '_')
                         + "." + extension;
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString fichier = QFileDialog::getSaveFileName(
        this, "Enregistrer la fiche client", dossier + "/" + nomFichier,
        formatWord ? "Document Word (*.doc)" : "Document PDF (*.pdf)");
    if (fichier.isEmpty())
        return;

    if (!Client::exporterFiche(idSelectionne, fichier, formatWord)) {
        QMessageBox::critical(this, "Fiche client", "La fiche n'a pas pu être créée.");
        return;
    }
    if (QMessageBox::question(this, "Fiche client",
                              "La fiche a été créée :\n" + fichier + "\n\nVoulez-vous l'ouvrir ?")
        == QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl::fromLocalFile(fichier));
}

void MainWindow::on_pushButton_fichePdf_clicked()
{
    exporterFiche(false);
}

void MainWindow::on_pushButton_ficheWord_clicked()
{
    exporterFiche(true);
}
