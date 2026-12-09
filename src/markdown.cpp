#include "video2md/markdown.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace video2md {

std::string slugifyFilename(std::string_view title) {
  std::string slug;
  slug.reserve(title.size());
  bool prev_dash = false;

  for (const unsigned char uc : title) {
    if (std::isalnum(uc)) {
      slug.push_back(static_cast<char>(std::tolower(uc)));
      prev_dash = false;
    } else if (!prev_dash && !slug.empty()) {
      slug.push_back('-');
      prev_dash = true;
    }
  }
  while (!slug.empty() && slug.back() == '-') {
    slug.pop_back();
  }
  if (slug.empty()) {
    return "untitled-note";
  }
  if (slug.size() > 72) {
    slug.resize(72);
    while (!slug.empty() && slug.back() == '-') {
      slug.pop_back();
    }
  }
  return slug;
}

std::string escapeYamlScalar(std::string_view value) {
  std::string out;
  out.reserve(value.size() + 4);
  out.push_back('"');
  for (const char c : value) {
    if (c == '"' || c == '\\') {
      out.push_back('\\');
      out.push_back(c);
    } else if (c == '\n' || c == '\r') {
      out.push_back(' ');
    } else {
      out.push_back(c);
    }
  }
  out.push_back('"');
  return out;
}

std::string formatTimestamp(double seconds) {
  const long total = static_cast<long>(std::max(0.0, std::floor(seconds)));
  const long mins = total / 60;
  const long secs = total % 60;
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%02ld:%02ld", mins, secs);
  return std::string(buf);
}

std::string renderObsidianNote(const MediaMetadata& meta,
                               const std::vector<TranscriptSegment>& segments,
                               std::string_view summary_markdown,
                               std::string_view created_iso_date) {
  std::ostringstream md;
  md << "---\n";
  md << "title: " << escapeYamlScalar(meta.title.empty() ? "Untitled Media" : meta.title) << "\n";
  if (!meta.source_url.empty()) {
    md << "source: " << escapeYamlScalar(meta.source_url) << "\n";
  }
  if (!meta.author.empty()) {
    md << "author: " << escapeYamlScalar(meta.author) << "\n";
  }
  md << "created: " << created_iso_date << "\n";
  md << "tags: [video2md, video-note]\n";
  md << "---\n\n";

  md << "# " << (meta.title.empty() ? "Untitled Media" : meta.title) << "\n\n";

  if (!summary_markdown.empty()) {
    md << "## Summary\n\n" << summary_markdown << "\n\n";
  }

  md << "## Transcript\n\n";
  if (segments.empty()) {
    md << "_No speech segments detected._\n";
  } else {
    for (const auto& seg : segments) {
      md << "- **[" << formatTimestamp(seg.start_sec) << "]** " << seg.text << "\n";
    }
  }
  return md.str();
}

}  // namespace video2md
