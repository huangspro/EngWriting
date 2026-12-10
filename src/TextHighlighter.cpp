#include "TextHighlighter.h"

TextHighlighter::TextHighlighter(QPlainTextEdit *edit)
    : m_edit(edit) {
}

// 根据行号、列号获取文本范围
QTextCursor TextHighlighter::getCursor(int line, int column, int length) {
    QTextBlock block = m_edit->document()->findBlockByNumber(line - 1);

    if (!block.isValid())
        return QTextCursor();

    QTextCursor cursor(block);
    cursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, column - 1);
    cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, length);

    return cursor;
}

// 普通下划线
void TextHighlighter::setUnderline(int line, int column, int length,
                                   const QColor &color) {
    QTextCursor cursor = getCursor(line, column, length);

    QTextCharFormat format;
    format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
    format.setUnderlineColor(color);

    cursor.mergeCharFormat(format);
}

// 波浪线
void TextHighlighter::setWaveUnderline(int line, int column, int length,
                                       const QColor &color) {
    QTextCursor cursor = getCursor(line, column, length);

    QTextCharFormat format;
    format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
    format.setUnderlineColor(color);

    cursor.mergeCharFormat(format);
}

// 背景高亮
void TextHighlighter::setHighlight(int line, int column, int length,
                                   const QColor &color) {
    QTextCursor cursor = getCursor(line, column, length);

    QTextCharFormat format;
    format.setBackground(color);

    cursor.mergeCharFormat(format);
} // 字体颜色高亮
void TextHighlighter::setTextColor(int line, int column, int length,
                                   const QColor &color) {
    QTextCursor cursor = getCursor(line, column, length);

    if (cursor.isNull())
        return;

    QTextCharFormat format;
    format.setForeground(color);

    cursor.mergeCharFormat(format);
}
