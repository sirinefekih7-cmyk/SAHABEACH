#include "accueil.h"
#include "mainwindow.h"
#include "reservationwindow.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

Accueil::Accueil(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("SAHA BEACH");
    resize(420, 240);

    QLabel *titre = new QLabel("<span style=\"font-size:18pt; font-weight:600;\">SAHA BEACH</span>"
                               "&nbsp;&nbsp;<span style=\"font-size:12pt;\">Gestion d'hôtel</span>", this);
    titre->setObjectName("label_titre");    // meme style que le titre des autres fenetres
    titre->setTextFormat(Qt::RichText);

    QPushButton *boutonClients = new QPushButton("Gestion des clients", this);
    QPushButton *boutonReservations = new QPushButton("Gestion des réservations", this);
    boutonClients->setMinimumHeight(44);
    boutonReservations->setMinimumHeight(44);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(titre);
    layout->addStretch(1);
    layout->addWidget(boutonClients);
    layout->addWidget(boutonReservations);
    layout->addStretch(1);

    // Chaque fenetre est creee au premier clic, puis simplement reaffichee
    connect(boutonClients, &QPushButton::clicked, this, [this]() {
        if (!fenetreClients)
            fenetreClients = new MainWindow();
        fenetreClients->show();
        fenetreClients->raise();
        fenetreClients->activateWindow();
    });
    connect(boutonReservations, &QPushButton::clicked, this, [this]() {
        if (!fenetreReservations)
            fenetreReservations = new ReservationWindow();
        fenetreReservations->show();
        fenetreReservations->raise();
        fenetreReservations->activateWindow();
    });
}

Accueil::~Accueil()
{
    delete fenetreClients;
    delete fenetreReservations;
}
