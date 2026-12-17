#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatserver.h"

#include <QCloseEvent>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_chatServer(new ChatServer(this))
{
    ui->setupUi(this);

    ui->titleLabel->setText(QStringLiteral("胡炜烽的聊天室（2024414290212）—— 服务器端"));

    connect(m_chatServer, &ChatServer::logMessage, this, &MainWindow::logMessage);

    logMessage(QStringLiteral("服务器未启动，点击下方按钮启动"));
}

MainWindow::~MainWindow()
{
    if (m_chatServer) {
        m_chatServer->blockSignals(true);   // 析构时不再回调 UI
        m_chatServer->stopServer();
    }
    delete ui;
}

void MainWindow::on_startStopButton_clicked()
{
    if (m_chatServer->isListening()) {
        m_chatServer->stopServer();
        ui->startStopButton->setText(QStringLiteral("启动服务器"));
        logMessage(QStringLiteral("服务器已停止"));
    } else {
        if (!m_chatServer->listen(QHostAddress::Any, 1967)) {
            QMessageBox::critical(this, QStringLiteral("错误"),
                                  QStringLiteral("无法启动服务器：%1")
                                      .arg(m_chatServer->errorString()));
            return;
        }
        logMessage(QStringLiteral("服务器已启动，监听端口 1967"));
        ui->startStopButton->setText(QStringLiteral("停止服务器"));
    }
}

void MainWindow::logMessage(const QString &msg)
{
    ui->logEditor->appendPlainText(msg);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_chatServer && m_chatServer->isListening())
        m_chatServer->stopServer();
    QMainWindow::closeEvent(event);
}
