#include "video2md/transcriber.hpp"

#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

#ifdef VIDEO2MD_HAS_WHISPER
#include <whisper.h>
#endif

namespace video2md {

namespace {

#ifdef VIDEO2MD_HAS_WHISPER
std::string trimSegmentText(std::string_view sv) {
  const auto first = sv.find_first_not_of(" \t\r\n");
  if (first == std::string_view::npos) {
    return "";
  }
  const auto last = sv.find_last_not_of(" \t\r\n");
  return std::string(sv.substr(first, last - first + 1));
}
#endif

}  // namespace

WhisperCppTranscriber::WhisperCppTranscriber(std::filesystem::path model_path, bool verbose)
    : m_model_path(std::move(model_path)), m_verbose(verbose) {}

std::vector<TranscriptSegment> WhisperCppTranscriber::transcribe(std::span<const float> pcm_16k,
                                                                 std::string_view language) {
  if (m_model_path.empty()) {
    return {
        TranscriptSegment{
            0.0,
            static_cast<double>(pcm_16k.size()) / 16000.0,
            "[Local transcription skipped: pass --model <ggml.bin> to transcribe locally.]",
        },
    };
  }

#ifdef VIDEO2MD_HAS_WHISPER
  if (!std::filesystem::exists(m_model_path)) {
    throw std::runtime_error("Whisper model file does not exist: " + m_model_path.string());
  }

  if (!m_verbose) {
    whisper_log_set([](ggml_log_level, const char*, void*) {}, nullptr);
  }

  whisper_context_params cparams = whisper_context_default_params();
  std::unique_ptr<whisper_context, decltype(&whisper_free)> ctx(
      whisper_init_from_file_with_params(m_model_path.c_str(), cparams), &whisper_free);
  if (!ctx) {
    throw std::runtime_error("Failed to initialize whisper_context from: " + m_model_path.string());
  }

  whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
  const unsigned int hw_threads = std::thread::hardware_concurrency();
  wparams.n_threads = static_cast<int>(hw_threads > 0 ? hw_threads : 4);
  wparams.print_progress = false;
  wparams.print_realtime = false;
  wparams.print_timestamps = false;

  std::string lang_str;
  if (!language.empty() && language != "auto") {
    lang_str = std::string(language);
    wparams.language = lang_str.c_str();
  } else {
    wparams.language = nullptr;
  }

  if (whisper_full(ctx.get(), wparams, pcm_16k.data(), static_cast<int>(pcm_16k.size())) != 0) {
    throw std::runtime_error("whisper_full() failed during transcription.");
  }

  const int n_segments = whisper_full_n_segments(ctx.get());
  std::vector<TranscriptSegment> segments;
  segments.reserve(static_cast<std::size_t>(n_segments));

  for (int i = 0; i < n_segments; ++i) {
    const int64_t t0 = whisper_full_get_segment_t0(ctx.get(), i);
    const int64_t t1 = whisper_full_get_segment_t1(ctx.get(), i);
    const char* text = whisper_full_get_segment_text(ctx.get(), i);
    if (text != nullptr) {
      std::string cleaned = trimSegmentText(text);
      if (!cleaned.empty()) {
        segments.push_back(TranscriptSegment{
            static_cast<double>(t0) / 100.0,
            static_cast<double>(t1) / 100.0,
            std::move(cleaned),
        });
      }
    }
  }
  return segments;
#else
  (void)pcm_16k;
  (void)language;
  throw std::runtime_error(
      "This binary was built without whisper.cpp. Reconfigure CMake with "
      "-DVIDEO2MD_ENABLE_WHISPER=ON to use --model.");
#endif
}

}  // namespace video2md
