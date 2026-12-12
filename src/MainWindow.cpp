#include "MainWindow.h"

#include "ui_MainWindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QMouseEvent>
#include <QTextCursor>
#include <QStatusBar>
#include <QMetaObject>
#include <QPointer>

#include <unordered_map>

#include "TextHighlighter.h"
#include "Utils.h"

// 输入停顿多久后才开始分析（毫秒）
static const int ANALYSIS_DELAY_MS = 600;

// 不同错误维度使用不同颜色，深色背景下可辨
static const QColor GRAMMAR_COLOR("#ef4444"); // 语法（红色）
static const QColor LOGIC_COLOR("#f97316"); // 逻辑（橙色）

// 读取单个维度的错误数量，返回 -1 表示该维度没有结果
static int errorCount(const json &result, const char *key) {
    if (!result.contains(key) || !result[key].is_number_integer())
        return -1;

    return result[key].get<int>();
}

// 提取第一个错误的修改建议，便于快速定位问题
static QString firstCorrection(const json &result) {
    if (!result.contains("errors") || !result["errors"].is_array())
        return QString();

    for (const json &error: result["errors"]) {
        if (!error.is_object() || !error.contains("correction"))
            continue;

        if (error["correction"].is_string())
            return QString::fromStdString(error["correction"].get<std::string>());
    }

    return QString();
}

// 读取 JSON 字段的字符串值，字段缺失或类型不符时返回空
static QString jsonString(const json &item, const char *key) {
    if (!item.is_object() || !item.contains(key) || !item[key].is_string())
        return QString();

    return QString::fromStdString(item[key].get<std::string>());
}

MainWindow::MainWindow(QWidget *parent, LLMClient &llm) : QMainWindow(parent), ui(new Ui::MainWindow), llm(llm) {
    ui->setupUi(this);

    Utils::applyTheme(darkTheme);
    setupToolbar();

    // 句内六个维度已经并行，句间逐个分析即可，避免给本地模型造成过大压力
    analysisPool.setMaxThreadCount(1);

    abortFlag = std::make_shared<std::atomic_bool>(false);
    this->llm.setCancelFlag(abortFlag);

    analysisTimer = new QTimer(this);
    analysisTimer->setSingleShot(true);
    analysisTimer->setInterval(ANALYSIS_DELAY_MS);
    connect(analysisTimer, &QTimer::timeout, this, &MainWindow::onAnalysisTimeout);

    ui->splitter->setSizes({800, 400});
    ui->splitter->setStretchFactor(0, 2);
    ui->splitter->setStretchFactor(1, 1);
    ui->plainTextEdit->viewport()->setMouseTracking(true);
    ui->plainTextEdit->viewport()->installEventFilter(this);
    connect(ui->plainTextEdit, &QPlainTextEdit::textChanged, this, &MainWindow::onTextChanged);
    statusBar()->showMessage("就绪");
}

MainWindow::~MainWindow() {
    // 通知在途请求退出并回收线程，避免后台线程访问已销毁的窗口
    abortFlag->store(true);
    analysisPool.clear();
    analysisPool.waitForDone();

    delete ui;
}


void MainWindow::setupToolbar() {
    QToolBar *toolbar = ui->mainToolBar;

    toolbar->setMovable(false);

    saveAction = toolbar->addAction("保存进度");
    loadAction = toolbar->addAction("加载进度");

    toolbar->addSeparator();

    clearAction = toolbar->addAction("清空消息");
    togglePanelAction = toolbar->addAction("折叠消息");

    // 学术检查开销较大且默认关闭，需要时再打开
    academicAction = toolbar->addAction("学术检查");
    academicAction->setCheckable(true);
    academicAction->setChecked(academicCheckEnabled);

    toolbar->addSeparator();

    themeAction = toolbar->addAction("浅色主题");

    connect(saveAction, &QAction::triggered,
            this, &MainWindow::saveProgress);

    connect(loadAction, &QAction::triggered,
            this, &MainWindow::loadProgress);

    connect(clearAction, &QAction::triggered,
            this, &MainWindow::clearMessages);

    connect(togglePanelAction, &QAction::triggered,
            this, &MainWindow::toggleMessagePanel);

    connect(academicAction, &QAction::toggled,
            this, &MainWindow::onAcademicToggled);

    connect(themeAction, &QAction::triggered,
            this, &MainWindow::toggleTheme);
}

QPlainTextEdit *MainWindow::getPlainTextEdit() const {
    return ui->plainTextEdit;
}

void MainWindow::toggleTheme() {
    darkTheme = !darkTheme;

    Utils::applyTheme(darkTheme);

    // 按钮文字表示点击后会切换到的主题
    themeAction->setText(darkTheme ? "浅色主题" : "深色主题");

    statusBar()->showMessage(
        darkTheme ? "已切换到深色主题" : "已切换到浅色主题", 2000
    );
}

// 添加消息
void MainWindow::addMessage(const QString &type, const QString &message) {
    Utils::addMessage(ui, type, message, darkTheme);
}

// 清空消息
void MainWindow::clearMessages() {
    ui->messageBrowser->clear();
}

// 折叠 / 展开消息面板
void MainWindow::toggleMessagePanel() {
    panelVisible = !panelVisible;
    ui->messagePanel->setVisible(panelVisible);
    togglePanelAction->setText(
        panelVisible ? "折叠消息" : "展开消息"
    );
}

// 保存进度
void MainWindow::saveProgress() {
}

// 加载进度
void MainWindow::loadProgress() {
}

// 关闭窗口
void MainWindow::closeEvent(QCloseEvent *event) {
    auto result = QMessageBox::question(
        this,
        "退出程序",
        "是否保存当前工作进度？",
        QMessageBox::Yes |
        QMessageBox::No |
        QMessageBox::Cancel
    );

    if (result == QMessageBox::Cancel) {
        event->ignore();
        return;
    }

    if (result == QMessageBox::Yes) {
        saveProgress();
    }

    event->accept();
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    if (obj == getPlainTextEdit()->viewport()) {
        if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);

            // 鼠标指向某个句子时，清空消息面板并显示该句的分析结果
            const Sentence *sentence = sentenceAt(mouseEvent->pos());

            if (sentence != nullptr && sentence->content != hoveredSentence) {
                hoveredSentence = sentence->content;

                clearMessages();
                showSentenceAnalysis(*sentence);
            } else if (sentence == nullptr) {
                // 移出句子后复位，再次悬停同一句时可以重新显示
                hoveredSentence.clear();
            }
        } else if (event->type() == QEvent::Leave) {
            hoveredSentence.clear();
        }
    }

    return QMainWindow::eventFilter(obj, event);
}

/**
 * 根据鼠标位置找到光标所在的句子。
 *
 * 先由光标位置求出所在句子的文本范围，再到已拆分的句子中匹配；
 * 相邻句末标点（如 "?!"）可能让范围被切断，因此用前缀匹配兜底。
 */
const Sentence *MainWindow::sentenceAt(const QPoint &pos) const {
    QPlainTextEdit *edit = getPlainTextEdit();
    QString text = edit->toPlainText();

    int index = edit->cursorForPosition(pos).position();
    QPair<int, int> range = Utils::findSentence(text, index);

    if (range.first < 0 || range.second <= range.first)
        return nullptr;

    QString slice = text.mid(range.first, range.second - range.first).trimmed();

    if (slice.isEmpty())
        return nullptr;

    for (const Sentence &sentence: sentences) {
        QString content = QString::fromStdString(sentence.content);

        if (content == slice || content.startsWith(slice))
            return &sentence;
    }

    return nullptr;
}

/**
 * 显示单个句子的完整分析结果。
 *
 * 消息面板会先被清空，再逐维度列出问题，便于对照原文查看。
 */
void MainWindow::showSentenceAnalysis(const Sentence &analysis) {
    addMessage("SUCCESS", QString::fromStdString(analysis.content));

    if (!analysis.analyzed) {
        addMessage("WARNING", "该句子尚未完成分析");
        return;
    }

    showDimension("语法", analysis.grammarErrors,
                  "error_number", "errors", "correction");
    showDimension("逻辑", analysis.logicErrors,
                  "error_number", "errors", "suggestion");
    showDimension("搭配", analysis.collocationErrors,
                  "error_number", "errors", "correction");
    showDimension("学术表达", analysis.academicExpressionErrors,
                  "error_number", "errors", "suggestion");
    showDimension("文体风格", analysis.writingStyleErrors,
                  "error_number", "errors", "suggestion");
    showDimension("句子优化", analysis.improvementSuggestions,
                  "suggestion_number", "suggestions", "improved");
}

void MainWindow::showDimension(const QString &title, const json &result,
                               const char *countKey, const char *listKey,
                               const char *fixKey) {
    if (!result.contains(listKey) || !result[listKey].is_array())
        return;

    int count = errorCount(result, countKey);

    if (count <= 0) {
        return;
    }

    addMessage("WARNING", QString("%1：%2 处").arg(title).arg(count));

    for (const json &item: result[listKey]) {
        if (!item.is_object())
            continue;

        QString original = jsonString(item, "original");
        QString fix = jsonString(item, fixKey);
        QString reason = jsonString(item, "reason");

        // 逻辑、文体等维度用 problem / suggestion 描述问题
        if (reason.isEmpty()) reason = jsonString(item, "problem");
        if (reason.isEmpty()) reason = jsonString(item, "suggestion");

        QString message = QString("%1 → %2").arg(original, fix);

        if (!reason.isEmpty())
            message += QString(" ｜ %1").arg(reason);

        addMessage("ERROR", message);
    }
}

/**
 * 文本变化时只做两件轻量的事：
 * 1. 重新拆分句子，并复用未变化句子的已有分析结果；
 * 2. 重置停顿计时器。
 *
 * 真正耗时的 LLM 请求交给 onAnalysisTimeout()，不会阻塞窗口。
 */
void MainWindow::onTextChanged() {
    // 字符格式的变化同样会触发 textChanged，这里必须避免递归
    if (applyingHighlight)
        return;

    // 文本一旦变化，原有标注的位置就失效了，先清除再等分析结果重新标注
    clearHighlights();

    refreshSentences();

    // 重新计时：用户仍在输入时不会发起请求
    analysisTimer->start();
}

void MainWindow::onAnalysisTimeout() {
    startAnalysis();
}

/**
 * 切换学术检查维度。
 *
 * 该维度参与与否会改变分析结果，因此已有结果全部作废，
 * 交给停顿计时器统一重新分析（请求本身有全局节流，不会瞬间爆发）。
 */
void MainWindow::onAcademicToggled(bool checked) {
    academicCheckEnabled = checked;

    for (Sentence &sentence: sentences) {
        sentence.analyzed = false;
    }

    clearHighlights();

    statusBar()->showMessage(
        academicCheckEnabled ? "学术检查：已开启" : "学术检查：已关闭"
    );

    if (!sentences.empty()) {
        analysisTimer->start();
    }
}

void MainWindow::refreshSentences() {
    QString text = ui->plainTextEdit->toPlainText();
    std::vector<Sentence> current = Utils::getSentencesFromText(text);

    // 建立内容到旧结果的索引，句子顺序变化也不会丢失缓存
    std::unordered_map<std::string, const Sentence *> cache;
    for (const Sentence &cached: sentences) {
        cache.emplace(cached.content, &cached);
    }

    for (Sentence &sentence: current) {
        auto it = cache.find(sentence.content);

        if (it != cache.end()) {
            sentence = *it->second;
        }
    }

    sentences = std::move(current);
}

/**
 * 找出还没分析过的句子，交给线程池处理。
 *
 * 已分析、正在分析的句子都会跳过，因此用户反复编辑同一段文字
 * 也只会产生一次请求。
 */
void MainWindow::startAnalysis() {
    int queued = 0;

    for (const Sentence &sentence: sentences) {
        if (sentence.analyzed)
            continue;

        if (analyzingSentences.count(sentence.content))
            continue;

        analyzingSentences.insert(sentence.content);
        ++queued;

        // 以内容副本作为任务输入，结果回传前不需要持有任何界面对象
        Sentence task(sentence.content);

        QPointer<MainWindow> self(this);
        bool checkAcademic = academicCheckEnabled;

        analysisPool.start(QRunnable::create([this, task, checkAcademic, self]() mutable {
            task.getAnalysis(llm, checkAcademic);

            MainWindow *window = self.data();

            if (!window)
                return;

            // 结果必须回到 GUI 线程再写入 sentences
            QMetaObject::invokeMethod(window, [window, task]() {
                window->applyAnalysis(task);
            }, Qt::QueuedConnection);
        }));
    }

    if (!analyzingSentences.empty()) {
        statusBar()->showMessage(
            QString("正在分析 %1 个句子...").arg(analyzingSentences.size())
        );
    } else if (queued == 0 && !sentences.empty()) {
        statusBar()->showMessage("就绪");
    }
}

/**
 * 在 GUI 线程应用分析结果。
 *
 * 如果句子在分析期间被修改或删除，内容匹配不上，结果会被直接丢弃。
 */
void MainWindow::applyAnalysis(const Sentence &analysis) {
    analyzingSentences.erase(analysis.content);

    for (Sentence &sentence: sentences) {
        if (sentence.content != analysis.content)
            continue;

        sentence = analysis;
        showAnalysis(sentence);
        break;
    }

    // 分析结果就绪后按错误维度重新标注整篇文本
    highlightSentences();

    if (analyzingSentences.empty()) {
        statusBar()->showMessage("分析完成");
    }
}

void MainWindow::showAnalysis(const Sentence &analysis) {
    if (!analysis.analyzed) {
        addMessage(
            "ERROR",
            QString("分析失败：%1").arg(QString::fromStdString(analysis.content))
        );
        return;
    }

    const int grammar = errorCount(analysis.grammarErrors, "error_number");
    const int logic = errorCount(analysis.logicErrors, "error_number");
    const int collocation = errorCount(analysis.collocationErrors, "error_number");
    const int academic = errorCount(analysis.academicExpressionErrors, "error_number");
    const int style = errorCount(analysis.writingStyleErrors, "error_number");
    const int improvement = errorCount(analysis.improvementSuggestions, "suggestion_number");

    bool hasError = grammar > 0 || logic > 0 || collocation > 0 ||
                    academic > 0 || style > 0;

    // 未开启学术检查时该维度的结果是空的，显示为 "-" 而不是 -1
    QString academicText = academic >= 0 ? QString::number(academic) : "-";

    QString message = QString("%1 ｜ 语法 %2 ｜ 逻辑 %3 ｜ 搭配 %4 ｜ 学术 %5 ｜ 文体 %6 ｜ 改进 %7")
            .arg(QString::fromStdString(analysis.content))
            .arg(grammar)
            .arg(logic)
            .arg(collocation)
            .arg(academicText)
            .arg(style)
            .arg(improvement);

    QString correction = firstCorrection(analysis.grammarErrors);

    if (!correction.isEmpty()) {
        message += QString(" ｜ 建议：%1").arg(correction);
    }

    addMessage(hasError ? "WARNING" : "SUCCESS", message);
}

/**
 * 分析完成后给句子标注颜色。
 *
 * 只标注两类致命问题：语法错误用红色波浪线，逻辑错误用橙色波浪线，
 * 其他维度只写进消息面板，避免整篇文本被标得花花绿绿。
 * 同一片段同时命中两者时红色优先，因此先画橙色、后画红色。
 */
void MainWindow::highlightSentences() {
    QPlainTextEdit *edit = getPlainTextEdit();
    QString text = edit->toPlainText();

    applyingHighlight = true;

    // 先清掉旧标注，避免编辑后残留的错位高亮
    TextHighlighter::clearFormatting(edit, 0, text.length());
    hasHighlight = false;

    // 句子按顺序排列，用移动的偏移量定位，重复句子也不会标错位置
    int offset = 0;

    for (const Sentence &sentence: sentences) {
        QString content = QString::fromStdString(sentence.content);
        int index = text.indexOf(content, offset);

        if (index < 0)
            continue;

        int startIndex = index;
        int endIndex = index + content.length();
        offset = endIndex;

        if (!sentence.analyzed)
            continue;

        highlightErrors(edit, text, sentence.logicErrors,
                        startIndex, endIndex, LOGIC_COLOR);
        highlightErrors(edit, text, sentence.grammarErrors,
                        startIndex, endIndex, GRAMMAR_COLOR);
    }

    applyingHighlight = false;
}

// 在句子范围内定位错误片段并加波浪线
void MainWindow::highlightErrors(QPlainTextEdit *edit, const QString &text, const json &result,
                                 int startIndex, int endIndex, const QColor &color) {
    if (!result.contains("errors") || !result["errors"].is_array())
        return;

    for (const json &item: result["errors"]) {
        if (!item.is_object())
            continue;

        QString original = jsonString(item, "original");

        if (original.isEmpty())
            continue;

        int index = text.indexOf(original, startIndex);

        // 片段可能被模型改写或跨句，越界时直接跳过，避免标到别的句子上
        if (index < 0 || index + original.length() > endIndex)
            continue;

        TextHighlighter::setWaveUnderline(edit, index, index + original.length(), color);
        hasHighlight = true;
    }
}

void MainWindow::clearHighlights() {
    if (!hasHighlight)
        return;

    QPlainTextEdit *edit = getPlainTextEdit();
    int length = edit->toPlainText().length();

    if (length <= 0) {
        hasHighlight = false;
        return;
    }

    applyingHighlight = true;
    TextHighlighter::clearFormatting(edit, 0, length);
    applyingHighlight = false;

    hasHighlight = false;
}
