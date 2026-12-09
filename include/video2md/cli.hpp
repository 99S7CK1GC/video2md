#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace video2md {

struct CliOptions {
  std::string input;
  std::filesystem::path output_path;
  std::filesystem::path vault_dir;
  std::filesystem::path model_path;
  std::string language = "auto";
  bool summarize = false;
  bool vision = false;
  int max_frames = 6;
  std::string gemini_api_key;
  std::string gemini_model = "gemini-3.5-flash-lite";
  std::string cookies_from_browser;
  bool keep_temp = false;
  bool verbose = false;
  bool show_version = false;
  bool show_help = false;
};

CliOptions parseCliArgs(int argc, char** argv);
bool isUrl(std::string_view input);
std::string usageText();

}  // namespace video2md
