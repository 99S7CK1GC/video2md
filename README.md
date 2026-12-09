# video2md

[![CI](https://github.com/99S7CK1GC/video2md/actions/workflows/ci.yml/badge.svg)](https://github.com/99S7CK1GC/video2md/actions/workflows/ci.yml)

Fast, modular **C++20** CLI tool that converts social/video URLs (Instagram Reels, YouTube, TikTok via `yt-dlp`) and local audio/video files (`ffmpeg`) into Obsidian-ready Markdown notes with linked **`whisper.cpp`** local transcription and optional **Gemini API** summarization (`libcurl`).

## Features

- **Zero-shell process execution** (`pipe` + `fork` + `execvp`) for `yt-dlp` and `ffmpeg`
- **Pure C++ RIFF/WAVE reader** converting 16 kHz mono PCM16 audio into `float` samples
- **Linked `whisper.cpp` backend** (enabled with `-DVIDEO2MD_ENABLE_WHISPER=ON`)
- **Obsidian Markdown output** with YAML frontmatter (`title`, `source`, `author`, `created`, `tags`), `[MM:SS]` transcript timestamps, and optional Gemini summary (`--summarize`)

## Requirements

- C++20 compiler (`g++` or `clang++`), `cmake >= 3.20`, `ninja`
- `libcurl`, `GTest`
- Runtime media tools: `ffmpeg`, `yt-dlp`

## Build

### 1. Core build (fast, runs tests & metadata/audio pipeline)

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

### 2. Full offline transcription build (fetches & links `whisper.cpp`)

```bash
cmake -S . -B build -G Ninja -DVIDEO2MD_ENABLE_WHISPER=ON
cmake --build build
```

Download a `whisper.cpp` GGML model (for example `ggml-base.bin`) into `models/`:

```bash
mkdir -p models
curl -L -o models/ggml-base.bin \
  https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base.bin
```

## Usage

```bash
# Transcribe an Instagram Reel directly into your Obsidian vault
./build/video2md "https://www.instagram.com/reel/EXAMPLE/" \
  --model models/ggml-base.bin \
  --vault ~/Obsidian/Inbox

# Transcribe a local MP4 and add an AI summary via Gemini
export GEMINI_API_KEY="your-key"
./build/video2md ./recording.mp4 \
  --model models/ggml-base.bin \
  --summarize \
  --out ./recording-note.md
```
