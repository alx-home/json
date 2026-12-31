/* SPDX-License-Identifier: MIT */
#include "js/adapter/Diagnostic.hpp"

#include <utility>

namespace js::adapter {

namespace {

std::string
FormatMessage(std::string const& file, std::size_t line, std::string const& message) {
   return file + ":" + std::to_string(line) + ": " + message;
}

}  // namespace

ParseError::ParseError(std::string file, std::size_t line, std::string message)
   : std::runtime_error(FormatMessage(file, line, message))
   , file_(std::move(file))
   , line_(line) {}

}  // namespace js::adapter
