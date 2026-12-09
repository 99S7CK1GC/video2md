#include "video2md/cli.hpp"

#include <sstream>
#include <stdexcept>

namespace video2md {

bool isUrl(std::string_view input) {
  return input.starts_with("http://") || input.starts_with("https://");
}

std::string usageText() {
  std::ostringstream os;
  os << "Usage:\n"
     << "  video2md <url-or-media-file> [options]\n\n"
     << "Options:\n"
     << "  -o, --out <file.md>         Write Markdown note to this exact file\n"
     << "      --vault <dir>           Write <slug>.md inside an Obsidian vault folder\n"
     << "  -m, --model <ggml.bin>      Path to whisper.cpp GGML model weights\n"
     << "  -l, --lang <code>           Language hint (default: auto)\n"
     << "      --summarize             Generate Obsidian summary via Gemini API\n"
     << "      --vision                Extract video keyframes and analyze visuals with Gemini Vision\n"
     << "      --max-frames <n>        Max keyframes for --vision (1-12, default: 6)\n"
     << "      --gemini-key <key>      Gemini API key (or set GEMINI_API_KEY env var)\n"
     << "      --gemini-model <name>   Gemini model (default: gemini-3.5-flash-lite)\n"
     << "      --cookies-from-browser <browser>  Pass browser cookies to yt-dlp (e.g. brave, chrome)\n"
     << "      --keep-temp             Keep temporary downloaded/WAV files\n"
     << "  -v, --verbose               Show whisper.cpp model and inference logs\n"
     << "  -V, --version               Print version and exit\n"
     << "  -h, --help                  Show this help message\n";
  return os.str();
}

CliOptions parseCliArgs(int argc, char** argv) {
  CliOptions opts;
  auto requireValue = [&](int& idx, std::string_view flag) -> std::string {
    if (idx + 1 >= argc) {
      throw std::invalid_argument("Missing value for flag: " + std::string(flag));
    }
    return std::string(argv[++idx]);
  };

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "-h" || arg == "--help") {
      opts.show_help = true;
      return opts;
    }
    if (arg == "-V" || arg == "--version") {
      opts.show_version = true;
      return opts;
    }
    if (arg == "-o" || arg == "--out") {
      opts.output_path = requireValue(i, arg);
    } else if (arg == "--vault") {
      opts.vault_dir = requireValue(i, arg);
    } else if (arg == "-m" || arg == "--model") {
      opts.model_path = requireValue(i, arg);
    } else if (arg == "-l" || arg == "--lang") {
      opts.language = requireValue(i, arg);
    } else if (arg == "--summarize") {
      opts.summarize = true;
    } else if (arg == "--vision") {
      opts.vision = true;
    } else if (arg == "--max-frames") {
      const std::string raw = requireValue(i, arg);
      int val = 0;
      try {
        val = std::stoi(raw);
      } catch (...) {
        throw std::invalid_argument("Invalid --max-frames value: " + raw);
      }
      if (val < 1 || val > 12) {
        throw std::invalid_argument("--max-frames must be between 1 and 12.");
      }
      opts.max_frames = val;
    } else if (arg == "--gemini-key") {
      opts.gemini_api_key = requireValue(i, arg);
    } else if (arg == "--gemini-model") {
      opts.gemini_model = requireValue(i, arg);
    } else if (arg == "--cookies-from-browser") {
      opts.cookies_from_browser = requireValue(i, arg);
    } else if (arg == "--keep-temp") {
      opts.keep_temp = true;
    } else if (arg == "-v" || arg == "--verbose") {
      opts.verbose = true;
    } else if (arg.starts_with('-')) {
      throw std::invalid_argument("Unknown option: " + std::string(arg));
    } else if (opts.input.empty()) {
      opts.input = std::string(arg);
    } else {
      throw std::invalid_argument("Unexpected positional argument: " + std::string(arg));
    }
  }

  if (!opts.show_help && !opts.show_version && opts.input.empty()) {
    throw std::invalid_argument("Missing input URL or media file path.");
  }
  return opts;
}

}  // namespace video2md
