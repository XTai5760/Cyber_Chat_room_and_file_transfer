#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTcpSocket>
#include <QFile>
#include <QDataStream>
#include <QFileDialog>
#include <QDir>
#include <QDebug>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

private slots:
    void connectServer();
    void disconnectServer();
    void sendMessage();
    void chooseFile();
    void sendFile();
    void readyRead();

private:
    Ui::Widget *ui;
    QTcpSocket *tcpSocket;

    // 文件发送
    QString filePath;
    QString fileName;
    qint64 fileSize = 0;

    // 文件接收
    bool receivingFile = false;
    QFile recvFile;
    QString recvFileName;
    qint64 recvFileBytesTotal = 0;
    qint64 recvFileBytesReceived = 0;
};

#endif // WIDGET_H
