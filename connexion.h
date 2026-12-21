#ifndef CONNEXION_H
#define CONNEXION_H

// Connexion entre Qt et la base Oracle, via la source ODBC "HotelDSN"
class Connexion
{
public:
    static bool ouvrir();
    static void fermer();
};

#endif // CONNEXION_H
