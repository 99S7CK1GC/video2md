#include "video2md/media.hpp"
#include "video2md/process.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>

namespace video2md {
namespace {

uint16_t readLe16(const uint8_t* p) noexcept {
  return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8U);
}

uint32_t readLe32(const uint8_t* p) noexcept {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8U) |
         (static_cast<uint32_t>(p[2]) << 16U) | (static_cast<uint32_t>(p[3]) << 24U);
}

std::string trimWhitespace(std::string_view sv) {
  const auto first = sv.find_first_not_of(" \t\r\n");
  if (first == std::string_view::npos) {
    return "";
  }
  const auto last = sv.find_last_not_of(" \t\r\n");
  return std::string(sv.substr(first, last - first + 1));
}

}  // namespace

MediaMetadata fetchUrlMetadata(const std::string& url,
                               const std::string& cookies_from_browser) {
  MediaMetadata meta;
  meta.source_url = url;
  meta.title = "Untitled Media";

  std::vector<std::string> args = {
      "yt-dlp",
      "--no-playlist",
      "--no-warnings",
      "--print",
      "%(title)s\t%(uploader)s\t%(duration)s",
  };
  if (!cookies_from_browser.empty()) {
    args.push_back("--cookies-from-browser");
    args.push_back(cookies_from_browser);
  }
  args.push_back(url);

  const ProcessResult res = runProcess(args);

  if (res.exit_code != 0) {
    return meta;
  }

  const std::string line = trimWhitespace(res.stdout_text);
  const auto t1 = line.find('\t');
  if (t1 == std::string::npos) {
    if (!line.empty()) {
      meta.title = line;
    }
    return meta;
  }
  const auto t2 = line.find('\t', t1 + 1);
  const std::string raw_title = trimWhitespace(std::string_view(line).substr(0, t1));
  if (!raw_title.empty() && raw_title != "NA") {
    meta.title = raw_title;
  }

  if (t2 != std::string::npos) {
    const std::string raw_author =
        trimWhitespace(std::string_view(line).substr(t1 + 1, t2 - t1 - 1));
    if (!raw_author.empty() && raw_author != "NA") {
      meta.author = raw_author;
    }
    const std::string raw_dur = trimWhitespace(std::string_view(line).substr(t2 + 1));
    if (!raw_dur.empty() && raw_dur != "NA") {
      try {
        meta.duration_sec = std::stod(raw_dur);
      } catch (...) {
        meta.duration_sec = 0.0;
      }
    }
  }
  return meta;
}

std::filesystem::path downloadAudio(const std::string& url,
                                    const std::filesystem::path& work_dir,
                                    const std::string& cookies_from_browser) {
  const std::filesystem::path out_template = work_dir / "source.%(ext)s";
  std::vector<std::string> args = {
      "yt-dlp",
      "--no-playlist",
      "--no-warnings",
      "-x",
      "--audio-format",
      "wav",
      "--audio-quality",
      "0",
      "-o",
      out_template.string(),
  };
  if (!cookies_from_browser.empty()) {
    args.push_back("--cookies-from-browser");
    args.push_back(cookies_from_browser);
  }
  args.push_back(url);

  const ProcessResult res = runProcess(args);

  if (res.exit_code != 0) {
    throw std::runtime_error("yt-dlp failed (exit " + std::to_string(res.exit_code) +
                             "): " + res.stderr_text);
  }

  const std::filesystem::path expected_wav = work_dir / "source.wav";
  if (std::filesystem::exists(expected_wav)) {
    return expected_wav;
  }

  for (const auto& entry : std::filesystem::directory_iterator(work_dir)) {
    if (entry.is_regular_file() && entry.path().filename().string().starts_with("source.")) {
      return entry.path();
    }
  }
  throw std::runtime_error("yt-dlp finished but no downloaded audio file was found.");
}

std::filesystem::path downloadVideo(const std::string& url,
                                    const std::filesystem::path& work_dir,
                                    const std::string& cookies_from_browser) {
  const std::filesystem::path out_template = work_dir / "video.%(ext)s";
  std::vector<std::string> args = {
      "yt-dlp",
      "--no-playlist",
      "--no-warnings",
      "-f",
      "best[height<=720]/best",
      "-o",
      out_template.string(),
  };
  if (!cookies_from_browser.empty()) {
    args.push_back("--cookies-from-browser");
    args.push_back(cookies_from_browser);
  }
  args.push_back(url);

  const ProcessResult res = runProcess(args);
  if (res.exit_code != 0) {
    throw std::runtime_error("yt-dlp video download failed (exit " +
                             std::to_string(res.exit_code) + "): " + res.stderr_text);
  }

  for (const auto& entry : std::filesystem::directory_iterator(work_dir)) {
    if (entry.is_regular_file() && entry.path().filename().string().starts_with("video.")) {
      return entry.path();
    }
  }
  throw std::runtime_error("yt-dlp finished but no downloaded video file was found.");
}

std::vector<std::filesystem::path> extractKeyframes(const std::filesystem::path& input_media,
                                                    const std::filesystem::path& frames_dir,
                                                    int max_frames) {
  std::filesystem::create_directories(frames_dir);
  const std::filesystem::path pattern = frames_dir / "frame_%02d.jpg";

  const ProcessResult res = runProcess({
      "ffmpeg",
      "-y",
      "-v",
      "error",
      "-i",
      input_media.string(),
      "-vf",
      "fps=0.5,scale='min(768,iw)':-2",
      "-frames:v",
      std::to_string(max_frames),
      "-q:v",
      "4",
      pattern.string(),
  });
  if (res.exit_code != 0) {
    throw std::runtime_error("ffmpeg keyframe extraction failed (exit " +
                             std::to_string(res.exit_code) + "): " + res.stderr_text);
  }

  auto collectFrames = [&]() {
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(frames_dir)) {
      if (entry.is_regular_file() && entry.path().extension() == ".jpg") {
        files.push_back(entry.path());
      }
    }
    std::sort(files.begin(), files.end());
    return files;
  };

  std::vector<std::filesystem::path> frames = collectFrames();
  if (frames.empty()) {
    // Fallback for ultra-short clips (< 2 seconds): grab the first frame.
    const ProcessResult fallback = runProcess({
        "ffmpeg",
        "-y",
        "-v",
        "error",
        "-i",
        input_media.string(),
        "-vf",
        "scale='min(768,iw)':-2",
        "-frames:v",
        "1",
        "-q:v",
        "4",
        pattern.string(),
    });
    if (fallback.exit_code == 0) {
      frames = collectFrames();
    }
  }
  return frames;
}

std::filesystem::path convertToWhisperWav(const std::filesystem::path& input_media,
                                          const std::filesystem::path& out_wav) {
  const ProcessResult res = runProcess({
      "ffmpeg",
      "-y",
      "-v",
      "error",
      "-i",
      input_media.string(),
      "-ar",
      "16000",
      "-ac",
      "1",
      "-c:a",
      "pcm_s16le",
      out_wav.string(),
  });

  if (res.exit_code != 0) {
    throw std::runtime_error("ffmpeg conversion failed (exit " +
                             std::to_string(res.exit_code) + "): " + res.stderr_text);
  }
  if (!std::filesystem::exists(out_wav)) {
    throw std::runtime_error("ffmpeg did not produce output WAV: " + out_wav.string());
  }
  return out_wav;
}

std::vector<float> loadMono16kWav(const std::filesystem::path& wav_path) {
  std::ifstream in(wav_path, std::ios::binary | std::ios::ate);
  if (!in) {
    throw std::runtime_error("Cannot open WAV file: " + wav_path.string());
  }
  const std::streamsize file_size = in.tellg();
  if (file_size < 44) {
    throw std::runtime_error("WAV file too small to be valid RIFF/WAVE.");
  }
  in.seekg(0, std::ios::beg);

  std::vector<uint8_t> bytes(static_cast<std::size_t>(file_size));
  if (!in.read(reinterpret_cast<char*>(bytes.data()), file_size)) {
    throw std::runtime_error("Failed reading WAV file: " + wav_path.string());
  }

  if (std::memcmp(bytes.data(), "RIFF", 4) != 0 || std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
    throw std::runtime_error("Invalid RIFF/WAVE header in: " + wav_path.string());
  }

  bool has_fmt = false;
  bool has_data = false;
  uint16_t audio_format = 0;
  uint16_t channels = 0;
  uint32_t sample_rate = 0;
  uint16_t bits_per_sample = 0;
  std::size_t data_offset = 0;
  uint32_t data_size = 0;

  std::size_t offset = 12;
  while (offset + 8 <= bytes.size()) {
    const uint8_t* chunk_hdr = bytes.data() + offset;
    const uint32_t chunk_size = readLe32(chunk_hdr + 4);
    const std::size_t payload_offset = offset + 8;

    if (payload_offset + chunk_size > bytes.size()) {
      throw std::runtime_error("Truncated WAV chunk.");
    }

    if (std::memcmp(chunk_hdr, "fmt ", 4) == 0) {
      if (chunk_size < 16) {
        throw std::runtime_error("Invalid WAV fmt chunk size.");
      }
      const uint8_t* fmt = bytes.data() + payload_offset;
      audio_format = readLe16(fmt);
      channels = readLe16(fmt + 2);
      sample_rate = readLe32(fmt + 4);
      bits_per_sample = readLe16(fmt + 14);
      has_fmt = true;
    } else if (std::memcmp(chunk_hdr, "data", 4) == 0) {
      data_offset = payload_offset;
      data_size = chunk_size;
      has_data = true;
      break;
    }

    // RIFF chunks are word-aligned (even byte boundary)
    offset = payload_offset + chunk_size + (chunk_size & 1U);
  }

  if (!has_fmt || !has_data) {
    throw std::runtime_error("WAV file missing required fmt or data chunk.");
  }
  if (audio_format != 1 || channels != 1 || sample_rate != 16000 || bits_per_sample != 16) {
    throw std::runtime_error("Unsupported WAV format; expected 16kHz mono PCM16.");
  }

  const std::size_t sample_count = data_size / 2;
  std::vector<float> samples;
  samples.reserve(sample_count);

  for (std::size_t i = 0; i < sample_count; ++i) {
    const uint16_t u = readLe16(bytes.data() + data_offset + i * 2);
    const auto s = static_cast<int16_t>(u);
    samples.push_back(static_cast<float>(s) / 32768.0f);
  }
  return samples;
}

}  // namespace video2md
