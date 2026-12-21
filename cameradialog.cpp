#include "cameradialog.h"

#include <QCamera>
#include <QImageCapture>
#include <QMediaDevices>
#include <QVideoWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QMessageBox>

CameraDialog::CameraDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Prendre une photo du client");
    resize(640, 540);

    QVideoWidget *video = new QVideoWidget(this);
    QPushButton *boutonCapturer = new QPushButton("Capturer la photo", this);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(video, 1);
    layout->addWidget(boutonCapturer);

    camera = new QCamera(QMediaDevices::defaultVideoInput(), this);
    capture = new QImageCapture(this);
    session.setCamera(camera);
    session.setImageCapture(capture);
    session.setVideoOutput(video);

    connect(boutonCapturer, &QPushButton::clicked, this, [this]() {
        capture->capture();
    });
    connect(capture, &QImageCapture::imageCaptured, this, [this](int, const QImage &img) {
        image = img;
        accept();
    });
    connect(camera, &QCamera::errorOccurred, this, [this](QCamera::Error, const QString &message) {
        QMessageBox::warning(this, "Webcam", "Erreur de la webcam :\n" + message);
    });

    camera->start();
}

bool CameraDialog::webcamDisponible()
{
    return !QMediaDevices::videoInputs().isEmpty();
}
