#ifndef TRAYMANAGER_H
#define TRAYMANAGER_H

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QHotkey>
#include "mainwindow.h"

class TrayManager : public QObject
{
    Q_OBJECT
public:
    explicit TrayManager(MainWindow *mainwindow, QObject *parent = nullptr);
    void setMessages(const QList<MessageItem> &msgs);
    void setHotkey(const QString &key);
     void setAutoInsert(bool enabled) { autoInsert = enabled; }

private slots:
    void showMenu();

private:
    QSystemTrayIcon trayIcon;
    QMenu menu;
    QScopedPointer<QHotkey> hotkey;
    QList<MessageItem> messages;
    bool autoInsert = true;
    MainWindow *mainWindow = nullptr;
    void insertTextToActiveWindow(const QString &text);
};

#endif // TRAYMANAGER_H
