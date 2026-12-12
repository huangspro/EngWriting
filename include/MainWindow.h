#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QAction>
#include <QPlainTextEdit>

#include "Sentence.h"

QT_BEGIN_NAMESPACE
namespace Ui {
    class MainWindow;
}

QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:

    MainWindow(QWidget *parent, LLMClient &llm);

    ~MainWindow() override;

    QPlainTextEdit *getPlainTextEdit() const;

protected:
    void closeEvent(QCloseEvent *event) override;

    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onTextChanged();

public:
    Ui::MainWindow *ui;
    std::vector<Sentence> sentences;
    LLMClient llm;

    QAction *saveAction;
    QAction *loadAction;
    QAction *clearAction;
    QAction *togglePanelAction;

    bool panelVisible = true;
    QString currentFile;

    void setupToolbar();

    void saveProgress();

    void loadProgress();

    void addMessage(const QString &type, const QString &message);

    void clearMessages();

    void toggleMessagePanel();
};

#endif // MAINWINDOW_H
