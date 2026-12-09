#include "video2md/process.hpp"

#include <cerrno>
#include <cstring>
#include <poll.h>
#include <stdexcept>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace video2md {
namespace {

class UniqueFd {
 public:
  UniqueFd() = default;
  explicit UniqueFd(int fd) : m_fd(fd) {}
  ~UniqueFd() { reset(); }

  UniqueFd(const UniqueFd&) = delete;
  UniqueFd& operator=(const UniqueFd&) = delete;

  UniqueFd(UniqueFd&& other) noexcept : m_fd(other.m_fd) { other.m_fd = -1; }
  UniqueFd& operator=(UniqueFd&& other) noexcept {
    if (this != &other) {
      reset();
      m_fd = other.m_fd;
      other.m_fd = -1;
    }
    return *this;
  }

  [[nodiscard]] int get() const noexcept { return m_fd; }
  [[nodiscard]] bool valid() const noexcept { return m_fd >= 0; }

  void reset(int new_fd = -1) noexcept {
    if (m_fd >= 0) {
      ::close(m_fd);
    }
    m_fd = new_fd;
  }

 private:
  int m_fd = -1;
};

void drainPipe(int fd, std::string& out, bool& eof) {
  char buf[4096];
  const ssize_t n = ::read(fd, buf, sizeof(buf));
  if (n > 0) {
    out.append(buf, static_cast<std::size_t>(n));
  } else if (n == 0) {
    eof = true;
  } else if (errno != EINTR && errno != EAGAIN) {
    eof = true;
  }
}

}  // namespace

ProcessResult runProcess(const std::vector<std::string>& args) {
  if (args.empty()) {
    throw std::invalid_argument("runProcess requires at least one argument.");
  }

  int stdout_fds[2] = {-1, -1};
  int stderr_fds[2] = {-1, -1};
  if (::pipe(stdout_fds) != 0) {
    throw std::runtime_error("Failed to create stdout pipe: " + std::string(std::strerror(errno)));
  }
  UniqueFd out_read(stdout_fds[0]);
  UniqueFd out_write(stdout_fds[1]);

  if (::pipe(stderr_fds) != 0) {
    throw std::runtime_error("Failed to create stderr pipe: " + std::string(std::strerror(errno)));
  }
  UniqueFd err_read(stderr_fds[0]);
  UniqueFd err_write(stderr_fds[1]);

  const pid_t pid = ::fork();
  if (pid < 0) {
    throw std::runtime_error("fork() failed: " + std::string(std::strerror(errno)));
  }

  if (pid == 0) {
    ::dup2(out_write.get(), STDOUT_FILENO);
    ::dup2(err_write.get(), STDERR_FILENO);
    out_read.reset();
    out_write.reset();
    err_read.reset();
    err_write.reset();

    std::vector<char*> c_args;
    c_args.reserve(args.size() + 1);
    for (const auto& s : args) {
      c_args.push_back(const_cast<char*>(s.c_str()));
    }
    c_args.push_back(nullptr);

    ::execvp(c_args[0], c_args.data());
    _exit(127);
  }

  out_write.reset();
  err_write.reset();

  ProcessResult result;
  bool out_eof = false;
  bool err_eof = false;

  while (!out_eof || !err_eof) {
    struct pollfd pfds[2]{};
    nfds_t count = 0;
    if (!out_eof) {
      pfds[count++] = {out_read.get(), POLLIN, 0};
    }
    if (!err_eof) {
      pfds[count++] = {err_read.get(), POLLIN, 0};
    }

    const int rc = ::poll(pfds, count, -1);
    if (rc < 0) {
      if (errno == EINTR) {
        continue;
      }
      break;
    }

    for (nfds_t i = 0; i < count; ++i) {
      if (pfds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
        if (pfds[i].fd == out_read.get()) {
          drainPipe(out_read.get(), result.stdout_text, out_eof);
        } else if (pfds[i].fd == err_read.get()) {
          drainPipe(err_read.get(), result.stderr_text, err_eof);
        }
      }
    }
  }

  int status = 0;
  while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {
  }
  if (WIFEXITED(status)) {
    result.exit_code = WEXITSTATUS(status);
  } else if (WIFSIGNALED(status)) {
    result.exit_code = 128 + WTERMSIG(status);
  } else {
    result.exit_code = -1;
  }
  return result;
}

}  // namespace video2md
