#include "MainWindow.h"

#include "ui_MainWindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QTextCursor>
#include <QStatusBar>

#include "TextHighlighter.h"
#include "Utils.h"

MainWindow::MainWindow(QWidget *parent, LLMClient &llm) : QMainWindow(parent), ui(new Ui::MainWindow), llm(llm) {
    ui->setupUi(this);

    Utils::applyTheme();
    setupToolbar();

    ui->splitter->setSizes({800, 400});
    ui->splitter->setStretchFactor(0, 2);
    ui->splitter->setStretchFactor(1, 1);
    ui->plainTextEdit->viewport()->setMouseTracking(true);
    ui->plainTextEdit->viewport()->installEventFilter(this);
    connect(ui->plainTextEdit, &QPlainTextEdit::textChanged, this, &MainWindow::onTextChanged);
    statusBar()->showMessage("就绪");
}

MainWindow::~MainWindow() {
    delete ui;
}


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

// 添加消息
void MainWindow::addMessage(const QString &type, const QString &message) {
    Utils::addMessage(ui, type, message);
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
}

// 加载进度
void MainWindow::loadProgress() {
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

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    if (obj == getPlainTextEdit()->viewport()) {
        if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
            QTextCursor cursor = getPlainTextEdit()->cursorForPosition(mouseEvent->pos());
            int charIndex = cursor.position();
        }
    }

    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::onTextChanged() {
    QString text = ui->plainTextEdit->toPlainText();
    std::vector<Sentence> sen = Utils::getSentencesFromText(text);
    for (auto i = sentences.begin(); i != sentences.end();) {
        if (!(*i).inVector(sen)) i = sentences.erase(i);
        else i++;
    }
    for (auto i: sen)if (!i.inVector(sentences))sentences.push_back(i);
    for (auto i: sentences) i.getAnalysis(llm);
}
