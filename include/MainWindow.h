#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QAction>
#include <QPlainTextEdit>

QT_BEGIN_NAMESPACE
namespace Ui {
    class MainWindow;
}

QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    ~MainWindow();

    // 获取文本编辑器指针
    QPlainTextEdit *getPlainTextEdit() const;

protected:
    void closeEvent(QCloseEvent *event) override;

    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    Ui::MainWindow *ui;

    QAction *saveAction;
    QAction *loadAction;
    QAction *clearAction;
    QAction *togglePanelAction;

    bool panelVisible = true;
    QString currentFile;

    void setupToolbar();

    void setupStyle();

    void saveProgress();

    void loadProgress();

    void addMessage(const QString &type,
                    const QString &message);

    void clearMessages();

    void toggleMessagePanel();
};

#endif // MAINWINDOW_H
