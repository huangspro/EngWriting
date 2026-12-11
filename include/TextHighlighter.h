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
 * text color modification, and clearing formatting.
 *
 * All text ranges use [startIndex, endIndex):
 * startIndex is inclusive, endIndex is exclusive.
 *
 * Example:
 * @code
 * QPlainTextEdit *edit = new QPlainTextEdit();
 *
 * // Add a red underline to characters [0, 5).
 * TextHighlighter::setUnderline(edit, 0, 5);
 *
 * // Add a blue wave underline.
 * TextHighlighter::setWaveUnderline(edit, 1, 8, Qt::blue);
 *
 * // Highlight the background.
 * TextHighlighter::setHighlight(edit, 2, 10, Qt::yellow);
 *
 * // Change the text color.
 * TextHighlighter::setTextColor(edit, 3, 6, Qt::red);
 *
 * // Clear formatting.
 * TextHighlighter::clearFormatting(edit, 0, 10);
 * @endcode
 */
class TextHighlighter {
public:
    explicit TextHighlighter();

    /**
     * @brief Applies a solid underline to a text range.
     *
     * @param edit Target plain text editor.
     * @param startIndex Starting character index (inclusive).
     * @param endIndex Ending character index (exclusive).
     * @param color Underline color. Defaults to Qt::red.
     */
    static void setUnderline(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color = Qt::red);

    /**
     * @brief Applies a wave underline to a text range.
     *
     * @param edit Target plain text editor.
     * @param startIndex Starting character index (inclusive).
     * @param endIndex Ending character index (exclusive).
     * @param color Underline color. Defaults to Qt::red.
     */
    static void setWaveUnderline(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color = Qt::red);

    /**
     * @brief Applies background highlighting to a text range.
     *
     * @param edit Target plain text editor.
     * @param startIndex Starting character index (inclusive).
     * @param endIndex Ending character index (exclusive).
     * @param color Background color. Defaults to Qt::yellow.
     */
    static void setHighlight(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color = Qt::yellow);

    /**
     * @brief Changes the foreground color of a text range.
     *
     * @param edit Target plain text editor.
     * @param startIndex Starting character index (inclusive).
     * @param endIndex Ending character index (exclusive).
     * @param color Text color. Defaults to Qt::red.
     */
    static void setTextColor(QPlainTextEdit *edit, int startIndex, int endIndex, const QColor &color = Qt::red);

    /**
     * @brief Clears highlighting and underline formatting from a text range.
     *
     * Removes underline styles, underline colors, background colors,
     * and foreground colors while preserving other character formatting.
     *
     * @param edit Target plain text editor.
     * @param startIndex Starting character index (inclusive).
     * @param endIndex Ending character index (exclusive).
     */
    static void clearFormatting(QPlainTextEdit *edit, int startIndex, int endIndex);

private:
    /**
     * @brief Creates a QTextCursor for the specified text range.
     *
     * @param edit Target plain text editor.
     * @param startIndex Starting character index (inclusive).
     * @param endIndex Ending character index (exclusive).
     * @return QTextCursor positioned at the specified text range.
     */
    static QTextCursor getCursor(QPlainTextEdit *edit, int startIndex, int endIndex);
};

#endif // TEXTHIGHLIGHTER_H
