#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QHotkey>
#include <QListWidgetItem>


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


class TrayManager;

struct MessageItem {
    QString title;
    QString text;
    QString category;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void addMessage();
    void removeMessage();
    void updateHotkey();
    void exportMessages();
    void importMessages();
    void onMessageSelected(QListWidgetItem *item);
    void updateMessage();

private:
    Ui::MainWindow *ui;
    TrayManager *tray;
    QList<MessageItem> messages;
    QString hotkeySequence;
    bool autoInsert = true;
    int selectedIndex = -1;
    void loadSettings();
    void saveSettings();
};
#endif // MAINWINDOW_H
