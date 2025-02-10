#pragma once

#include <stdexcept>
#include <string>

namespace firn {

/// Input that cannot be understood: a pit file, a station record or a value on the command line.
/// When the input came from a file the error carries the line it was read from.
class InputError : public std::runtime_error {
  public:
    explicit InputError(const std::string& message, int line = 0)
        : std::runtime_error(line > 0 ? "line " + std::to_string(line) + ": " + message : message),
          line_(line) {}

    /// The line the input came from, or 0 when it did not come from a file.
    int line() const noexcept { return line_; }

  private:
    int line_;
};

}  // namespace firn
