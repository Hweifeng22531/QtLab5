#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonObject>

class ChatClient;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_loginButton_clicked();
    void on_sayButton_clicked();
    void on_quitButton_clicked();

    void connectedToServer();
    void connectionLost();
    void connectionError(const QString &msg);
    void jsonReceived(const QJsonObject &doc);

private:
    void showSystemMessage(const QString &text);

    Ui::MainWindow *ui;
    ChatClient *m_chatClient = nullptr;
    QString m_nickname;
};
#endif // MAINWINDOW_H
