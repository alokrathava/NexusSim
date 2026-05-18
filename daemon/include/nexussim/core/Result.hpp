#pragma once

#include <string>
#include <utility>
#include <variant>

namespace nexussim::core {

struct ErrorInfo {
  std::string code;
  std::string message;
};

template <typename T>
class Result {
public:
  static Result<T> ok(T value) {
    return Result<T>(std::move(value));
  }

  static Result<T> err(std::string code, std::string message) {
    return Result<T>(ErrorInfo{std::move(code), std::move(message)});
  }

  bool isOk() const noexcept { return std::holds_alternative<T>(state_); }
  bool isErr() const noexcept { return !isOk(); }

  const T& value() const { return std::get<T>(state_); }
  T& value() { return std::get<T>(state_); }

  const ErrorInfo& error() const { return std::get<ErrorInfo>(state_); }

private:
  explicit Result(T value) : state_(std::move(value)) {}
  explicit Result(ErrorInfo error) : state_(std::move(error)) {}

  std::variant<T, ErrorInfo> state_;
};

} // namespace nexussim::core
