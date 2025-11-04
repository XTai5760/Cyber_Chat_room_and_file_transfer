#include "widget.h"
#include "ui_widget.h"

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    tcpServer = new QTcpServer(this);

    connect(ui->openBt, &QPushButton::clicked, this, &Widget::startServer);
    connect(ui->closeBt, &QPushButton::clicked, this, &Widget::stopServer);
    connect(ui->sendBt, &QPushButton::clicked, this, &Widget::sendMessage);
    connect(ui->chooseFileBt, &QPushButton::clicked, this, &Widget::chooseFile);
    connect(ui->sendBt, &QPushButton::clicked, this, &Widget::sendFile);
    connect(ui->sendFileBt, &QPushButton::clicked, this, &Widget::sendFile);
    connect(tcpServer, &QTcpServer::newConnection, this, &Widget::newConnection);
}

Widget::~Widget()
{
    delete ui;
}

void Widget::startServer()
{
    quint16 port = ui->portEdit->text().toUShort();
    if (tcpServer->listen(QHostAddress::Any, port))
        ui->recvEdit->appendPlainText("✅ 服务器已启动");
}

void Widget::stopServer()
{
    for (QTcpSocket *c : clientList)
        c->disconnectFromHost();
    tcpServer->close();
    ui->recvEdit->appendPlainText("❌ 服务器已关闭");
}

void Widget::newConnection()
{
    QTcpSocket *client = tcpServer->nextPendingConnection();
    clientList << client;
    connect(client, &QTcpSocket::readyRead, this, &Widget::readyRead);
    connect(client, &QTcpSocket::disconnected, this, &Widget::clientDisconnected);
    ui->recvEdit->appendPlainText("🟢 新客户端连接：" + client->peerAddress().toString());
}

void Widget::clientDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    clientList.removeAll(client);
    client->deleteLater();
    ui->recvEdit->appendPlainText("🔴 客户端断开连接");
}

void Widget::readyRead()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    RecvState &st = clientStates[client];

    if (st.receiving) {
        QByteArray chunk = client->read(qMin(st.total - st.received, client->bytesAvailable()));
        st.file->write(chunk);
        st.received += chunk.size();
        if (st.received >= st.total) {
            st.file->close();
            delete st.file;
            st.file = nullptr;
            st.receiving = false;
            ui->recvEdit->appendPlainText(QString("✅ 已接收完整文件：%1 (%2 bytes)").arg(st.fileName).arg(st.total));
        }
        return;
    }

    QDataStream in(client);
    in.setVersion(QDataStream::Qt_5_12);
    in.startTransaction();
    QString flag;
    in >> flag;
    if (!in.commitTransaction()) return;

    if (flag == "MESSAGE") {
        QString msg;
        in >> msg;
        ui->recvEdit->appendPlainText("💬 客户端：" + msg);
    } else if (flag == "FILE_TRANSFER") {
        in.startTransaction();
        QString fname;
        qint64 fsize;
        in >> fname >> fsize;
        if (!in.commitTransaction()) return;

        RecvState s;
        s.receiving = true;
        s.fileName = fname;
        s.total = fsize;
        s.received = 0;
        QString savePath = "recv/" + fname;
        QDir().mkpath("recv");
        s.file = new QFile(savePath);
        s.file->open(QIODevice::WriteOnly);
        clientStates[client] = s;
        ui->recvEdit->appendPlainText(QString("⬇️ 开始接收文件：%1 (%2 bytes)").arg(fname).arg(fsize));
    }
}

void Widget::sendMessage()
{
    QString msg = ui->sendEdit->text();
    if (msg.isEmpty()) return;

    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << QString("MESSAGE") << msg;

    for (QTcpSocket *client : clientList) {
        client->write(data);
        client->flush();
    }

    ui->recvEdit->appendPlainText("📤 服务器发送：" + msg);
    ui->sendEdit->clear();
}

void Widget::chooseFile()
{
    filePath = QFileDialog::getOpenFileName(this, "选择文件");
    if (filePath.isEmpty()) return;

    QFileInfo info(filePath);
    fileName = info.fileName();
    fileSize = info.size();
    ui->recvEdit->appendPlainText(QString("📁 已选择文件：%1 (%2 字节)").arg(fileName).arg(fileSize));
}

void Widget::sendFile()
{
    if (filePath.isEmpty()) return;

    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) return;

    QByteArray header;
    QDataStream out(&header, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << QString("FILE_TRANSFER") << fileName << fileSize;

    const qint64 chunkSize = 64 * 1024;

    for (QTcpSocket *client : clientList) {
        client->write(header);
        client->flush();

        f.seek(0);
        while (!f.atEnd()) {
            QByteArray chunk = f.read(chunkSize);
            client->write(chunk);
            client->flush();
        }
    }

    f.close();
    ui->recvEdit->appendPlainText("📤 文件发送完成");
}
