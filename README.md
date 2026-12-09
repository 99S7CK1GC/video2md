# video2md

[![CI](https://github.com/99S7CK1GC/video2md/actions/workflows/ci.yml/badge.svg)](https://github.com/99S7CK1GC/video2md/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)
![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)

Fast, modular **C++20** CLI tool that turns social/video URLs (Instagram Reels, YouTube, TikTok via `yt-dlp`) and local audio/video files (`ffmpeg`) into Obsidian-ready Markdown notes with linked **`whisper.cpp`** local transcription and optional **Gemini API** summarization (`libcurl`).

## Pipeline

```text
URL / Local Media ──▶ yt-dlp (optional + browser cookies)
                         │
                         ▼
                    ffmpeg (16 kHz mono PCM16 WAV)
                         │
                         ▼
               Pure-C++ RIFF/WAVE Decoder (float32 PCM)
                         │
                         ▼
               whisper.cpp (linked C++ inference)
                         │
                         ├──▶ [optional] Gemini API summary (libcurl)
                         ▼
               Obsidian Markdown (.md + YAML frontmatter)
```

## Features

- **Zero-shell process execution** (`pipe` + `fork` + `execvp` + `poll`) for `yt-dlp` and `ffmpeg`
- **Pure C++ RIFF/WAVE reader** normalizing 16 kHz mono PCM16 audio into `float` samples
- **Linked `whisper.cpp` backend** (`-DVIDEO2MD_ENABLE_WHISPER=ON`) with quiet logs by default (`--verbose` to inspect)
- **Multimodal `--vision` analysis**: samples keyframes via `ffmpeg` and reads on-screen text, visuals, and scenes with Gemini Vision
- **Browser cookies passthrough** (`--cookies-from-browser brave`) for authenticated Reels/videos
- **Obsidian Markdown output** with YAML frontmatter, `[MM:SS]` timestamps, and optional Unicode/thought-safe Gemini summary with automatic `503`/`429` model fallback

## Requirements

- C++20 compiler (`g++` or `clang++`), `cmake >= 3.20`, `ninja`
- `libcurl`, `GTest`
- Runtime media tools: `ffmpeg`, `yt-dlp`

## Build & Install

### 1. Core build (fast, runs tests & audio pipeline)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### 2. Full offline transcription build (fetches & links `whisper.cpp`)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVIDEO2MD_ENABLE_WHISPER=ON
cmake --build build
cmake --install build --prefix ~/.local
```

Download a `whisper.cpp` GGML model (for example `ggml-tiny.en.bin` or `ggml-base.bin`) into `models/`:

```bash
mkdir -p models
curl -fL -o models/ggml-tiny.en.bin \
  https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-tiny.en.bin
```

## Usage

```bash
# Transcribe an Instagram Reel directly into your Obsidian vault
video2md "https://www.instagram.com/reel/EXAMPLE/" \
  --cookies-from-browser brave \
  --model models/ggml-tiny.en.bin \
  --vault ~/Obsidian/Inbox

# Transcribe a local file and analyze visuals + audio with Gemini Vision
export GEMINI_API_KEY="your-key"
video2md ./recording.mp4 \
  --model models/ggml-tiny.en.bin \
  --vision \
  --max-frames 6 \
  --out ./recording-note.md
```

## Example Output (`jfk.wav`)

```markdown
---
title: "jfk"
source: "/path/to/samples/jfk.wav"
created: 2026-12-09
tags: [video2md, video-note]
---

# jfk

## Transcript

- **[00:00]** And so my fellow Americans ask not what your country can do for you
- **[00:08]** ask what you can do for your country.
```
