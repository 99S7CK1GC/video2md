#include "video2md/summarizer.hpp"

#include <cctype>
#include <cstdio>
#include <curl/curl.h>
#include <memory>
#include <stdexcept>
#include <string>

namespace video2md {
namespace {

size_t writeCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
  auto* out = static_cast<std::string*>(userdata);
  const size_t total = size * nmemb;
  out->append(ptr, total);
  return total;
}

std::string decodeJsonString(std::string_view input, std::size_t start_quote_idx) {
  std::string out;
  for (std::size_t i = start_quote_idx + 1; i < input.size(); ++i) {
    const char c = input[i];
    if (c == '"') {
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
        default:
          out.push_back(next);
          break;
      }
    } else {
      out.push_back(c);
    }
  }
  return out;
}

}  // namespace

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
  std::size_t pos = 0;
  std::string combined;
  while ((pos = response_json.find("\"text\"", pos)) != std::string_view::npos) {
    std::size_t colon = response_json.find(':', pos + 6);
    if (colon == std::string_view::npos) {
      break;
    }
    std::size_t q = colon + 1;
    while (q < response_json.size() &&
           std::isspace(static_cast<unsigned char>(response_json[q]))) {
      ++q;
    }
    if (q < response_json.size() && response_json[q] == '"') {
      if (!combined.empty()) {
        combined.push_back('\n');
      }
      combined += decodeJsonString(response_json, q);
      pos = q + 1;
    } else {
      pos += 6;
    }
  }
  return combined;
}

std::string summarizeWithGemini(std::string_view transcript,
                                std::string_view title,
                                const std::string& api_key,
                                const std::string& model) {
  if (api_key.empty()) {
    throw std::invalid_argument("Gemini API key is required for --summarize.");
  }

  std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), &curl_easy_cleanup);
  if (!curl) {
    throw std::runtime_error("Failed to initialize libcurl.");
  }

  const std::string prompt =
      "Summarize this video transcript for an Obsidian vault note.\n"
      "Return clean Markdown with two short sections: 'Key Takeaways' (3-5 bullets) "
      "and 'Actionable Ideas' (1-3 bullets).\n\nTitle: " +
      std::string(title) + "\n\nTranscript:\n" + std::string(transcript);

  const std::string body =
      "{\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":\"" + escapeJson(prompt) +
      "\"}]}],\"generationConfig\":{\"temperature\":0.2}}";

  const std::string url = "https://generativelanguage.googleapis.com/v1beta/models/" + model +
                          ":generateContent";
  const std::string key_header = "x-goog-api-key: " + api_key;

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
  curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, 30L);
  curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, writeCallback);
  curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response_body);

  const CURLcode code = curl_easy_perform(curl.get());
  if (code != CURLE_OK) {
    throw std::runtime_error("Gemini HTTP request failed: " +
                             std::string(curl_easy_strerror(code)));
  }

  long http_status = 0;
  curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &http_status);
  if (http_status < 200 || http_status >= 300) {
    throw std::runtime_error("Gemini API HTTP " + std::to_string(http_status) + ": " +
                             response_body);
  }

  std::string reply = extractGeminiReplyText(response_body);
  if (reply.empty()) {
    throw std::runtime_error("Gemini returned no text in response.");
  }
  return reply;
}

}  // namespace video2md
