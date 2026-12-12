
#include "LLMClient.h"

#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <mutex>
#include <stdexcept>
#include <thread>

using json = nlohmann::json;

// 全局请求节流：所有客户端、所有线程共用一个发送节奏，
// 避免整篇文本同时分析时瞬间打满接口的速率限制
static std::mutex paceMutex;
static std::chrono::steady_clock::time_point nextRequestTime =
        std::chrono::steady_clock::now();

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

// 传输过程中检查取消标志，窗口关闭时可以立即中断请求
static int ProgressCallback(
    void* userp,
    curl_off_t dltotal,
    curl_off_t dlnow,
    curl_off_t ultotal,
    curl_off_t ulnow
) {
    (void) dltotal;
    (void) dlnow;
    (void) ultotal;
    (void) ulnow;

    auto* flag = static_cast<std::atomic_bool*>(userp);

    // 返回非 0 值会让 curl 中断传输
    if (flag != nullptr && flag->load())
        return 1;

    return 0;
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

    // libcurl 的全局初始化只需要执行一次；
    // 多个客户端实例（或多个线程）重复初始化会互相干扰
    static std::once_flag initFlag;
    std::call_once(initFlag, []() {
        curl_global_init(CURL_GLOBAL_DEFAULT);
    });
}

LLMClient::~LLMClient() {
    // 进程退出时由系统回收全局资源。
    // 这里不能调用 curl_global_cleanup()，否则会影响到其他仍在运行
    // 请求的客户端实例。
}

void LLMClient::setCancelFlag(const std::shared_ptr<std::atomic_bool>& flag) {
    cancelFlag = flag;
}

void LLMClient::setRequestInterval(int milliseconds) {
    requestInterval = milliseconds;
}

void LLMClient::setThinking(bool enabled) {
    thinking = enabled;
}

bool LLMClient::isThinking() const {
    return thinking;
}

/**
 * 领取一个发送时间片。
 *
 * 每个请求只占用一个 500ms 的窗口起点，窗口内多个请求可以并行传输，
 * 但不会再出现一秒钟上百次请求的情况。
 */
void LLMClient::waitForSlot() {
    if (requestInterval <= 0)
        return;

    std::chrono::steady_clock::time_point slot;

    {
        std::lock_guard<std::mutex> lock(paceMutex);

        auto now = std::chrono::steady_clock::now();

        // 排队时以最后一个预约的时间为准，无人排队则立即发送
        slot = nextRequestTime < now ? now : nextRequestTime;
        nextRequestTime = slot + std::chrono::milliseconds(requestInterval);
    }

    // 分片等待，收到取消信号时可以立即退出
    while (true) {
        auto now = std::chrono::steady_clock::now();

        if (now >= slot)
            return;

        if (cancelFlag && cancelFlag->load())
            throw std::runtime_error("Request aborted");

        auto remaining =
                std::chrono::duration_cast<std::chrono::milliseconds>(slot - now);

        auto step = remaining > std::chrono::milliseconds(50)
                    ? std::chrono::milliseconds(50)
                    : remaining;

        if (step < std::chrono::milliseconds(1))
            step = std::chrono::milliseconds(1);

        std::this_thread::sleep_for(step);
    }
}

std::string LLMClient::chat(const std::string& message) {

    waitForSlot();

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

    // 思考模式：Ollama 通过 think 字段开启，推理过程在 message.thinking 中返回，
    // 最终答案仍然在 message.content 里，因此下面的解析逻辑不需要改动
    if (thinking && provider == Provider::Ollama) {
        body["think"] = true;
    }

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

    // 连接超时避免模型服务未启动时窗口一直卡住等待；
    // 总超时给本地小模型留出足够的生成时间
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 300L);

    // 多线程环境下必须关闭信号处理
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

    if (cancelFlag) {
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, ProgressCallback);
        curl_easy_setopt(curl, CURLOPT_XFERINFODATA, cancelFlag.get());
    }

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode result = curl_easy_perform(curl);

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result == CURLE_ABORTED_BY_CALLBACK)
        throw std::runtime_error("Request aborted");

    if (result != CURLE_OK)
        throw std::runtime_error(curl_easy_strerror(result));

    if (status < 200 || status >= 300)
        throw std::runtime_error(
            "HTTP error " + std::to_string(status) + ": " + response
        );

    json resultJson;

    try {
        resultJson = json::parse(response);
    } catch (const json::parse_error&) {
        throw std::runtime_error("Invalid JSON response: " + response);
    }

    if (provider == Provider::Ollama) {
        if (!resultJson.contains("message") ||
            !resultJson["message"].contains("content"))
            throw std::runtime_error("Unexpected response: " + response);

        return resultJson["message"]["content"].get<std::string>();
    }

    if (!resultJson.contains("choices") ||
        resultJson["choices"].empty() ||
        !resultJson["choices"][0].contains("message"))
        throw std::runtime_error("Unexpected response: " + response);

    return resultJson["choices"][0]["message"]["content"]
        .get<std::string>();
}
