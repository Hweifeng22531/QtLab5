#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatclient.h"

#include <QMessageBox>
#include <QJsonArray>

namespace {
constexpr quint16 kServerPort = 1967;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->titleLabel->setText(QStringLiteral("胡炜烽的聊天室（2024414290212）"));
    ui->stackedWidget->setCurrentWidget(ui->loginPage);

    // 回车发送：主键盘 Enter 与小键盘 Enter 都会触发 returnPressed
    connect(ui->sayLineEdit, &QLineEdit::returnPressed,
            this, &MainWindow::on_sayButton_clicked);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_loginButton_clicked()
{
    const QString name = ui->usernameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先填写昵称"));
        return;
    }
    m_nickname = name;

    if (!m_chatClient) {
        m_chatClient = new ChatClient(this);
        connect(m_chatClient, &ChatClient::connected, this, &MainWindow::connectedToServer);
        connect(m_chatClient, &ChatClient::disconnected, this, &MainWindow::connectionLost);
        connect(m_chatClient, &ChatClient::jsonReceived, this, &MainWindow::jsonReceived);
        connect(m_chatClient, &ChatClient::errorOccurred, this, &MainWindow::connectionError);
    }

    const QString host = ui->serverEdit->text().trimmed();
    ui->loginButton->setEnabled(false);
    ui->loginButton->setText(QStringLiteral("连接中…"));
    m_chatClient->connectToServer(QHostAddress(host), kServerPort);
}

void MainWindow::connectedToServer()
{
    ui->loginButton->setEnabled(true);
    ui->loginButton->setText(QStringLiteral("连接服务器"));
    ui->roomTextEdit->clear();
    ui->userListWidget->clear();
    ui->stackedWidget->setCurrentWidget(ui->chatPage);

    // 登录：昵称放在 text 里，和老师的协议一致
    m_chatClient->sendMessage(m_nickname, QStringLiteral("login"));
}

void MainWindow::connectionLost()
{
    ui->loginButton->setEnabled(true);
    ui->loginButton->setText(QStringLiteral("连接服务器"));
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
    QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("与服务器的连接已断开"));
}

void MainWindow::connectionError(const QString &msg)
{
    ui->loginButton->setEnabled(true);
    ui->loginButton->setText(QStringLiteral("连接服务器"));
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
    QMessageBox::warning(this, QStringLiteral("连接失败"), msg);
}

void MainWindow::on_sayButton_clicked()
{
    const QString text = ui->sayLineEdit->text().trimmed();
    if (text.isEmpty() || !m_chatClient)
        return;

    m_chatClient->sendMessage(text, QStringLiteral("message"));
    ui->roomTextEdit->append(QStringLiteral("我：") + text);
    ui->sayLineEdit->clear();
}

void MainWindow::on_quitButton_clicked()
{
    close();
}

void MainWindow::jsonReceived(const QJsonObject &doc)
{
    const QString type = doc.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("message")) {
        const QString sender = doc.value(QStringLiteral("sender")).toString();
        const QString text = doc.value(QStringLiteral("text")).toString();
        // 自己发的消息已经在本地显示过，这里跳过，避免重复
        if (sender == m_nickname)
            return;
        ui->roomTextEdit->append(sender + QStringLiteral("：") + text);
    } else if (type == QStringLiteral("newuser")) {
        showSystemMessage(doc.value(QStringLiteral("username")).toString()
                          + QStringLiteral(" 加入了聊天室"));
    } else if (type == QStringLiteral("remove")) {
        showSystemMessage(doc.value(QStringLiteral("username")).toString()
                          + QStringLiteral(" 离开了聊天室"));
    } else if (type == QStringLiteral("userlist")) {
        ui->userListWidget->clear();
        const QJsonArray arr = doc.value(QStringLiteral("userlist")).toArray();
        for (const QJsonValue &value : arr) {
            QString name = value.toString();
            if (name == m_nickname)
                name += QStringLiteral("*");   // 自己带星号，和视频一致
            ui->userListWidget->addItem(name);
        }
    }
}

void MainWindow::showSystemMessage(const QString &text)
{
    ui->roomTextEdit->append(QStringLiteral("【系统】") + text);
}
