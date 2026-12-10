
#pragma once

#include <string>

/**
 * @brief A simple client for communicating with LLM APIs.
 *
 * Supports Ollama and DeepSeek providers through HTTP requests.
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
     * @param message User message to send.
     * @return Model-generated response as a string.
     *
     * @throws std::runtime_error If the HTTP request fails
     *         or the API returns an error.
     */
    std::string chat(const std::string& message);

private:
    Provider provider;   ///< Selected API provider.
    std::string url;     ///< API endpoint URL.
    std::string model;   ///< Model name.
    std::string apiKey;  ///< API authentication key.
};
