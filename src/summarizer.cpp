#include "video2md/summarizer.hpp"

#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <curl/curl.h>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace video2md {
namespace {

size_t writeCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
  auto* out = static_cast<std::string*>(userdata);
  const size_t total = size * nmemb;
  out->append(ptr, total);
  return total;
}

bool parseHex4(std::string_view sv, std::size_t pos, uint32_t& code_out) {
  if (pos + 4 > sv.size()) {
    return false;
  }
  uint32_t val = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    const unsigned char c = static_cast<unsigned char>(sv[pos + i]);
    val <<= 4U;
    if (c >= '0' && c <= '9') {
      val |= static_cast<uint32_t>(c - '0');
    } else if (c >= 'a' && c <= 'f') {
      val |= static_cast<uint32_t>(c - 'a' + 10);
    } else if (c >= 'A' && c <= 'F') {
      val |= static_cast<uint32_t>(c - 'A' + 10);
    } else {
      return false;
    }
  }
  code_out = val;
  return true;
}

void appendUtf8(std::string& out, uint32_t cp) {
  if (cp <= 0x7FU) {
    out.push_back(static_cast<char>(cp));
  } else if (cp <= 0x7FFU) {
    out.push_back(static_cast<char>(0xC0U | ((cp >> 6U) & 0x1FU)));
    out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
  } else if (cp <= 0xFFFFU) {
    out.push_back(static_cast<char>(0xE0U | ((cp >> 12U) & 0x0FU)));
    out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
  } else if (cp <= 0x10FFFFU) {
    out.push_back(static_cast<char>(0xF0U | ((cp >> 18U) & 0x07U)));
    out.push_back(static_cast<char>(0x80U | ((cp >> 12U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
  }
}

std::string decodeJsonString(std::string_view input, std::size_t start_quote_idx,
                             std::size_t* end_quote_idx = nullptr) {
  std::string out;
  for (std::size_t i = start_quote_idx + 1; i < input.size(); ++i) {
    const char c = input[i];
    if (c == '"') {
      if (end_quote_idx != nullptr) {
        *end_quote_idx = i;
      }
      return out;
    }
    if (c == '\\' && i + 1 < input.size()) {
      const char next = input[++i];
      switch (next) {
        case '"':
          out.push_back('"');
          break;
        case '\\':
          out.push_back('\\');
          break;
        case '/':
          out.push_back('/');
          break;
        case 'b':
          out.push_back('\b');
          break;
        case 'f':
          out.push_back('\f');
          break;
        case 'n':
          out.push_back('\n');
          break;
        case 'r':
          out.push_back('\r');
          break;
        case 't':
          out.push_back('\t');
          break;
        case 'u': {
          uint32_t cp = 0;
          if (parseHex4(input, i + 1, cp)) {
            i += 4;
            if (cp >= 0xD800U && cp <= 0xDBFFU && i + 2 < input.size() && input[i + 1] == '\\' &&
                input[i + 2] == 'u') {
              uint32_t low = 0;
              if (parseHex4(input, i + 3, low) && low >= 0xDC00U && low <= 0xDFFFU) {
                cp = 0x10000U + (((cp - 0xD800U) << 10U) | (low - 0xDC00U));
                i += 6;
              }
            }
            appendUtf8(out, cp);
          }
          break;
        }
        default:
          out.push_back(next);
          break;
      }
    } else {
      out.push_back(c);
    }
  }
  if (end_quote_idx != nullptr) {
    *end_quote_idx = input.size();
  }
  return out;
}

bool partIsThoughtObject(std::string_view part_obj) {
  std::size_t pos = 0;
  while ((pos = part_obj.find("\"thought\"", pos)) != std::string_view::npos) {
    std::size_t colon = part_obj.find(':', pos + 9);
    if (colon == std::string_view::npos) {
      break;
    }
    std::size_t val = colon + 1;
    while (val < part_obj.size() && std::isspace(static_cast<unsigned char>(part_obj[val]))) {
      ++val;
    }
    if (part_obj.substr(val, 4) == "true") {
      return true;
    }
    pos += 9;
  }
  return false;
}

std::vector<std::string> candidateModels(const std::string& primary) {
  static constexpr std::array<const char*, 3> kFallbacks = {
      "gemini-3.5-flash-lite",
      "gemini-3.5-flash",
      "gemini-3.1-flash-lite",
  };
  std::vector<std::string> out;
  if (!primary.empty()) {
    out.push_back(primary);
  }
  for (const char* fb : kFallbacks) {
    bool seen = false;
    for (const auto& existing : out) {
      if (existing == fb) {
        seen = true;
        break;
      }
    }
    if (!seen) {
      out.emplace_back(fb);
    }
  }
  return out;
}

}  // namespace

std::string base64Encode(std::span<const uint8_t> bytes) {
  static constexpr char kAlphabet[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  out.reserve(((bytes.size() + 2) / 3) * 4);
  for (std::size_t i = 0; i < bytes.size(); i += 3) {
    const uint32_t b0 = bytes[i];
    const bool has_b1 = (i + 1) < bytes.size();
    const bool has_b2 = (i + 2) < bytes.size();
    const uint32_t b1 = has_b1 ? bytes[i + 1] : 0U;
    const uint32_t b2 = has_b2 ? bytes[i + 2] : 0U;
    const uint32_t triple = (b0 << 16U) | (b1 << 8U) | b2;

    out.push_back(kAlphabet[(triple >> 18U) & 0x3FU]);
    out.push_back(kAlphabet[(triple >> 12U) & 0x3FU]);
    out.push_back(has_b1 ? kAlphabet[(triple >> 6U) & 0x3FU] : '=');
    out.push_back(has_b2 ? kAlphabet[triple & 0x3FU] : '=');
  }
  return out;
}

std::string escapeJson(std::string_view s) {
  std::string out;
  out.reserve(s.size() + 16);
  for (const unsigned char uc : s) {
    switch (uc) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\b':
        out += "\\b";
        break;
      case '\f':
        out += "\\f";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (uc < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(uc));
          out += buf;
        } else {
          out.push_back(static_cast<char>(uc));
        }
        break;
    }
  }
  return out;
}

std::string extractGeminiReplyText(std::string_view response_json) {
  // Locate "parts" array if present; otherwise scan the full response.
  std::string_view scope = response_json;
  const std::size_t parts_key = response_json.find("\"parts\"");
  if (parts_key != std::string_view::npos) {
    const std::size_t arr_start = response_json.find('[', parts_key + 7);
    if (arr_start != std::string_view::npos) {
      int depth = 0;
      bool in_str = false;
      for (std::size_t i = arr_start; i < response_json.size(); ++i) {
        const char ch = response_json[i];
        if (ch == '"' && (i == 0 || response_json[i - 1] != '\\')) {
          in_str = !in_str;
        } else if (!in_str) {
          if (ch == '[') {
            ++depth;
          } else if (ch == ']') {
            --depth;
            if (depth == 0) {
              scope = response_json.substr(arr_start + 1, i - arr_start - 1);
              break;
            }
          }
        }
      }
    }
  }

  std::string combined;
  std::size_t i = 0;
  while (i < scope.size()) {
    const std::size_t obj_start = scope.find('{', i);
    if (obj_start == std::string_view::npos) {
      break;
    }
    int depth = 0;
    bool in_str = false;
    std::size_t obj_end = obj_start;
    for (std::size_t j = obj_start; j < scope.size(); ++j) {
      const char ch = scope[j];
      if (ch == '"' && (j == 0 || scope[j - 1] != '\\')) {
        in_str = !in_str;
      } else if (!in_str) {
        if (ch == '{') {
          ++depth;
        } else if (ch == '}') {
          --depth;
          if (depth == 0) {
            obj_end = j;
            break;
          }
        }
      }
    }
    if (obj_end <= obj_start) {
      break;
    }

    const std::string_view part_obj = scope.substr(obj_start, obj_end - obj_start + 1);
    if (!partIsThoughtObject(part_obj)) {
      std::size_t tpos = 0;
      while ((tpos = part_obj.find("\"text\"", tpos)) != std::string_view::npos) {
        const std::size_t colon = part_obj.find(':', tpos + 6);
        if (colon == std::string_view::npos) {
          break;
        }
        std::size_t q = colon + 1;
        while (q < part_obj.size() && std::isspace(static_cast<unsigned char>(part_obj[q]))) {
          ++q;
        }
        if (q < part_obj.size() && part_obj[q] == '"') {
          std::size_t end_q = q;
          std::string chunk = decodeJsonString(part_obj, q, &end_q);
          if (!combined.empty() && !chunk.empty()) {
            combined.push_back('\n');
          }
          combined += chunk;
          tpos = end_q + 1;
        } else {
          tpos += 6;
        }
      }
    }
    i = obj_end + 1;
  }
  return combined;
}

std::string postGeminiBody(const std::string& body,
                           const std::string& api_key,
                           const std::string& model) {
  if (api_key.empty()) {
    throw std::invalid_argument("Gemini API key is required for --summarize / --vision.");
  }

  const std::string key_header = "x-goog-api-key: " + api_key;
  const std::vector<std::string> candidates = candidateModels(model);
  std::string last_err;

  for (std::size_t idx = 0; idx < candidates.size(); ++idx) {
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), &curl_easy_cleanup);
    if (!curl) {
      throw std::runtime_error("Failed to initialize libcurl.");
    }

    const std::string url = "https://generativelanguage.googleapis.com/v1beta/models/" +
                            candidates[idx] + ":generateContent";

    struct curl_slist* raw_headers = nullptr;
    raw_headers = curl_slist_append(raw_headers, "Content-Type: application/json");
    raw_headers = curl_slist_append(raw_headers, key_header.c_str());
    std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(raw_headers,
                                                                        &curl_slist_free_all);

    std::string response_body;
    curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get());
    curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, 45L);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response_body);

    const CURLcode code = curl_easy_perform(curl.get());
    if (code != CURLE_OK) {
      throw std::runtime_error("Gemini HTTP request failed: " +
                               std::string(curl_easy_strerror(code)));
    }

    long http_status = 0;
    curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &http_status);
    if (http_status >= 200 && http_status < 300) {
      std::string reply = extractGeminiReplyText(response_body);
      if (reply.empty()) {
        throw std::runtime_error("Gemini returned no text in response.");
      }
      return reply;
    }

    last_err = "Gemini API HTTP " + std::to_string(http_status) + ": " + response_body;
    if (http_status == 503 || http_status == 429) {
      if (idx + 1 < candidates.size()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(350));
      }
      continue;
    }
    throw std::runtime_error(last_err);
  }

  throw std::runtime_error("All Gemini fallback models failed. Last error: " + last_err);
}

std::string summarizeWithGemini(std::string_view transcript,
                                std::string_view title,
                                const std::string& api_key,
                                const std::string& model) {
  const std::string prompt =
      "Summarize this video transcript for an Obsidian vault note.\n"
      "Do NOT include YAML frontmatter (---).\n"
      "Return clean Markdown with two short sections: '### Key Takeaways' (3-5 bullets) "
      "and '### Actionable Ideas' (1-3 bullets).\n\nTitle: " +
      std::string(title) + "\n\nTranscript:\n" + std::string(transcript);

  const std::string body =
      "{\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":\"" + escapeJson(prompt) +
      "\"}]}],\"generationConfig\":{\"temperature\":0.2}}";

  return postGeminiBody(body, api_key, model);
}

std::string analyzeWithGeminiVision(std::string_view transcript,
                                    std::string_view title,
                                    const std::vector<std::filesystem::path>& frame_paths,
                                    const std::string& api_key,
                                    const std::string& model) {
  std::string parts = "[";
  for (const auto& fp : frame_paths) {
    std::ifstream in(fp, std::ios::binary | std::ios::ate);
    if (!in) {
      continue;
    }
    const std::streamsize sz = in.tellg();
    if (sz <= 0) {
      continue;
    }
    in.seekg(0, std::ios::beg);
    std::vector<uint8_t> raw(static_cast<std::size_t>(sz));
    if (!in.read(reinterpret_cast<char*>(raw.data()), sz)) {
      continue;
    }
    parts += "{\"inlineData\":{\"mimeType\":\"image/jpeg\",\"data\":\"";
    parts += base64Encode(raw);
    parts += "\"}},";
  }

  const std::string prompt =
      "Analyze these sequential video keyframes and the audio transcript for an Obsidian note.\n"
      "Do NOT include YAML frontmatter (---).\n"
      "Return clean Markdown with:\n"
      "1. '### Visual Breakdown' (what is shown on screen, any on-screen text/code/captions/drawings)\n"
      "2. '### Key Takeaways' (2-4 bullets combining visuals + audio)\n\nTitle: " +
      std::string(title) + "\n\nTranscript:\n" + std::string(transcript);

  parts += "{\"text\":\"";
  parts += escapeJson(prompt);
  parts += "\"}]";

  const std::string body = "{\"contents\":[{\"role\":\"user\",\"parts\":" + parts +
                           "}],\"generationConfig\":{\"temperature\":0.2}}";
  return postGeminiBody(body, api_key, model);
}

}  // namespace video2md
