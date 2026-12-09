#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace video2md {

struct MediaMetadata {
  std::string title;
  std::string source_url;
  std::string author;
  double duration_sec = 0.0;
};

MediaMetadata fetchUrlMetadata(const std::string& url,
                               const std::string& cookies_from_browser = "");
std::filesystem::path downloadAudio(const std::string& url,
                                    const std::filesystem::path& work_dir,
                                    const std::string& cookies_from_browser = "");
std::filesystem::path convertToWhisperWav(const std::filesystem::path& input_media,
                                          const std::filesystem::path& out_wav);
std::vector<float> loadMono16kWav(const std::filesystem::path& wav_path);

}  // namespace video2md
