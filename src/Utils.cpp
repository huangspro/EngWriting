#include "Utils.h"

#include <QApplication>
#include <QTextBlock>
#include <sstream>

#include "MainWindow.h"


std::vector<Sentence> Utils::getSentencesFromText(const QString &text)
{
    std::vector<Sentence> result;

    QStringList parts = text.split('.', Qt::SkipEmptyParts);

    for (QString part : parts) {
        // 去除首尾空格
        part = part.trimmed();

        if (part.isEmpty()) {
            continue;
        }

        // QString 转 std::string
        result.emplace_back((part + ".").toStdString());
    }

    return result;
}

QPair<int, int> Utils::findSentence(const QString &text, int index) {
    if (index < 0 || index >= text.length())
        return {-1, -1};
    auto isSentenceEnd = [](QChar ch) {
        return ch == '.' || ch == '!' || ch == '?' ||
               ch == QChar(0x3002) || // 。
               ch == QChar(0xFF01) || // ！
               ch == QChar(0xFF1F); // ？
    };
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

void Utils::applyTheme() {
    QApplication *app = qobject_cast<QApplication *>(
        QCoreApplication::instance()
    );

    if (!app) {
        qWarning() << "QApplication instance not found!";
        return;
    }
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
void Utils::addMessage(Ui::MainWindow *ui, const QString &type, const QString &message) {
    QString color = "#60a5fa";
    if (type == "SUCCESS") color = "#34d399";
    else if (type == "WARNING") color = "#fbbf24";
    else if (type == "ERROR") color = "#f87171";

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
            .arg(message.toHtmlEscaped());

    ui->messageBrowser->moveCursor(QTextCursor::End);
    ui->messageBrowser->insertHtml(html);
    ui->messageBrowser->moveCursor(QTextCursor::End);
}