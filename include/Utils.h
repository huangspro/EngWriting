#ifndef ENGWRITING_UTILS_H
#define ENGWRITING_UTILS_H
#include <QPair>
#include <QString>
#include <vector>

#include "Sentence.h"
#include "ui_MainWindow.h"

class Utils {
public:
    static std::vector<Sentence> getSentencesFromText(const QString &text);

    static QPair<int, int> findSentence(const QString &text, int index);

    static void applyTheme(bool darkTheme = true);

    static void addMessage(Ui::MainWindow *ui, const QString &type, const QString &message,
                           bool darkTheme = true);
};


#endif //ENGWRITING_UTILS_H
