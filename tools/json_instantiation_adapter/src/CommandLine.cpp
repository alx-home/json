/* SPDX-License-Identifier: MIT */
#include "js/adapter/CommandLine.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace js::adapter {

namespace {

constexpr std::string_view OUTPUT_OPTION{"--output"};
constexpr std::string_view OUTPUT_PREFIX{"--output="};
constexpr std::string_view SHARDS_OPTION{"--shards"};
constexpr std::string_view SHARDS_PREFIX{"--shards="};
constexpr std::string_view ROOT_OPTION{"--root"};
constexpr std::string_view ROOT_PREFIX{"--root="};

}  // namespace

void
CommandLine::PrintUsage() {
   std::cerr << "usage: json_instantiation_adapter --output <file> [--shards <count>] "
                "[--root <dir>]... <source>...\n";
}

std::string
CommandLine::RequireValue(
  std::vector<std::string> const& arguments,
  std::size_t&                    index,
  std::string_view                option
) {
   if (index + 1 >= arguments.size()) {
      throw std::invalid_argument("missing value after " + std::string{option});
   }

   ++index;

   return arguments.at(index);
}

bool
CommandLine::TryParseOutput(
  Options&                        options,
  std::vector<std::string> const& arguments,
  std::size_t&                    index,
  std::string const&              argument
) {
   if (argument == OUTPUT_OPTION) {
      options.output_path_ = RequireValue(arguments, index, OUTPUT_OPTION);

      return true;
   }

   if (argument.starts_with(OUTPUT_PREFIX)) {
      options.output_path_ = argument.substr(OUTPUT_PREFIX.size());

      return true;
   }

   return false;
}

bool
CommandLine::TryParseShards(
  Options&                        options,
  std::vector<std::string> const& arguments,
  std::size_t&                    index,
  std::string const&              argument
) {
   std::string value{};
   if (argument == SHARDS_OPTION) {
      value = RequireValue(arguments, index, SHARDS_OPTION);
   } else if (argument.starts_with(SHARDS_PREFIX)) {
      value = argument.substr(SHARDS_PREFIX.size());
   } else {
      return false;
   }

   std::size_t     consumed = 0;
   long long const parsed   = std::stoll(value, &consumed);
   if (parsed <= 0 || consumed != value.size()) {
      throw std::invalid_argument("invalid shard count: " + value);
   }

   options.shard_count_ = static_cast<std::size_t>(parsed);

   return true;
}

bool
CommandLine::TryParseRoot(
  Options&                        options,
  std::vector<std::string> const& arguments,
  std::size_t&                    index,
  std::string const&              argument
) {
   if (argument == ROOT_OPTION) {
      options.include_roots_.push_back(RequireValue(arguments, index, ROOT_OPTION));

      return true;
   }

   if (argument.starts_with(ROOT_PREFIX)) {
      options.include_roots_.emplace_back(argument.substr(ROOT_PREFIX.size()));

      return true;
   }

   return false;
}

CommandLine::Options
CommandLine::ParseArguments(std::vector<std::string> const& arguments) {
   Options options{};
   for (std::size_t index = 1; index < arguments.size(); ++index) {
      std::string const& argument = arguments.at(index);
      if (
        TryParseOutput(options, arguments, index, argument)
        || TryParseShards(options, arguments, index, argument)
        || TryParseRoot(options, arguments, index, argument)
      ) {
         continue;
      }

      if (argument == "--help" || argument == "-h") {
         options.show_help_ = true;

         continue;
      }

      if (argument.starts_with('-') && !argument.empty()) {
         throw std::invalid_argument("unknown option: " + argument);
      }

      options.input_files_.push_back(argument);
   }

   return options;
}

CommandLine::Options
CommandLine::Parse(int argc, char** argv) {
   auto const raw = std::span<char*>{argv, static_cast<std::size_t>(std::max(argc, 0))};
   std::vector<std::string> arguments{};
   arguments.reserve(raw.size());
   for (char* argument : raw) {
      if (argument != nullptr) {
         arguments.emplace_back(argument);
      }
   }

   return ParseArguments(arguments);
}

}  // namespace js::adapter
