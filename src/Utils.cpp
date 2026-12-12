#include "Utils.h"

#include <QApplication>
#include <QTextBlock>
#include <QTime>

#include "MainWindow.h"

// 判断是否为句末标点
static bool isSentenceEnd(QChar ch) {
    return ch == '.' || ch == '!' || ch == '?' ||
           ch == QChar(0x3002) || // 。
           ch == QChar(0xFF01) || // ！
           ch == QChar(0xFF1F); // ？
}

std::vector<Sentence> Utils::getSentencesFromText(const QString &text)
{
    std::vector<Sentence> result;

    const int length = text.length();
    int start = 0;

    for (int i = 0; i < length; ++i) {
        if (!isSentenceEnd(text[i])) {
            continue;
        }

        // 连续出现的句末标点（如 "?!"）归入同一句
        int end = i + 1;
        while (end < length && isSentenceEnd(text[end])) {
            ++end;
        }

        QString part = text.mid(start, end - start).trimmed();
        start = end;
        i = end - 1;

        if (part.isEmpty()) {
            continue;
        }

        // 过滤只有标点、没有实际内容的片段
        bool hasContent = false;
        for (QChar ch : part) {
            if (ch.isLetterOrNumber()) {
                hasContent = true;
                break;
            }
        }
        if (!hasContent) {
            continue;
        }

        // QString 转 std::string
        result.emplace_back(part.toStdString());
    }

    // 末尾未以标点结束的片段仍在输入中，不参与分析；
    // 否则每敲一个字都会生成一个"新句子"，导致重复请求 LLM
    return result;
}

QPair<int, int> Utils::findSentence(const QString &text, int index) {
    if (index < 0 || index >= text.length())
        return {-1, -1};
    int start = 0;
    int end = text.length();
    // 向前查找句子起始位置
    for (int i = index - 1; i >= 0; --i) {
        if (isSentenceEnd(text[i])) {
            start = i + 1;
            break;
        }
    }
    // 向后查找句子结束位置
    for (int i = index; i < text.length(); ++i) {
        if (isSentenceEnd(text[i])) {
            end = i + 1;
            break;
        }
    }
    // 去除句子开头的空白
    while (start < end && text[start].isSpace()) ++start;
    // 去除句子末尾的空白
    while (end > start && text[end - 1].isSpace()) --end;
    return {start, end};
}

void Utils::applyTheme(bool darkTheme) {
    QApplication *app = qobject_cast<QApplication *>(
        QCoreApplication::instance()
    );

    if (!app) {
        qWarning() << "QApplication instance not found!";
        return;
    }

    // 深色主题保持原有配色，浅色主题使用同一套结构，只替换颜色
    if (darkTheme) {
        app->setStyleSheet(R"(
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

        QToolButton:checked {
            background: #2563eb;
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
        return;
    }

    app->setStyleSheet(R"(
        QMainWindow {
            background: #f9fafb;
        }

        QToolBar {
            background: #ffffff;
            border: none;
            border-bottom: 1px solid #e5e7eb;
            spacing: 8px;
            padding: 8px;
        }

        QToolButton {
            color: #374151;
            background: transparent;
            border-radius: 6px;
            padding: 8px 12px;
        }

        QToolButton:hover {
            background: #e5e7eb;
            color: #111827;
        }

        QToolButton:checked {
            background: #2563eb;
            color: white;
        }

        QSplitter::handle {
            background: #e5e7eb;
            width: 5px;
        }

        QSplitter::handle:hover {
            background: #3b82f6;
        }

        QPlainTextEdit {
            background: #ffffff;
            color: #111827;
            border: 1px solid #d1d5db;
            border-radius: 10px;
            padding: 12px;
            font-family: Consolas, monospace;
            font-size: 14px;
            selection-background-color: #bfdbfe;
        }

        QWidget#messagePanel {
            background: #ffffff;
            border: 1px solid #e5e7eb;
            border-radius: 10px;
        }

        QLabel#messageTitle {
            color: #111827;
            font-size: 16px;
            font-weight: bold;
            padding: 8px;
        }

        QTextBrowser {
            background: #f9fafb;
            color: #111827;
            border: none;
            border-radius: 6px;
            padding: 8px;
            font-size: 13px;
        }

        QStatusBar {
            background: #ffffff;
            color: #6b7280;
            border-top: 1px solid #e5e7eb;
        }
    )");
}

// 添加消息
void Utils::addMessage(Ui::MainWindow *ui, const QString &type, const QString &message,
                       bool darkTheme) {
    QString color = "#60a5fa";
    if (type == "SUCCESS") color = "#34d399";
    else if (type == "WARNING") color = "#fbbf24";
    else if (type == "ERROR") color = "#f87171";

    // 消息卡片的底色和文字颜色随主题变化
    QString background = darkTheme ? "#1f2937" : "#f3f4f6";
    QString textColor = darkTheme ? "#e5e7eb" : "#111827";
    QString timeColor = darkTheme ? "#9ca3af" : "#6b7280";

    // 四个占位符必须全部填充，否则 %4 会原样显示在消息里
    QString time = QTime::currentTime().toString("HH:mm:ss");

    QString html = QString(
                "<div style='margin-bottom:10px;"
                "padding:10px;"
                "background:%5;"
                "border-left:3px solid %1;"
                "border-radius:5px;'>"
                "<span style='color:%1;font-weight:bold;'>[%2]</span> "
                "<span style='color:%6;font-size:11px;'>%3</span><br>"
                "<span style='color:%4;'>%7</span>"
                "</div>"
            ).arg(color)
            .arg(type.toHtmlEscaped())
            .arg(time)
            .arg(textColor)
            .arg(background)
            .arg(timeColor)
            .arg(message.toHtmlEscaped());

    ui->messageBrowser->moveCursor(QTextCursor::End);
    ui->messageBrowser->insertHtml(html);
    ui->messageBrowser->moveCursor(QTextCursor::End);
}
