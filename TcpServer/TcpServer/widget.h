#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTcpServer>
#include <QTcpSocket>
#include <QFile>
#include <QDataStream>
#include <QFileDialog>
#include <QDir>
#include <QHash>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

struct RecvState {
    bool receiving = false;
    QFile *file = nullptr;
    QString fileName;
    qint64 total = 0;
    qint64 received = 0;
};

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

private slots:
    void startServer();
    void stopServer();
    void newConnection();
    void clientDisconnected();
    void readyRead();
    void sendMessage();
    void chooseFile();
    void sendFile();

private:
    Ui::Widget *ui;
    QTcpServer *tcpServer;
    QList<QTcpSocket*> clientList;

    QString filePath;
    QString fileName;
    qint64 fileSize = 0;

    QHash<QTcpSocket*, RecvState> clientStates;
};

#endif // WIDGET_H
