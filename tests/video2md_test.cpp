#include "video2md/cli.hpp"
#include "video2md/markdown.hpp"
#include "video2md/media.hpp"
#include "video2md/process.hpp"
#include "video2md/summarizer.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

void writeLe16(std::ofstream& out, uint16_t v) {
  const char b[2] = {static_cast<char>(v & 0xFFU), static_cast<char>((v >> 8U) & 0xFFU)};
  out.write(b, 2);
}

void writeLe32(std::ofstream& out, uint32_t v) {
  const char b[4] = {
      static_cast<char>(v & 0xFFU),
      static_cast<char>((v >> 8U) & 0xFFU),
      static_cast<char>((v >> 16U) & 0xFFU),
      static_cast<char>((v >> 24U) & 0xFFU),
  };
  out.write(b, 4);
}

TEST(CliTests, ParsesValidArgumentsAndDefaults) {
  char arg0[] = "video2md";
  char arg1[] = "https://www.instagram.com/reel/abc123/";
  char arg2[] = "--vault";
  char arg3[] = "/tmp/vault";
  char arg4[] = "-l";
  char arg5[] = "en";
  char arg6[] = "--summarize";
  char arg7[] = "--cookies-from-browser";
  char arg8[] = "brave";
  char arg9[] = "--verbose";
  char arg10[] = "--vision";
  char arg11[] = "--max-frames";
  char arg12[] = "4";
  char* argv[] = {arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10, arg11, arg12};

  const auto opts = video2md::parseCliArgs(13, argv);
  EXPECT_EQ(opts.input, "https://www.instagram.com/reel/abc123/");
  EXPECT_EQ(opts.vault_dir, std::filesystem::path("/tmp/vault"));
  EXPECT_EQ(opts.language, "en");
  EXPECT_TRUE(opts.summarize);
  EXPECT_EQ(opts.cookies_from_browser, "brave");
  EXPECT_TRUE(opts.verbose);
  EXPECT_TRUE(opts.vision);
  EXPECT_EQ(opts.max_frames, 4);
  EXPECT_EQ(opts.gemini_model, "gemini-3.5-flash-lite");
}

TEST(CliTests, ParsesVersionFlagWithoutInput) {
  char arg0[] = "video2md";
  char arg1[] = "--version";
  char* argv[] = {arg0, arg1};

  const auto opts = video2md::parseCliArgs(2, argv);
  EXPECT_TRUE(opts.show_version);
}

TEST(CliTests, ThrowsOnMissingFlagValue) {
  char arg0[] = "video2md";
  char arg1[] = "video.mp4";
  char arg2[] = "--out";
  char* argv[] = {arg0, arg1, arg2};

  EXPECT_THROW(video2md::parseCliArgs(3, argv), std::invalid_argument);
}

TEST(CliTests, DetectsUrlsVsLocalPaths) {
  EXPECT_TRUE(video2md::isUrl("https://www.instagram.com/reel/xyz"));
  EXPECT_TRUE(video2md::isUrl("http://youtu.be/123"));
  EXPECT_FALSE(video2md::isUrl("/home/ayoub/video.mp4"));
  EXPECT_FALSE(video2md::isUrl("clip.wav"));
}

TEST(MarkdownTests, SlugifiesAndEscapesFrontmatter) {
  EXPECT_EQ(video2md::slugifyFilename("  FPGA & STM32: Motor Control!  "),
            "fpga-stm32-motor-control");
  EXPECT_EQ(video2md::slugifyFilename("..."), "untitled-note");
  EXPECT_EQ(video2md::escapeYamlScalar("Quote \"here\"\\there"), "\"Quote \\\"here\\\"\\\\there\"");
  EXPECT_EQ(video2md::formatTimestamp(0.0), "00:00");
  EXPECT_EQ(video2md::formatTimestamp(125.9), "02:05");
}

TEST(MarkdownTests, RendersObsidianNoteStructure) {
  video2md::MediaMetadata meta;
  meta.title = "ESP32 PWM Guide";
  meta.source_url = "https://example.com/reel";
  meta.author = "BREEZE";

  std::vector<video2md::TranscriptSegment> segs = {
      {1.2, 4.5, "Configure timer channel zero."},
      {65.0, 70.0, "Verify duty cycle on the scope."},
  };

  const std::string md =
      video2md::renderObsidianNote(meta, segs, "- Use 20 kHz carrier.", "2026-12-09");
  EXPECT_NE(md.find("title: \"ESP32 PWM Guide\""), std::string::npos);
  EXPECT_NE(md.find("tags: [video2md, video-note]"), std::string::npos);
  EXPECT_NE(md.find("## Summary\n\n- Use 20 kHz carrier."), std::string::npos);
  EXPECT_NE(md.find("- **[00:01]** Configure timer channel zero."), std::string::npos);
  EXPECT_NE(md.find("- **[01:05]** Verify duty cycle on the scope."), std::string::npos);
}

TEST(MediaTests, LoadsMono16kWavIntoNormalizedFloats) {
  const std::filesystem::path wav =
      std::filesystem::temp_directory_path() / "video2md_unit_test.wav";
  {
    std::ofstream out(wav, std::ios::binary);
    ASSERT_TRUE(out.is_open());
    const uint32_t data_bytes = 6;  // 3 samples * 2 bytes
    out.write("RIFF", 4);
    writeLe32(out, 36 + data_bytes);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    writeLe32(out, 16);
    writeLe16(out, 1);      // PCM
    writeLe16(out, 1);      // Mono
    writeLe32(out, 16000);  // 16kHz
    writeLe32(out, 32000);  // ByteRate
    writeLe16(out, 2);      // BlockAlign
    writeLe16(out, 16);     // BitsPerSample
    out.write("data", 4);
    writeLe32(out, data_bytes);
    writeLe16(out, 0);
    writeLe16(out, 16384);
    writeLe16(out, static_cast<uint16_t>(static_cast<int16_t>(-32768)));
  }

  const std::vector<float> samples = video2md::loadMono16kWav(wav);
  std::filesystem::remove(wav);

  ASSERT_EQ(samples.size(), 3U);
  EXPECT_NEAR(samples[0], 0.0f, 1e-6f);
  EXPECT_NEAR(samples[1], 0.5f, 1e-5f);
  EXPECT_NEAR(samples[2], -1.0f, 1e-6f);
}

TEST(SummarizerTests, EscapesJsonAndExtractsGeminiText) {
  EXPECT_EQ(video2md::escapeJson("line1\n\"quoted\""), "line1\\n\\\"quoted\\\"");
  const std::string fake_resp =
      R"({"candidates":[{"content":{"parts":[{"text":"Internal reasoning","thought":true},{"text":"## Key Takeaways\n- Caf\u00e9 \u0645\u0631\u062d\u0628\u0627"}]}}]})";
  EXPECT_EQ(video2md::extractGeminiReplyText(fake_resp), "## Key Takeaways\n- Café مرحبا");
}

TEST(SummarizerTests, EncodesBase64Rfc4648Vectors) {
  const std::vector<uint8_t> empty;
  const std::vector<uint8_t> f = {'f'};
  const std::vector<uint8_t> fo = {'f', 'o'};
  const std::vector<uint8_t> foo = {'f', 'o', 'o'};
  const std::vector<uint8_t> foobar = {'f', 'o', 'o', 'b', 'a', 'r'};
  EXPECT_EQ(video2md::base64Encode(empty), "");
  EXPECT_EQ(video2md::base64Encode(f), "Zg==");
  EXPECT_EQ(video2md::base64Encode(fo), "Zm8=");
  EXPECT_EQ(video2md::base64Encode(foo), "Zm9v");
  EXPECT_EQ(video2md::base64Encode(foobar), "Zm9vYmFy");
}

TEST(ProcessTests, ExecutesSubprocessWithoutShell) {
  const auto res = video2md::runProcess({"echo", "hello-video2md"});
  EXPECT_EQ(res.exit_code, 0);
  EXPECT_NE(res.stdout_text.find("hello-video2md"), std::string::npos);
}

}  // namespace
