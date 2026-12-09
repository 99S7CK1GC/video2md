#pragma once

#include <string>
#include <vector>

namespace reel2md {

struct ProcessResult {
  int exit_code = -1;
  std::string stdout_text;
  std::string stderr_text;
};

ProcessResult runProcess(const std::vector<std::string>& args);

}  // namespace reel2md
