#ifndef RESERVATIONWINDOW_H
#define RESERVATIONWINDOW_H

#include <QMainWindow>
#include <QModelIndex>
#include <QList>
#include "reservation.h"

class QSqlQueryModel;
class QShowEvent;

QT_BEGIN_NAMESPACE
namespace Ui { class ReservationWindow; }
QT_END_NAMESPACE

// Fenetre du module "Gestion des reservations" (Abdelkader Hamdi)
class ReservationWindow : public QMainWindow
{
    Q_OBJECT

public:
    ReservationWindow(QWidget *parent = nullptr);
    ~ReservationWindow();

protected:
    void showEvent(QShowEvent *event) override;   // recharge clients et chambres a l'ouverture

private slots:
    // Les noms "on_<objet>_<signal>" sont relies automatiquement aux widgets du .ui
    // ----- CRUD -----
    void on_pushButton_ajouter_clicked();
    void on_pushButton_modifier_clicked();
    void on_pushButton_supprimer_clicked();
    void on_pushButton_nouveau_clicked();
    void on_tableView_reservations_clicked(const QModelIndex &index);
    // ----- Metiers 1, 2, 3 : recherche, tri, filtres -----
    void rafraichir();
    void on_pushButton_reinitialiser_clicked();
    // ----- Metier 4 : QR code -----
    void on_pushButton_enregistrerQr_clicked();
    // ----- Metier 5 : historique, annulation -----
    void on_pushButton_annuler_clicked();
    void on_pushButton_historique_clicked();
    void on_pushButton_historiqueComplet_clicked();
    // ----- Prix calcule automatiquement -----
    void calculerPrix();

private:
    Ui::ReservationWindow *ui;
    QString referenceSelectionnee;      // reservation cliquee dans le tableau (vide = aucune)
    QList<ChoixListe> listeChambres;    // chambres de la liste deroulante (capacite, prix)
    double prixCourant = 0;

    void afficherModele(QSqlQueryModel *modele);
    void chargerListes();
    void afficherQr(const QString &reference);
    bool verifierSaisie(bool ajout);
    void ouvrirHistorique(const QString &reference);
    Reservation reservationDuFormulaire() const;
};

#endif // RESERVATIONWINDOW_H
