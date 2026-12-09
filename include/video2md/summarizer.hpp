#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace video2md {

std::string base64Encode(std::span<const uint8_t> bytes);
std::string escapeJson(std::string_view s);
std::string extractGeminiReplyText(std::string_view response_json);
std::string summarizeWithGemini(std::string_view transcript,
                                std::string_view title,
                                const std::string& api_key,
                                const std::string& model = "gemini-3.5-flash-lite");
std::string analyzeWithGeminiVision(std::string_view transcript,
                                    std::string_view title,
                                    const std::vector<std::filesystem::path>& frame_paths,
                                    const std::string& api_key,
                                    const std::string& model = "gemini-3.5-flash-lite");

}  // namespace video2md
