#pragma once

#include <string>
#include <string_view>

namespace video2md {

std::string escapeJson(std::string_view s);
std::string extractGeminiReplyText(std::string_view response_json);
std::string summarizeWithGemini(std::string_view transcript,
                                std::string_view title,
                                const std::string& api_key,
                                const std::string& model = "gemini-3.5-flash-lite");

}  // namespace video2md
