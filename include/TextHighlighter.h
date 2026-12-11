#ifndef TEXTHIGHLIGHTER_H
#define TEXTHIGHLIGHTER_H

#include <QPlainTextEdit>
#include <QTextCursor>
#include <QTextBlock>
#include <QColor>

/**
 * @brief Provides text formatting operations for QPlainTextEdit.
 *
 * Supports underlining, wave underlining, background highlighting,
 * and text color modification.
 *
 * Example:
 * @code
 * QPlainTextEdit *edit = new QPlainTextEdit();
 * TextHighlighter highlighter(edit);
 *
 * // Add a red underline to the first line.
 * highlighter.setUnderline(0, 0, 5);
 *
 * // Add a wave underline.
 * highlighter.setWaveUnderline(1, 0, 8, Qt::blue);
 *
 * // Highlight the background.
 * highlighter.setHighlight(2, 0, 10, Qt::yellow);
 *
 * // Change the text color.
 * highlighter.setTextColor(3, 0, 6, Qt::red);
 * @endcode
 */
class TextHighlighter {
public:
    explicit TextHighlighter();

    /**
     * @brief Applies a solid underline to a text range.
     *
     * @param index Zero-based line index.
     * @param length Number of characters to format.
     * @param color Underline color. Defaults to Qt::red.
     */
    static void setUnderline(QPlainTextEdit *edit, int index, int length, const QColor &color = Qt::red);

    /**
     * @brief Applies a wave underline to a text range.
     *
     * @param index Zero-based line index.
     * @param length Number of characters to format.
     * @param color Underline color. Defaults to Qt::red.
     */
    static void setWaveUnderline(QPlainTextEdit *edit, int index, int length, const QColor &color = Qt::red);

    /**
     * @brief Applies background highlighting to a text range.
     *
     * @param index Zero-based line index.
     * @param length Number of characters to format.
     * @param color Background color. Defaults to Qt::yellow.
     */
    static void setHighlight(QPlainTextEdit *edit, int index, int length, const QColor &color = Qt::yellow);

    /**
     * @brief Changes the foreground color of a text range.
     *
     * @param index Zero-based line index.
     * @param length Number of characters to format.
     * @param color Text color. Defaults to Qt::red.
     */
    static void setTextColor(QPlainTextEdit *edit, int index, int length, const QColor &color = Qt::red);

private:
    /**
     * @brief Creates a text cursor for the specified text range.
     *
     * @param index Zero-based line index.
     * @param length Number of characters in the range.
     * @return QTextCursor positioned at the specified text range.
     */
    static QTextCursor getCursor(QPlainTextEdit *edit, int index, int length);
};

#endif // TEXTHIGHLIGHTER_H
