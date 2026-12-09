#include "reel2md/cli.hpp"
#include "reel2md/markdown.hpp"
#include "reel2md/media.hpp"
#include "reel2md/summarizer.hpp"
#include "reel2md/transcriber.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unistd.h>

namespace {

class TempDirGuard {
 public:
  explicit TempDirGuard(bool keep) : m_keep(keep) {
    std::string tmpl = "/tmp/reel2md-XXXXXX";
    char* created = ::mkdtemp(tmpl.data());
    if (created == nullptr) {
      throw std::runtime_error("Failed to create temporary directory.");
    }
    m_path = created;
  }

  ~TempDirGuard() {
    if (!m_keep && !m_path.empty()) {
      std::error_code ec;
      std::filesystem::remove_all(m_path, ec);
    }
  }

  TempDirGuard(const TempDirGuard&) = delete;
  TempDirGuard& operator=(const TempDirGuard&) = delete;

  [[nodiscard]] const std::filesystem::path& path() const noexcept { return m_path; }

 private:
  std::filesystem::path m_path;
  bool m_keep = false;
};

std::string currentIsoDate() {
  const auto now = std::chrono::system_clock::now();
  const std::time_t t = std::chrono::system_clock::to_time_t(now);
  std::tm tm_now{};
  localtime_r(&t, &tm_now);
  char buf[16];
  std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tm_now);
  return std::string(buf);
}

}  // namespace

int main(int argc, char** argv) {
  try {
    const reel2md::CliOptions opts = reel2md::parseCliArgs(argc, argv);
    if (opts.show_help) {
      std::cout << reel2md::usageText();
      return 0;
    }

    TempDirGuard temp_dir(opts.keep_temp);
    reel2md::MediaMetadata meta;
    std::filesystem::path source_media;

    if (reel2md::isUrl(opts.input)) {
      meta = reel2md::fetchUrlMetadata(opts.input);
      source_media = reel2md::downloadAudio(opts.input, temp_dir.path());
    } else {
      source_media = opts.input;
      if (!std::filesystem::exists(source_media)) {
        throw std::runtime_error("Input file not found: " + source_media.string());
      }
      meta.title = source_media.stem().string();
      meta.source_url = std::filesystem::absolute(source_media).string();
    }

    const std::filesystem::path wav_16k = temp_dir.path() / "audio_16k.wav";
    reel2md::convertToWhisperWav(source_media, wav_16k);
    const std::vector<float> pcm = reel2md::loadMono16kWav(wav_16k);

    reel2md::WhisperCppTranscriber transcriber(opts.model_path);
    const std::vector<reel2md::TranscriptSegment> segments =
        transcriber.transcribe(pcm, opts.language);

    std::string summary;
    if (opts.summarize) {
      std::string key = opts.gemini_api_key;
      if (key.empty()) {
        if (const char* env_key = std::getenv("GEMINI_API_KEY")) {
          key = env_key;
        }
      }
      std::ostringstream flat_text;
      for (const auto& seg : segments) {
        flat_text << seg.text << " ";
      }
      summary = reel2md::summarizeWithGemini(flat_text.str(), meta.title, key, opts.gemini_model);
    }

    const std::string markdown =
        reel2md::renderObsidianNote(meta, segments, summary, currentIsoDate());

    std::filesystem::path final_out = opts.output_path;
    if (final_out.empty() && !opts.vault_dir.empty()) {
      std::filesystem::create_directories(opts.vault_dir);
      final_out = opts.vault_dir / (reel2md::slugifyFilename(meta.title) + ".md");
    }

    if (!final_out.empty()) {
      if (final_out.has_parent_path()) {
        std::filesystem::create_directories(final_out.parent_path());
      }
      std::ofstream out_file(final_out);
      if (!out_file) {
        throw std::runtime_error("Failed to open output file: " + final_out.string());
      }
      out_file << markdown;
      std::cout << final_out.string() << "\n";
    } else {
      std::cout << markdown;
    }

    return 0;
  } catch (const std::exception& ex) {
    std::cerr << "Error: " << ex.what() << "\n";
    return 1;
  }
}
