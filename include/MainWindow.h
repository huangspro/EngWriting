#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QAction>
#include <QColor>
#include <QPlainTextEdit>
#include <QPoint>
#include <QThreadPool>
#include <QTimer>

#include <atomic>
#include <memory>
#include <set>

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

    // 输入停顿后触发，真正开始分析
    void onAnalysisTimeout();

    // 切换"学术检查"开关，已有结果需要重新分析
    void onAcademicToggled(bool checked);

    // 在浅色 / 深色主题之间切换
    void toggleTheme();

private:
    void refreshSentences();

    void startAnalysis();

    void applyAnalysis(const Sentence &analysis);

    void showAnalysis(const Sentence &analysis);

    // 根据鼠标位置找到鼠标所在的句子，未命中返回 nullptr
    const Sentence *sentenceAt(const QPoint &pos) const;

    // 鼠标悬停时在消息面板显示该句的完整分析结果
    void showSentenceAnalysis(const Sentence &analysis);

    // 输出单个维度的检查结果
    void showDimension(const QString &title, const json &result,
                       const char *countKey, const char *listKey, const char *fixKey);

    // 分析完成后按错误维度给句子标注颜色
    void highlightSentences();

    // 标注单个维度返回的错误片段
    void highlightErrors(QPlainTextEdit *edit, const QString &text, const json &result,
                         int startIndex, int endIndex, const QColor &color);

    // 清除所有标注
    void clearHighlights();

    // 输入停顿计时器，避免每敲一个键都发起请求
    QTimer *analysisTimer = nullptr;

    // 分析线程池：网络请求在后台线程执行，不阻塞窗口
    QThreadPool analysisPool;

    // 正在分析中的句子内容，防止同一句被重复提交
    std::set<std::string> analyzingSentences;

    // 窗口关闭时通知后台请求尽快退出
    std::shared_ptr<std::atomic_bool> abortFlag;

    // 鼠标当前悬停的句子内容，内容不变时不重复刷新消息面板
    std::string hoveredSentence;

    // 是否正在应用高亮：字符格式变化同样会触发 textChanged，需要防止递归
    bool applyingHighlight = false;

    // 编辑器里是否存在高亮，用于避免无意义的重复清除
    bool hasHighlight = false;

public:
    Ui::MainWindow *ui;
    std::vector<Sentence> sentences;
    LLMClient llm;

    QAction *saveAction;
    QAction *loadAction;
    QAction *clearAction;
    QAction *togglePanelAction;
    QAction *academicAction;
    QAction *themeAction;

    bool panelVisible = true;

    // 当前是否为深色主题
    bool darkTheme = true;

    // 是否启用"学术检查"维度
    bool academicCheckEnabled = false;
    QString currentFile;

    void setupToolbar();

    void saveProgress();

    void loadProgress();

    void addMessage(const QString &type, const QString &message);

    void clearMessages();

    void toggleMessagePanel();
};

#endif // MAINWINDOW_H
