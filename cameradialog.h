#ifndef CAMERADIALOG_H
#define CAMERADIALOG_H

#include <QDialog>
#include <QImage>
#include <QMediaCaptureSession>

class QCamera;
class QImageCapture;

// Metier 4 : fenetre qui affiche la webcam et capture la photo du client
class CameraDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CameraDialog(QWidget *parent = nullptr);
    QImage photo() const { return image; }
    static bool webcamDisponible();

private:
    QCamera *camera;
    QImageCapture *capture;
    QMediaCaptureSession session;
    QImage image;
};

#endif // CAMERADIALOG_H
