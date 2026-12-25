// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_TEST_SUPPORT_H
#define FCITX5_INPUT_COUNTER_TEST_SUPPORT_H

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

namespace inputcounter::test {

inline void require(bool condition, const char *message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

class TemporaryDirectory final {
public:
  TemporaryDirectory() {
    auto pattern = (std::filesystem::temp_directory_path() /
                    "fcitx5-input-counter-test-XXXXXX")
                       .string();
    require(::mkdtemp(pattern.data()) != nullptr,
            "could not create temporary test directory");
    path_ = pattern;
  }

  ~TemporaryDirectory() {
    std::error_code error;
    std::filesystem::remove_all(path_, error);
  }

  TemporaryDirectory(const TemporaryDirectory &) = delete;
  TemporaryDirectory &operator=(const TemporaryDirectory &) = delete;

  const std::filesystem::path &path() const { return path_; }
  std::string databasePath() const { return (path_ / "stats.db").string(); }

private:
  std::filesystem::path path_;
};

}

#endif
