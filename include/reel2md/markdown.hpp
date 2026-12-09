#pragma once

#include "reel2md/media.hpp"
#include "reel2md/transcriber.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace reel2md {

std::string slugifyFilename(std::string_view title);
std::string escapeYamlScalar(std::string_view value);
std::string formatTimestamp(double seconds);
std::string renderObsidianNote(const MediaMetadata& meta,
                               const std::vector<TranscriptSegment>& segments,
                               std::string_view summary_markdown,
                               std::string_view created_iso_date);

}  // namespace reel2md
