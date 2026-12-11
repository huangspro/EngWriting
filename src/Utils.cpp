#include "Utils.h"

#include <QTextBlock>
#include <sstream>

std::vector<Sentence> Utils::getSentencesFromText(const std::string &text) {
    std::vector<Sentence> result;
    std::stringstream ss(text);
    std::string part;

    while (std::getline(ss, part, '.')) {
        // 去除首尾空格
        size_t start = part.find_first_not_of(" \t\n\r");
        if (start == std::string::npos) continue;

        size_t end = part.find_last_not_of(" \t\n\r");
        result.emplace_back(part.substr(start, end - start + 1) + ".");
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
