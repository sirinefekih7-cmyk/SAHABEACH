#ifndef ACCUEIL_H
#define ACCUEIL_H

#include <QWidget>

class MainWindow;
class ReservationWindow;

// Ecran de depart : l'utilisateur choisit le module a ouvrir.
// Il permet d'ajouter le module Reservations sans toucher aux fichiers du module Clients.
class Accueil : public QWidget
{
    Q_OBJECT

public:
    explicit Accueil(QWidget *parent = nullptr);
    ~Accueil();

private:
    MainWindow *fenetreClients = nullptr;               // module de Wissem (inchange)
    ReservationWindow *fenetreReservations = nullptr;   // module de Hamdi
};

#endif // ACCUEIL_H
