#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace nexussim::core {

class EngineError : public std::runtime_error {
public:
  EngineError(std::string code, std::string message)
      : std::runtime_error(message),
        code_(std::move(code)),
        message_(std::move(message)) {}

  const std::string& code() const noexcept { return code_; }
  const std::string& message() const noexcept { return message_; }

private:
  std::string code_;
  std::string message_;
};

} // namespace nexussim::core
