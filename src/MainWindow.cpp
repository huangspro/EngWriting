#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QCloseEvent>
#include <QTextCursor>
#include <QStatusBar>
#include <QFile>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow) {
    ui->setupUi(this);

    setupStyle();
    setupToolbar();

    ui->splitter->setSizes({800, 400});
    ui->splitter->setStretchFactor(0, 2);
    ui->splitter->setStretchFactor(1, 1);

    addMessage("SUCCESS", "工作空间初始化完成");

    statusBar()->showMessage("就绪");
}

MainWindow::~MainWindow() {
    delete ui;
}

// 工具栏

void MainWindow::setupToolbar() {
    QToolBar *toolbar = ui->mainToolBar;

    toolbar->setMovable(false);

    saveAction = toolbar->addAction("保存进度");
    loadAction = toolbar->addAction("加载进度");

    toolbar->addSeparator();

    clearAction = toolbar->addAction("清空消息");
    togglePanelAction = toolbar->addAction("折叠消息");

    connect(saveAction, &QAction::triggered,
            this, &MainWindow::saveProgress);

    connect(loadAction, &QAction::triggered,
            this, &MainWindow::loadProgress);

    connect(clearAction, &QAction::triggered,
            this, &MainWindow::clearMessages);

    connect(togglePanelAction, &QAction::triggered,
            this, &MainWindow::toggleMessagePanel);
}

QPlainTextEdit *MainWindow::getPlainTextEdit() const {
    return ui->plainTextEdit;
}

// 界面样式
void MainWindow::setupStyle() {
    setStyleSheet(R"(
        QMainWindow {
            background: #111827;
        }

        QToolBar {
            background: #1f2937;
            border: none;
            border-bottom: 1px solid #374151;
            spacing: 8px;
            padding: 8px;
        }

        QToolButton {
            color: #e5e7eb;
            background: transparent;
            border-radius: 6px;
            padding: 8px 12px;
        }

        QToolButton:hover {
            background: #374151;
            color: white;
        }

        QSplitter::handle {
            background: #374151;
            width: 5px;
        }

        QSplitter::handle:hover {
            background: #3b82f6;
        }

        QPlainTextEdit {
            background: #1f2937;
            color: #e5e7eb;
            border: 1px solid #374151;
            border-radius: 10px;
            padding: 12px;
            font-family: Consolas, monospace;
            font-size: 14px;
            selection-background-color: #2563eb;
        }

        QWidget#messagePanel {
            background: #1f2937;
            border: 1px solid #374151;
            border-radius: 10px;
        }

        QLabel#messageTitle {
            color: #f9fafb;
            font-size: 16px;
            font-weight: bold;
            padding: 8px;
        }

        QTextBrowser {
            background: #111827;
            color: #e5e7eb;
            border: none;
            border-radius: 6px;
            padding: 8px;
            font-size: 13px;
        }

        QStatusBar {
            background: #1f2937;
            color: #9ca3af;
            border-top: 1px solid #374151;
        }
    )");
}

// 添加消息
void MainWindow::addMessage(const QString &type,
                            const QString &message) {
    QString color = "#60a5fa";

    if (type == "SUCCESS")
        color = "#34d399";
    else if (type == "WARNING")
        color = "#fbbf24";
    else if (type == "ERROR")
        color = "#f87171";

    QString html = QString(
                "<div style='margin-bottom:10px;"
                "padding:10px;"
                "background:#1f2937;"
                "border-left:3px solid %1;"
                "border-radius:5px;'>"
                "<span style='color:%1;font-weight:bold;'>[%2]</span> "
                "<span style='color:#9ca3af;font-size:11px;'>%3</span><br>"
                "<span style='color:#e5e7eb;'>%4</span>"
                "</div>"
            ).arg(color)
            .arg(type.toHtmlEscaped())
            .arg(QDateTime::currentDateTime().toString("HH:mm:ss"))
            .arg(message.toHtmlEscaped());

    ui->messageBrowser->moveCursor(QTextCursor::End);
    ui->messageBrowser->insertHtml(html);
    ui->messageBrowser->moveCursor(QTextCursor::End);
}

// 清空消息
void MainWindow::clearMessages() {
    ui->messageBrowser->clear();
}

// 折叠 / 展开消息面板
void MainWindow::toggleMessagePanel() {
    panelVisible = !panelVisible;

    ui->messagePanel->setVisible(panelVisible);

    togglePanelAction->setText(
        panelVisible ? "折叠消息" : "展开消息"
    );
}

// 保存进度
void MainWindow::saveProgress() {
    QString path = QFileDialog::getSaveFileName(
        this,
        "保存工作进度",
        currentFile.isEmpty() ? "workspace.json" : currentFile,
        "JSON Files (*.json)"
    );

    if (path.isEmpty())
        return;

    QJsonObject root;

    root["text"] = ui->plainTextEdit->toPlainText();
    root["panelVisible"] = panelVisible;
    root["messages"] = ui->messageBrowser->toHtml();
    root["saveTime"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    QJsonArray sizes;
    for (int size: ui->splitter->sizes())
        sizes.append(size);

    root["splitterSizes"] = sizes;

    QFile file(path);

    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "错误", "无法保存文件");
        return;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();

    currentFile = path;

    statusBar()->showMessage("进度保存成功：" + path, 4000);
    addMessage("SUCCESS", "工作进度保存成功");
}

// 加载进度
void MainWindow::loadProgress() {
    QString path = QFileDialog::getOpenFileName(
        this,
        "加载工作进度",
        QString(),
        "JSON Files (*.json)"
    );

    if (path.isEmpty())
        return;

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "错误", "无法打开文件");
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject()) {
        QMessageBox::warning(this, "错误", "JSON 文件格式错误");
        return;
    }

    QJsonObject root = doc.object();

    ui->plainTextEdit->setPlainText(root["text"].toString());

    QJsonArray sizes = root["splitterSizes"].toArray();

    if (sizes.size() == 2) {
        ui->splitter->setSizes({
            sizes[0].toInt(),
            sizes[1].toInt()
        });
    }

    panelVisible = root["panelVisible"].toBool(true);
    ui->messagePanel->setVisible(panelVisible);

    togglePanelAction->setText(
        panelVisible ? "折叠消息" : "展开消息"
    );

    ui->messageBrowser->setHtml(root["messages"].toString());

    currentFile = path;

    statusBar()->showMessage("进度加载成功：" + path, 4000);
}

// 关闭窗口
void MainWindow::closeEvent(QCloseEvent *event) {
    auto result = QMessageBox::question(
        this,
        "退出程序",
        "是否保存当前工作进度？",
        QMessageBox::Yes |
        QMessageBox::No |
        QMessageBox::Cancel
    );

    if (result == QMessageBox::Cancel) {
        event->ignore();
        return;
    }

    if (result == QMessageBox::Yes) {
        saveProgress();
    }

    event->accept();
}
