#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "traymanager.h"
#include <QSettings>
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFileDialog>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , tray(new TrayManager(this,this))
{
    ui->setupUi(this);
    connect(ui->listWidget, &QListWidget::itemDoubleClicked, this, &MainWindow::onMessageSelected);
    connect(ui->updateButton, &QPushButton::clicked, this, &MainWindow::updateMessage);

    setWindowIcon(QIcon(":/resources/logo.jpg"));

    loadSettings();

    connect(ui->addButton, &QPushButton::clicked, this, &MainWindow::addMessage);
    connect(ui->removeButton, &QPushButton::clicked, this, &MainWindow::removeMessage);
    connect(ui->keySequenceEdit, &QKeySequenceEdit::keySequenceChanged, this, &MainWindow::updateHotkey);

    connect(ui->actionExport, &QAction::triggered, this, &MainWindow::exportMessages);
    connect(ui->actionImport, &QAction::triggered, this, &MainWindow::importMessages);


    tray->setMessages(messages);
    tray->setHotkey(hotkeySequence);
    tray->setAutoInsert(autoInsert);
    connect(ui->autoInsertCheck, &QCheckBox::toggled, [this](bool checked){
        autoInsert = checked;
        tray->setAutoInsert(checked);
    });
}

MainWindow::~MainWindow()
{
    saveSettings();
    delete ui;
}


void MainWindow::addMessage()
{
    QString title = ui->titleEdit->text().trimmed();
    QString text = ui->messageEdit->toPlainText().trimmed();
    QString category = ui->categoryCombo->currentText().trimmed();

    if (title.isEmpty() || text.isEmpty() || category.isEmpty())
        return;

    MessageItem item{title, text, category};
    messages.append(item);

    ui->listWidget->addItem(QString("[%1] %2").arg(category, title));

    if (ui->categoryCombo->findText(category) == -1)
        ui->categoryCombo->addItem(category);

    tray->setMessages(messages);

    ui->titleEdit->clear();
    ui->messageEdit->clear();
}

void MainWindow::removeMessage()
{
    int row = ui->listWidget->currentRow();
    if (row < 0) return;

    ui->listWidget->takeItem(row);
    messages.removeAt(row);
    tray->setMessages(messages);
}

void MainWindow::updateHotkey()
{
    hotkeySequence = ui->keySequenceEdit->keySequence().toString();
    tray->setHotkey(hotkeySequence);
}

void MainWindow::loadSettings()
{
    QSettings s("Foxford", "HtkFox");
    int size = s.beginReadArray("messages");
    for (int i = 0; i < size; ++i) {
        s.setArrayIndex(i);
        MessageItem m;
        m.title = s.value("title").toString();
        m.text = s.value("text").toString();
        m.category = s.value("category", "Общее").toString();
        messages.append(m);

        ui->listWidget->addItem(QString("[%1] %2").arg(m.category, m.title));
        if (ui->categoryCombo->findText(m.category) == -1)
            ui->categoryCombo->addItem(m.category);
    }
    s.endArray();

    hotkeySequence = s.value("hotkey").toString();
    ui->keySequenceEdit->setKeySequence(QKeySequence(hotkeySequence));
    autoInsert = s.value("autoInsert", true).toBool();
    ui->autoInsertCheck->setChecked(autoInsert);
}


void MainWindow::saveSettings()
{
    QSettings s("Foxford", "HtkFox");
    s.beginWriteArray("messages");
    for (int i = 0; i < messages.size(); ++i) {
        s.setArrayIndex(i);
        s.setValue("title", messages[i].title);
        s.setValue("text", messages[i].text);
        s.setValue("category", messages[i].category);
    }
    s.endArray();

    s.setValue("hotkey", hotkeySequence);
    s.setValue("autoInsert", ui->autoInsertCheck->isChecked());
}


void MainWindow::exportMessages()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Экспорт сообщений", "", "JSON Files (*.json)");
    if (fileName.isEmpty())
        return;

    QJsonArray arr;
    for (const auto &m : messages) {
        QJsonObject o;
        o["title"] = m.title;
        o["text"] = m.text;
        o["category"] = m.category;
        arr.append(o);
    }

    QJsonDocument doc(arr);
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        QMessageBox::information(this, "Экспорт", "Сообщения успешно экспортированы.");
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить файл.");
    }
}

void MainWindow::importMessages()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Импорт сообщений", "", "JSON Files (*.json)");
    if (fileName.isEmpty())
        return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл.");
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        QMessageBox::warning(this, "Ошибка", "Некорректный формат файла.");
        return;
    }

    QJsonArray arr = doc.array();
    for (const QJsonValue &v : arr) {
        if (!v.isObject()) continue;
        QJsonObject o = v.toObject();

        MessageItem m;
        m.title = o["title"].toString();
        m.text = o["text"].toString();
        m.category = o["category"].toString();

        if (m.title.isEmpty() || m.text.isEmpty())
            continue;

        messages.append(m);
        ui->listWidget->addItem(QString("[%1] %2").arg(m.category, m.title));

        if (ui->categoryCombo->findText(m.category) == -1)
            ui->categoryCombo->addItem(m.category);
    }

    tray->setMessages(messages);
    saveSettings();

    QMessageBox::information(this, "Импорт", "Сообщения успешно импортированы.");
}
void MainWindow::onMessageSelected(QListWidgetItem *item)
{
    selectedIndex = ui->listWidget->row(item);
    if (selectedIndex < 0 || selectedIndex >= messages.size())
        return;

    const MessageItem &m = messages[selectedIndex];
    ui->titleEdit->setText(m.title);
    ui->messageEdit->setText(m.text);

    int idx = ui->categoryCombo->findText(m.category);
    if (idx >= 0)
        ui->categoryCombo->setCurrentIndex(idx);
    else
        ui->categoryCombo->setEditText(m.category);
}
void MainWindow::updateMessage()
{
    if (selectedIndex < 0 || selectedIndex >= messages.size())
        return;

    QString newTitle = ui->titleEdit->text().trimmed();
    QString newText = ui->messageEdit->toPlainText().trimmed();
    QString newCategory = ui->categoryCombo->currentText().trimmed();

    if (newTitle.isEmpty() || newText.isEmpty() || newCategory.isEmpty())
        return;

    // Обновляем запись
    messages[selectedIndex].title = newTitle;
    messages[selectedIndex].text = newText;
    messages[selectedIndex].category = newCategory;

    // Обновляем отображение в списке
    ui->listWidget->item(selectedIndex)->setText(QString("[%1] %2").arg(newCategory, newTitle));

    // Добавляем категорию, если новой не было
    if (ui->categoryCombo->findText(newCategory) == -1)
        ui->categoryCombo->addItem(newCategory);

    tray->setMessages(messages);
    saveSettings();

    // Очистим поля и сбросим выбор
    ui->titleEdit->clear();
    ui->messageEdit->clear();
    selectedIndex = -1;

    QMessageBox::information(this, "Изменено", "Сообщение успешно обновлено.");
}
