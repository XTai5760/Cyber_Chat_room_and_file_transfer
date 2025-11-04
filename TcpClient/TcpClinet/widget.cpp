#include "widget.h"
#include "ui_widget.h"

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);

    tcpSocket = new QTcpSocket(this);

    connect(ui->openBt, &QPushButton::clicked, this, &Widget::connectServer);
    connect(ui->closeBt, &QPushButton::clicked, this, &Widget::disconnectServer);
    connect(ui->sendBt, &QPushButton::clicked, this, &Widget::sendMessage);
    connect(ui->chooseFileBt, &QPushButton::clicked, this, &Widget::chooseFile);
    connect(ui->sendBt, &QPushButton::clicked, this, &Widget::sendFile);
    connect(ui->sendFileBt, &QPushButton::clicked, this, &Widget::sendFile);

    connect(tcpSocket, &QTcpSocket::readyRead, this, &Widget::readyRead);
}

Widget::~Widget()
{
    delete ui;
}

void Widget::connectServer()
{
    QString ip = ui->iPEdit->text();
    quint16 port = ui->portEdit->text().toUShort();
    tcpSocket->connectToHost(ip, port);
    ui->recvEdit->appendPlainText("✅ 已连接服务器");
}

void Widget::disconnectServer()
{
    tcpSocket->disconnectFromHost();
    ui->recvEdit->appendPlainText("❌ 已断开服务器");
}

void Widget::sendMessage()
{
    QString msg = ui->sendEdit->text();
    if (msg.isEmpty()) return;

    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << QString("MESSAGE") << msg;

    tcpSocket->write(data);
    tcpSocket->flush();
    ui->recvEdit->appendPlainText("🧑‍💻 我：" + msg);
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
    if (filePath.isEmpty() || !tcpSocket->isOpen()) {
        ui->recvEdit->appendPlainText("⚠️ 未选择文件或未连接服务器");
        return;
    }

    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        ui->recvEdit->appendPlainText("❌ 打开文件失败");
        return;
    }

    QByteArray header;
    QDataStream out(&header, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << QString("FILE_TRANSFER") << fileName << fileSize;

    tcpSocket->write(header);
    tcpSocket->flush();

    const qint64 chunkSize = 64 * 1024;
    while (!f.atEnd()) {
        QByteArray chunk = f.read(chunkSize);
        tcpSocket->write(chunk);
        tcpSocket->flush();
    }

    f.close();
    ui->recvEdit->appendPlainText("📤 文件发送完成");
}

void Widget::readyRead()
{
    if (receivingFile) {
        QByteArray chunk = tcpSocket->read(qMin(recvFileBytesTotal - recvFileBytesReceived, tcpSocket->bytesAvailable()));
        recvFile.write(chunk);
        recvFileBytesReceived += chunk.size();
        if (recvFileBytesReceived >= recvFileBytesTotal) {
            recvFile.close();
            receivingFile = false;
            ui->recvEdit->appendPlainText(QString("✅ 文件接收完成：%1 (%2 bytes)").arg(recvFileName).arg(recvFileBytesTotal));
        }
        return;
    }

    QDataStream in(tcpSocket);
    in.setVersion(QDataStream::Qt_5_12);
    in.startTransaction();
    QString flag;
    in >> flag;
    if (!in.commitTransaction()) return;

    if (flag == "MESSAGE") {
        QString msg;
        in >> msg;
        ui->recvEdit->appendPlainText("💬 服务器：" + msg);
    } else if (flag == "FILE_TRANSFER") {
        in.startTransaction();
        QString fname;
        qint64 fsize;
        in >> fname >> fsize;
        if (!in.commitTransaction()) return;

        recvFileName = fname;
        recvFileBytesTotal = fsize;
        recvFileBytesReceived = 0;
        QDir().mkpath("recv");
        QString savePath = "recv/" + recvFileName;
        recvFile.setFileName(savePath);
        recvFile.open(QIODevice::WriteOnly);
        receivingFile = true;

        ui->recvEdit->appendPlainText(QString("⬇️ 开始接收文件：%1 (%2 bytes)").arg(recvFileName).arg(recvFileBytesTotal));
    }
}
