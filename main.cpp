#include "accueil.h"
#include "connexion.h"

#include <QApplication>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setFont(QFont("Segoe UI", 10));

    // Charte graphique SAHA BEACH
    a.setStyleSheet(
        "QMainWindow { background: #f3f6f9; }"
        "QLabel#label_titre { color: white; background: #0e4d6e; padding: 10px 16px;"
        "  border-radius: 6px; }"
        "QGroupBox { border: 1px solid #cfd8e3; border-radius: 6px; margin-top: 12px;"
        "  background: white; padding: 8px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: #0e4d6e; }"
        "QPushButton { background: #0e4d6e; color: white; border: none; border-radius: 4px;"
        "  padding: 6px 12px; }"
        "QPushButton:hover { background: #156c98; }"
        "QPushButton:disabled { background: #b8c4cf; }"
        "QPushButton#pushButton_supprimer { background: #b3261e; }"
        "QPushButton#pushButton_supprimer:hover { background: #d0342b; }"
        "QPushButton#pushButton_nouveau, QPushButton#pushButton_reinitialiser,"
        "QPushButton#pushButton_retirerPhoto { background: #e3e8ee; color: #1d2733; }"
        "QTableView { background: white; alternate-background-color: #f2f6f9;"
        "  selection-background-color: #156c98; gridline-color: #e1e6ec; }"
        "QHeaderView::section { background: #e8eef3; padding: 5px; border: none;"
        "  border-right: 1px solid #d5dde5; }"
        "QLabel#label_photo { border: 1px dashed #9aa8b6; background: #fafbfc; color: #6b7785; }"
        "QLabel#label_compteur { color: #55606b; }");

    if (!Connexion::ouvrir()) {
        QMessageBox::critical(nullptr, "Base de données",
                              "Connexion à Oracle impossible :\n"
                              + QSqlDatabase::database().lastError().text());
        return 1;
    }

    Accueil w;   // ecran de choix : Clients ou Reservations
    w.show();
    return a.exec();
}
