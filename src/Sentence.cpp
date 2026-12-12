#include "Sentence.h"
#include <future>
#include <iostream>
#include <vector>
#include "prompt.h"

void Sentence::getAnalysis(LLMClient &llm, bool checkAcademic) {
    std::cout << "getting analysis ..." << std::endl;
    std::string basePrompt =
            Prompt::ROLE_SENIOR_HIGH_SCHOOL_TEACHER + "\n" +
            getContent() + "\n";

    // 六个维度互不依赖，并行请求，整体耗时约等于最慢的一次请求。
    // 学术表达检查默认关闭，关闭时直接跳过，不占用请求配额
    const std::vector<std::string> prompts = checkAcademic
            ? std::vector<std::string>{
                    Prompt::GRAMMAR_ERROR,
                    Prompt::LOGIC_ERROR,
                    Prompt::COLLOCATION_ERROR,
                    Prompt::ACADEMIC_EXPRESSION,
                    Prompt::WRITING_STYLE,
                    Prompt::SENTENCE_IMPROVEMENT
              }
            : std::vector<std::string>{
                    Prompt::GRAMMAR_ERROR,
                    Prompt::LOGIC_ERROR,
                    Prompt::COLLOCATION_ERROR,
                    Prompt::WRITING_STYLE,
                    Prompt::SENTENCE_IMPROVEMENT
              };

    std::vector<std::future<std::string>> futures;
    futures.reserve(prompts.size());

    for (const std::string &prompt : prompts) {
        futures.push_back(
            std::async(std::launch::async, [&llm, basePrompt, prompt]() {
                return llm.chat(basePrompt + prompt);
            })
        );
    }

    json results[6];

    for (std::size_t i = 0; i < futures.size(); ++i) {
        try {
            results[i] = parseJson(futures[i].get());
        } catch (const std::exception &e) {
            // 单个维度失败不影响其他维度，避免整个分析被异常打断
            std::cerr << "分析请求失败: " << e.what() << std::endl;
            results[i] = json::object();
        }
    }

    if (checkAcademic) {
        grammarErrors = results[0];
        logicErrors = results[1];
        collocationErrors = results[2];
        academicExpressionErrors = results[3];
        writingStyleErrors = results[4];
        improvementSuggestions = results[5];
    }
    else {
        grammarErrors = results[0];
        logicErrors = results[1];
        collocationErrors = results[2];
        academicExpressionErrors = json::object();
        writingStyleErrors = results[3];
        improvementSuggestions = results[4];
    }

    // 至少有一个维度解析成功才算分析完成，全部失败时保持未分析状态，
    // 下次文本变化时会自动重试
    analyzed = !grammarErrors.empty() ||
               !logicErrors.empty() ||
               !collocationErrors.empty() ||
               !academicExpressionErrors.empty() ||
               !writingStyleErrors.empty() ||
               !improvementSuggestions.empty();
}

json Sentence::parseJson(const std::string &response) {
    try {
        return json::parse(response);
    } catch (const json::parse_error &e) {
        // 模型可能输出 ```json 代码块或在 JSON 前后附加说明，截取最外层对象重试
        std::size_t begin = response.find('{');
        std::size_t end = response.rfind('}');

        if (begin != std::string::npos && end != std::string::npos && end > begin) {
            try {
                return json::parse(response.substr(begin, end - begin + 1));
            } catch (const json::parse_error &) {
            }
        }

        std::cerr << "JSON解析失败: " << e.what() << std::endl;
        return json::object();
    }
}

std::future<void> Sentence::getAnalysisAsync(LLMClient &llm, bool checkAcademic) {
    return std::async(std::launch::async, [this, &llm, checkAcademic]() {
        getAnalysis(llm, checkAcademic);
    });
}


bool Sentence::operator==(const Sentence &b) const {
    return this->content == b.content;
}

bool Sentence::inVector(const std::vector<Sentence> &sentences) const {
    for (const auto &i : sentences) if (i == *this)return true;
    return false;
}
