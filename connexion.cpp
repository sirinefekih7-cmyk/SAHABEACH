#include "connexion.h"
#include <QSqlDatabase>

bool Connexion::ouvrir()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC");
    db.setDatabaseName("HotelDSN");   // source de donnees ODBC 64 bits (pilote "Oracle in XE")
    db.setUserName("hotel");          // utilisateur Oracle du projet
    db.setPassword("hotel");
    return db.open();
}

void Connexion::fermer()
{
    QSqlDatabase::database().close();
}
