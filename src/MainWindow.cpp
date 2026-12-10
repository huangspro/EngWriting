#include "../include/MainWindow.h"

#include <QVBoxLayout>
#include <QWidget>
#include <QDateTime>

#include "TextHighlighter.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    // 创建中央窗口
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    // 创建纯文本控件
    plainTextEdit = new QPlainTextEdit(centralWidget);
    TextHighlighter highlighter(plainTextEdit);

    // 设置文本窗口属性
    plainTextEdit->setPlaceholderText("请输入文本...");
    plainTextEdit->setReadOnly(false); // 允许编辑
    plainTextEdit->setMaximumBlockCount(1000); // 最多保留1000行

    // 设置字体
    QFont font("Consolas", 12);
    plainTextEdit->setFont(font);
    plainTextEdit->setStyleSheet(
        "QPlainTextEdit {"
        "    background-color: gray;"
        "    color: black;"
        "    border: 1px solid #CCCCCC;"
        "}"
    );
    // 创建布局
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->addWidget(plainTextEdit);

    // 设置窗口大小
    resize(800, 600);
    setWindowTitle("QPlainTextEdit 文本窗口");

    // 添加初始文本
    plainTextEdit->appendPlainText("Qt QPlainTextEdit 初始化成功！");
    plainTextEdit->appendPlainText("欢迎使用文本窗口。");
    highlighter.setTextColor(2, 1, 4, Qt::yellow);
}

MainWindow::~MainWindow() {
}
