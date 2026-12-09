#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace reel2md {

struct MediaMetadata {
  std::string title;
  std::string source_url;
  std::string author;
  double duration_sec = 0.0;
};

MediaMetadata fetchUrlMetadata(const std::string& url);
std::filesystem::path downloadAudio(const std::string& url,
                                    const std::filesystem::path& work_dir);
std::filesystem::path convertToWhisperWav(const std::filesystem::path& input_media,
                                          const std::filesystem::path& out_wav);
std::vector<float> loadMono16kWav(const std::filesystem::path& wav_path);

}  // namespace reel2md
