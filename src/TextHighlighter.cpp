#include "TextHighlighter.h"

TextHighlighter::TextHighlighter() {
}

// 根据全文 index 获取文本范围
QTextCursor TextHighlighter::getCursor(QPlainTextEdit *edit, int index, int length) {
    if (!edit || index < 0 || length <= 0)
        return QTextCursor();

    QTextDocument *document = edit->document();

    int documentLength = document->characterCount() - 1;

    if (index >= documentLength)
        return QTextCursor();

    // 防止超出文本范围
    length = qMin(length, documentLength - index);

    QTextCursor cursor(document);
    cursor.setPosition(index);
    cursor.setPosition(index + length, QTextCursor::KeepAnchor);

    return cursor;
}

// 普通下划线
void TextHighlighter::setUnderline(QPlainTextEdit *edit, int index, int length, const QColor &color) {
    QTextCursor cursor = getCursor(edit, index, length);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
    format.setUnderlineColor(color);

    cursor.mergeCharFormat(format);
}

// 波浪线
void TextHighlighter::setWaveUnderline(QPlainTextEdit *edit, int index, int length, const QColor &color) {
    QTextCursor cursor = getCursor(edit, index, length);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
    format.setUnderlineColor(color);

    cursor.mergeCharFormat(format);
}

// 背景高亮
void TextHighlighter::setHighlight(QPlainTextEdit *edit, int index, int length, const QColor &color) {
    QTextCursor cursor = getCursor(edit, index, length);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setBackground(color);

    cursor.mergeCharFormat(format);
}

// 字体颜色高亮
void TextHighlighter::setTextColor(QPlainTextEdit *edit, int index, int length, const QColor &color) {
    QTextCursor cursor = getCursor(edit, index, length);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setForeground(color);

    cursor.mergeCharFormat(format);
}
