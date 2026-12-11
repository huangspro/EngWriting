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

QPair<int, int> Utils::findSentence(QTextBlock block, int position) {
    QString text = block.text();

    if (position < 0 || position >= text.length())
        return {-1, 0};

    int start = 0;
    int end = text.length();

    for (int i = position - 1; i >= 0; --i) {
        if (text[i] == '.' || text[i] == '!' || text[i] == '?' ||
            text[i] == QChar(0x3002) ||
            text[i] == QChar(0xFF01) ||
            text[i] == QChar(0xFF1F)) {
            start = i + 1;
            break;
        }
    }

    for (int i = position; i < text.length(); ++i) {
        if (text[i] == '.' || text[i] == '!' || text[i] == '?' ||
            text[i] == QChar(0x3002) ||
            text[i] == QChar(0xFF01) ||
            text[i] == QChar(0xFF1F)) {
            end = i + 1;
            break;
        }
    }

    while (start < end && text[start].isSpace())
        ++start;

    while (end > start && text[end - 1].isSpace())
        --end;

    return {start, end - start};
}
