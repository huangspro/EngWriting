
#include "LLMClient.h"

#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <stdexcept>

using json = nlohmann::json;

static size_t WriteCallback(
    void* contents,
    size_t size,
    size_t nmemb,
    void* userp
) {
    size_t total = size * nmemb;
    std::string* response = static_cast<std::string*>(userp);

    response->append((char*)contents, total);
    return total;
}

LLMClient::LLMClient(
    Provider p,
    const std::string& modelName,
    const std::string& key,
    const std::string& server
) : provider(p), model(modelName), apiKey(key) {

    if (provider == Provider::Ollama) {
        url = server.empty()
            ? "http://localhost:11434/api/chat"
            : server;
    }
    else {
        url = server.empty()
            ? "https://api.deepseek.com/chat/completions"
            : server;
    }

    curl_global_init(CURL_GLOBAL_DEFAULT);
}

LLMClient::~LLMClient() {
    curl_global_cleanup();
}

std::string LLMClient::chat(const std::string& message) {

    CURL* curl = curl_easy_init();

    if (!curl)
        throw std::runtime_error("Curl init failed");

    json body = {
        {"model", model},
        {"messages", {
            {
                {"role", "user"},
                {"content", message}
            }
        }},
        {"stream", false}
    };

    std::string request = body.dump();
    std::string response;

    struct curl_slist* headers = nullptr;

    headers = curl_slist_append(
        headers,
        "Content-Type: application/json"
    );

    if (provider == Provider::DeepSeek) {
        std::string auth = "Authorization: Bearer " + apiKey;

        headers = curl_slist_append(
            headers,
            auth.c_str()
        );
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, request.c_str());

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode result = curl_easy_perform(curl);

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK)
        throw std::runtime_error(curl_easy_strerror(result));

    if (status < 200 || status >= 300)
        throw std::runtime_error(
            "HTTP error " + std::to_string(status) + ": " + response
        );

    json resultJson = json::parse(response);

    if (provider == Provider::Ollama) {
        return resultJson["message"]["content"].get<std::string>();
    }

    return resultJson["choices"][0]["message"]["content"]
        .get<std::string>();
}
