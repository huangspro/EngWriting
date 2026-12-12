
#ifndef ENGWRITING_SENTENCE_H
#define ENGWRITING_SENTENCE_H

#include <future>
#include <string>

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
     * The analysis results are stored in the corresponding JSON members.
     */
    void getAnalysis(LLMClient& llm);

    /**
     * Runs sentence analysis asynchronously.
     *
     * Returns a future that can be used to wait for completion
     * and retrieve any exceptions thrown by the analysis task.
     */
    std::future<void> getAnalysisAsync(LLMClient& llm);

    /**
     * Parses an LLM response into a JSON object.
     *
     * Returns an empty JSON object if parsing fails.
     */
    json parseJson(const std::string& response);

    bool operator==(const Sentence& b);

    bool inVector(std::vector<Sentence> &sentences);
};

#endif  // ENGWRITING_SENTENCE_H
