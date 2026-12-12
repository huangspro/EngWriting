#ifndef ENGWRITING_UTILS_H
#define ENGWRITING_UTILS_H
#include <qcontainerfwd.h>
#include <vector>

#include "MainWindow.h"
#include "Sentence.h"
#include "ui_MainWindow.h"

class QTextBlock;

class Utils {
public:
    static std::vector<Sentence> getSentencesFromText(const QString &text);

    static QPair<int, int> findSentence(const QString &text, int index);

    static void applyTheme();

    static void addMessage(Ui::MainWindow *ui, const QString &type, const QString &message);

    void clearMessages();

    void toggleMessagePanel();
};


#endif //ENGWRITING_UTILS_H
