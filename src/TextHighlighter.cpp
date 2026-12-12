#include "TextHighlighter.h"

TextHighlighter::TextHighlighter() {
}

// 根据全文 startIndex 和 endIndex 获取文本范围
QTextCursor TextHighlighter::getCursor(QPlainTextEdit *edit, int startIndex, int endIndex) {
    if (!edit || startIndex < 0 || endIndex <= startIndex)
        return QTextCursor();

    QTextDocument *document = edit->document();

    int documentLength = document->characterCount() - 1;

    if (startIndex >= documentLength)
        return QTextCursor();

    // 防止结束索引超出文本范围
    endIndex = qMin(endIndex, documentLength);

    QTextCursor cursor(document);
    cursor.setPosition(startIndex);
    cursor.setPosition(endIndex, QTextCursor::KeepAnchor);

    return cursor;
}

// 普通下划线
void TextHighlighter::setUnderline(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color) {
    QTextCursor cursor = getCursor(edit, startIndex, endIndex);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
    format.setUnderlineColor(color);

    cursor.mergeCharFormat(format);
}

// 波浪线
void TextHighlighter::setWaveUnderline(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color) {
    QTextCursor cursor = getCursor(edit, startIndex, endIndex);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
    format.setUnderlineColor(color);

    cursor.mergeCharFormat(format);
}

// 背景高亮
void TextHighlighter::setHighlight(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color) {
    QTextCursor cursor = getCursor(edit, startIndex, endIndex);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setBackground(color);

    cursor.mergeCharFormat(format);
}

// 字体颜色高亮
void TextHighlighter::setTextColor(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color) {
    QTextCursor cursor = getCursor(edit, startIndex, endIndex);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;
    format.setForeground(color);

    cursor.mergeCharFormat(format);
}

/**
 * @brief Clears highlighting and underline formatting from a text range.
 *
 * Removes underline styles, underline colors, background colors, and
 * foreground colors while preserving other character formatting.
 *
 * @param edit The target plain text editor.
 * @param startIndex The starting character index (inclusive).
 * @param endIndex The ending character index (exclusive).
 */
void TextHighlighter::clearFormatting(QPlainTextEdit *edit, int startIndex, int endIndex) {
    QTextCursor cursor = getCursor(edit, startIndex, endIndex);

    if (cursor.isNull() || !cursor.hasSelection())
        return;

    QTextCharFormat format;

    // clearProperty() 只是从格式对象里删掉属性，合并时不会影响目标文本，
    // 必须显式写回默认值才能真正清除已有格式
    format.setUnderlineStyle(QTextCharFormat::NoUnderline);
    format.setUnderlineColor(QColor());
    format.setBackground(QBrush(Qt::NoBrush));
    format.setForeground(QBrush(Qt::NoBrush));

    cursor.mergeCharFormat(format);
}
