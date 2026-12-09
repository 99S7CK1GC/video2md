#pragma once

#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace video2md {

struct TranscriptSegment {
  double start_sec = 0.0;
  double end_sec = 0.0;
  std::string text;
};

class ITranscriber {
 public:
  virtual ~ITranscriber() = default;
  virtual std::vector<TranscriptSegment> transcribe(std::span<const float> pcm_16k,
                                                    std::string_view language) = 0;
};

class WhisperCppTranscriber final : public ITranscriber {
 public:
  explicit WhisperCppTranscriber(std::filesystem::path model_path, bool verbose = false);

  std::vector<TranscriptSegment> transcribe(std::span<const float> pcm_16k,
                                            std::string_view language) override;

 private:
  std::filesystem::path m_model_path;
  bool m_verbose = false;
};

}  // namespace video2md
