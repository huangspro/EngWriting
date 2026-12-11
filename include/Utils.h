#ifndef ENGWRITING_UTILS_H
#define ENGWRITING_UTILS_H
#include <qcontainerfwd.h>
#include <vector>

#include "Sentence.h"


class QTextBlock;

class Utils {
public:
    static std::vector<Sentence> getSentencesFromText(const std::string &text);

    static QPair<int, int> findSentence(const QString &text, int index);
};


#endif //ENGWRITING_UTILS_H
