#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QModelIndex>

class QSqlQueryModel;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Les noms "on_<objet>_<signal>" sont relies automatiquement aux widgets du .ui
    // ----- CRUD -----
    void on_pushButton_ajouter_clicked();
    void on_pushButton_modifier_clicked();
    void on_pushButton_supprimer_clicked();
    void on_pushButton_nouveau_clicked();
    void on_tableView_clients_clicked(const QModelIndex &index);
    // ----- Metiers 1, 2, 3 : recherche, tri, filtres -----
    void rafraichir();
    void on_pushButton_reinitialiser_clicked();
    // ----- Metier 4 : photo -----
    void on_pushButton_capturer_clicked();
    void on_pushButton_importer_clicked();
    void on_pushButton_retirerPhoto_clicked();
    // ----- Metier 5 : fiche client -----
    void on_pushButton_fichePdf_clicked();
    void on_pushButton_ficheWord_clicked();

private:
    Ui::MainWindow *ui;
    int idSelectionne = -1;     // client clique dans le tableau (-1 = aucun)
    QString photoCourante;      // nom du fichier photo du formulaire

    void afficherModele(QSqlQueryModel *modele);
    void chargerNationalites();
    void afficherPhoto(const QString &fichier);
    bool enregistrerPhoto(const QImage &image);
    bool verifierSaisie();
    void exporterFiche(bool formatWord);
};

#endif // MAINWINDOW_H
