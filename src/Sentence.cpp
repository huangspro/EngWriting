#include "Sentence.h"
#include <iostream>
#include "prompt.h"

void Sentence::getAnalysis(LLMClient &llm) {
    std::cout << "getting analysis ..." << std::endl;
    std::string basePrompt =
            Prompt::ROLE_SENIOR_HIGH_SCHOOL_TEACHER + "\n" +
            getContent() + "\n";

    grammarErrors = parseJson(llm.chat(basePrompt + Prompt::GRAMMAR_ERROR));
    logicErrors = parseJson(llm.chat(basePrompt + Prompt::LOGIC_ERROR));
    collocationErrors = parseJson(llm.chat(basePrompt + Prompt::COLLOCATION_ERROR));
    academicExpressionErrors = parseJson(llm.chat(basePrompt + Prompt::ACADEMIC_EXPRESSION));
    writingStyleErrors = parseJson(llm.chat(basePrompt + Prompt::WRITING_STYLE));
    improvementSuggestions = parseJson(llm.chat(basePrompt + Prompt::SENTENCE_IMPROVEMENT));
}

json Sentence::parseJson(const std::string &response) {
    try {
        return json::parse(response);
    } catch (const json::parse_error &e) {
        std::cerr << "JSON解析失败: " << e.what() << std::endl;
        return json::object();
    }
}

std::future<void> Sentence::getAnalysisAsync(LLMClient &llm) {
    return std::async(std::launch::async, [this, &llm]() {
        getAnalysis(llm);
    });
}


bool Sentence::operator==(const Sentence &b) {
    return this->content == b.content;
}

bool Sentence::inVector(std::vector<Sentence> &sentences) {
    for (auto i: sentences) if (i == *this)return true;
    return false;
}
