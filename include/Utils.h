#ifndef ENGWRITING_UTILS_H
#define ENGWRITING_UTILS_H
#include <qcontainerfwd.h>
#include <vector>

#include "Sentence.h"


class QTextBlock;

class Utils {
public:
    static std::vector<Sentence> getSentencesFromText(const std::string &text);

    QPair<int, int> findSentence(QTextBlock block, int position);
};


#endif //ENGWRITING_UTILS_H
