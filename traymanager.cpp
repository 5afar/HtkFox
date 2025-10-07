#include "traymanager.h"
#include <QClipboard>
#include <QApplication>
#include <QAction>
#include <QCursor>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

TrayManager::TrayManager(MainWindow *mainWindow, QObject *parent)
    : QObject(parent)
    , mainWindow(mainWindow)
{
    trayIcon.setIcon(QIcon(":/resources/logo.jpg"));
    trayIcon.setToolTip("HtkFox");
    trayIcon.setVisible(true);

    // 🔔 обработка кликов по иконке
    connect(&trayIcon, &QSystemTrayIcon::activated, this, [mainWindow,this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) { // ЛКМ
            if (!mainWindow) return;

            if (mainWindow->isVisible()) {
                mainWindow->hide();
            } else {
                mainWindow->showNormal();
                mainWindow->activateWindow();
            }
        } else if (reason == QSystemTrayIcon::Context) {
            showMenu(); // ПКМ — открыть контекстное меню
        }
    });
}

void TrayManager::setMessages(const QList<MessageItem> &msgs)
{
    messages = msgs;
}

void TrayManager::setHotkey(const QString &key)
{
    if (hotkey)
        hotkey->setRegistered(false);

    hotkey.reset(new QHotkey(QKeySequence(key), true, this));

    connect(hotkey.data(), &QHotkey::activated, this, &TrayManager::showMenu);
}

void TrayManager::showMenu()
{
    menu.clear();

    QAction *openAction = menu.addAction("Открыть окно");
    connect(openAction, &QAction::triggered, [this]() {
        if (mainWindow) {
            mainWindow->showNormal();
            mainWindow->activateWindow();
        }
    });

    menu.addSeparator();

    // Группируем сообщения по категориям
    QMap<QString, QList<MessageItem>> grouped;
    for (const auto &msg : messages)
        grouped[msg.category].append(msg);

    for (auto it = grouped.begin(); it != grouped.end(); ++it) {
        QMenu *subMenu = menu.addMenu(it.key());
        for (const auto &msg : it.value()) {
            QAction *action = subMenu->addAction(msg.title);
            connect(action, &QAction::triggered, [this, msg]() {
                if (autoInsert)
                    insertTextToActiveWindow(msg.text);
                else
                    QApplication::clipboard()->setText(msg.text);
            });
        }
    }

    menu.addSeparator();
    menu.addAction("Выход", qApp, &QApplication::quit);

    menu.exec(QCursor::pos());
}
void TrayManager::insertTextToActiveWindow(const QString &text)
{
    QApplication::clipboard()->setText(text);
#ifdef Q_OS_WIN
    // Преобразуем текст в последовательность символов Unicode
    // Отправляем Ctrl+V
    INPUT inputs[4] = {};

    // Ctrl down
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_CONTROL;

    // V down
    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = 'V';

    // V up
    inputs[2].type = INPUT_KEYBOARD;
    inputs[2].ki.wVk = 'V';
    inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;

    // Ctrl up
    inputs[3].type = INPUT_KEYBOARD;
    inputs[3].ki.wVk = VK_CONTROL;
    inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(4, inputs, sizeof(INPUT));
#endif
}
