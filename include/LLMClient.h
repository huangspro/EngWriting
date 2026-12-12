
#pragma once

#include <atomic>
#include <memory>
#include <string>

/**
 * @brief A simple client for communicating with LLM APIs.
 *
 * Supports Ollama and DeepSeek providers through HTTP requests.
 *
 * The client is safe to use from several threads at once: every request
 * owns its own curl handle, so concurrent calls do not interfere.
 *
 * Example:
 * @code
 * // Connect to a local Ollama server.
 * LLMClient ollama(
 *     LLMClient::Provider::Ollama,
 *     "qwen2.5:7b"
 * );
 *
 * std::string response = ollama.chat("Hello!");
 *
 * // Connect to DeepSeek.
 * LLMClient deepseek(
 *     LLMClient::Provider::DeepSeek,
 *     "deepseek-chat",
 *     "YOUR_API_KEY"
 * );
 *
 * response = deepseek.chat("Hello!");
 * @endcode
 */
class LLMClient {
public:
    /**
     * @brief Supported LLM API providers.
     */
    enum class Provider {
        Ollama,   ///< Local Ollama API.
        DeepSeek  ///< Remote DeepSeek API.
    };

    /**
     * @brief Constructs an LLM client.
     *
     * @param provider API provider to use.
     * @param model Model name.
     * @param apiKey API authentication key.
     *               Required for DeepSeek; optional for Ollama.
     * @param server API endpoint URL.
     *               Uses the provider's default URL if empty.
     *
     * Default endpoints:
     * - Ollama: http://localhost:11434/api/chat
     * - DeepSeek: https://api.deepseek.com/chat/completions
     */
    LLMClient(
        Provider provider,
        const std::string& model,
        const std::string& apiKey = "",
        const std::string& server = ""
    );

    /**
     * @brief Destroys the client.
     *
     * Releases resources associated with the client.
     */
    ~LLMClient();

    /**
     * @brief Sends a message and returns the model response.
     *
     * The call blocks until the model answers. Set a cancel flag when the
     * request is issued from a background worker so that it can be
     * interrupted when the result is no longer needed.
     *
     * @param message User message to send.
     * @return Model-generated response as a string.
     *
     * @throws std::runtime_error If the HTTP request fails, times out,
     *         is cancelled, or the API returns an error.
     */
    std::string chat(const std::string& message);

    /**
     * @brief Sets the flag used to abort in-flight requests.
     *
     * Once the shared flag turns true, running requests stop as soon as
     * possible and chat() throws std::runtime_error.
     *
     * @param flag Cancel flag polled while transferring data.
     */
    void setCancelFlag(const std::shared_ptr<std::atomic_bool>& flag);

    /**
     * @brief Sets the minimum interval between two request starts.
     *
     * Requests are paced globally, across every client and every thread,
     * so that analyzing many sentences at once cannot exceed the
     * provider's rate limit. Requests that are already running continue
     * in parallel, only their start times are spread out.
     *
     * @param milliseconds Minimum spacing in milliseconds.
     *                     0 disables pacing.
     */
    void setRequestInterval(int milliseconds);

    /**
     * @brief Turns the model's thinking (reasoning) mode on or off.
     *
     * For Ollama the flag is sent as "think" in the request body; the
     * reasoning trace comes back in message.thinking and is deliberately
     * not mixed into the answer returned by chat().
     *
     * DeepSeek selects thinking by model name (deepseek-reasoner), so the
     * flag has no effect there -- use the reasoning model instead.
     *
     * @param enabled True to enable thinking mode.
     */
    void setThinking(bool enabled);

    /**
     * @brief Returns whether thinking mode is enabled.
     */
    bool isThinking() const;

private:
    /**
     * @brief Blocks until the next free request slot is available.
     *
     * @throws std::runtime_error If the request is cancelled while waiting.
     */
    void waitForSlot();

    Provider provider;   ///< Selected API provider.
    std::string url;     ///< API endpoint URL.
    std::string model;   ///< Model name.
    std::string apiKey;  ///< API authentication key.

    std::shared_ptr<std::atomic_bool> cancelFlag;  ///< Abort signal.

    /// Minimum spacing between two request starts, in milliseconds.
    int requestInterval = 500;

    /// Whether the model should think before answering.
    bool thinking = false;
};
