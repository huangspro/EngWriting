
#ifndef ENGWRITING_SENTENCE_H
#define ENGWRITING_SENTENCE_H

#include <future>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <LLMClient.h>

using json = nlohmann::json;

// Represents an English sentence and its writing analysis results.
class Sentence {
public:
    // The original sentence content.
    std::string content;

    /*
     * 1. Grammar Error JSON Structure:
     * {
     *     "error_number": int,    // 语法错误数量
     *     "errors": [
     *         {
     *             "original": string,   // 原文中的错误片段
     *             "correction": string, // 正确的修改表达
     *             "reason": string      // 语法错误原因
     *         }
     *     ]
     * }
     */
    json grammarErrors = json::object();

    /*
     * 2. Logic Error JSON Structure:
     * {
     *     "error_number": int,    // 逻辑错误数量
     *     "errors": [
     *         {
     *             "original": string,  // 存在逻辑问题的原文片段
     *             "problem": string,   // 具体的逻辑问题
     *             "suggestion": string // 逻辑修正建议
     *         }
     *     ]
     * }
     */
    json logicErrors = json::object();

    /*
     * 3. Collocation Error JSON Structure:
     * {
     *     "error_number": int,    // 词汇搭配错误数量
     *     "errors": [
     *         {
     *             "original": string,   // 原文中的错误搭配
     *             "correction": string, // 推荐的正确搭配
     *             "reason": string      // 搭配不当的原因
     *         }
     *     ]
     * }
     */
    json collocationErrors = json::object();

    /*
     * 4. Academic Expression JSON Structure:
     * {
     *     "error_number": int,    // 不规范表达数量
     *     "errors": [
     *         {
     *             "original": string,   // 原文中的表达
     *             "suggestion": string, // 更正式、规范的表达
     *             "reason": string      // 表达不够正式或严谨的原因
     *         }
     *     ]
     * }
     */
    json academicExpressionErrors = json::object();

    /*
     * 5. Writing Style Error JSON Structure:
     * {
     *     "error_number": int,    // 文体或风格问题数量
     *     "errors": [
     *         {
     *             "original": string,   // 原文中的相关表达
     *             "problem": string,    // 具体的文体或风格问题
     *             "suggestion": string  // 修改建议
     *         }
     *     ]
     * }
     */
    json writingStyleErrors = json::object();

    /*
     * 6. Sentence Improvement JSON Structure:
     * {
     *     "suggestion_number": int, // 改进建议数量
     *     "suggestions": [
     *         {
     *             "original": string, // 原句
     *             "improved": string, // 改进后的句子
     *             "reason": string    // 改进理由
     *         }
     *     ]
     * }
     */
    json improvementSuggestions = json::object();

    /*
     * 是否已经完成分析。
     *
     * 句子内容不变时直接复用缓存结果，避免重复请求 LLM；
     * 内容一旦变化就会生成新的 Sentence 对象并重新分析。
     */
    bool analyzed = false;

    // Creates an empty sentence.
    Sentence() = default;

    // Creates a sentence with the given content.
    explicit Sentence(const std::string& content)
        : content(content) {
    }

    // Sets the sentence content.
    void setContent(const std::string& content) {
        this->content = content;
    }

    // Returns the sentence content.
    const std::string& getContent() const {
        return content;
    }

    /**
     * Analyzes the sentence across all six writing dimensions.
     *
     * The six dimensions are independent tasks, so the requests are
     * dispatched in parallel instead of one after another; the whole
     * analysis costs roughly the slowest single request.
     *
     * The analysis results are stored in the corresponding JSON members.
     * Failed requests are logged and leave an empty JSON object behind.
     * This function performs blocking network I/O and must therefore be
     * called from a worker thread, never from the GUI thread.
     *
     * @param llm Client used to send the requests.
     * @param checkAcademic Whether the academic expression dimension is
     *                      analyzed. When disabled the request is skipped
     *                      entirely to save quota.
     */
    void getAnalysis(LLMClient& llm, bool checkAcademic = true);

    /**
     * Runs sentence analysis asynchronously.
     *
     * Returns a future that can be used to wait for completion
     * and retrieve any exceptions thrown by the analysis task.
     *
     * The caller must keep both the sentence and the client alive
     * until the returned future is ready.
     */
    std::future<void> getAnalysisAsync(LLMClient& llm, bool checkAcademic = true);

    /**
     * Parses an LLM response into a JSON object.
     *
     * Models occasionally wrap the answer in a Markdown code block or add
     * a short explanation around it, so the outermost object is extracted
     * before giving up. Returns an empty JSON object if parsing fails.
     */
    json parseJson(const std::string& response);

    bool operator==(const Sentence& b) const;

    bool inVector(const std::vector<Sentence> &sentences) const;
};

#endif  // ENGWRITING_SENTENCE_H
