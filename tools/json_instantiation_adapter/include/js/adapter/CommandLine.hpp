/*
 * SPDX-License-Identifier: (MIT License)
 * Copyright © 2024 Alexandre GARCIN
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and
 * associated documentation files (the "Software"), to deal in the Software without restriction,
 * including without limitation the rights to use, copy, modify, merge, publish, distribute,
 * sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all copies or
 * substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 * BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 * DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace js::adapter {

/** Parsed command-line options for the JSON instantiation adapter. */
class CommandLine {
public:
   /** Command-line option values. */
   struct Options {
      /** Output path prefix or single generated translation unit path. */
      std::string output_path_;
      /** Number of generated translation units; zero keeps single-file output. */
      std::size_t shard_count_ = 0;
      /** Roots used to shorten generated include paths. */
      std::vector<std::string> include_roots_;
      /** Input C++ source files to scan. */
      std::vector<std::string> input_files_;
      /** Whether help output was requested. */
      bool show_help_ = false;
   };

   /** Parse command-line arguments.
    *
    * @param argc Argument count.
    * @param argv Argument vector.
    *
    * @return Parsed options. */
   static Options Parse(int argc, char** argv);

   /** Write usage information to standard error. */
   static void PrintUsage();

private:
   /** Parse arguments that have already been converted to strings.
    *
    * @param arguments Command-line arguments, including the executable name.
    *
    * @return Parsed options. */
   [[nodiscard]] static Options ParseArguments(std::vector<std::string> const& arguments);
   /** Read the value following an option.
    *
    * @param arguments Command-line arguments.
    * @param index Index of the option being parsed.
    * @param option Option spelling.
    *
    * @return Option value. */
   [[nodiscard]] static std::string RequireValue(
     std::vector<std::string> const& arguments,
     std::size_t&                    index,
     std::string_view                option
   );
   /** Parse the --output option.
    *
    * @param options Destination options.
    * @param arguments Command-line arguments.
    * @param index Index of the current argument.
    * @param argument Current argument.
    *
    * @return Whether the argument was consumed. */
   static bool TryParseOutput(
     Options&                        options,
     std::vector<std::string> const& arguments,
     std::size_t&                    index,
     std::string const&              argument
   );
   /** Parse the --shards option.
    *
    * @param options Destination options.
    * @param arguments Command-line arguments.
    * @param index Index of the current argument.
    * @param argument Current argument.
    *
    * @return Whether the argument was consumed. */
   static bool TryParseShards(
     Options&                        options,
     std::vector<std::string> const& arguments,
     std::size_t&                    index,
     std::string const&              argument
   );
   /** Parse the --root option.
    *
    * @param options Destination options.
    * @param arguments Command-line arguments.
    * @param index Index of the current argument.
    * @param argument Current argument.
    *
    * @return Whether the argument was consumed. */
   static bool TryParseRoot(
     Options&                        options,
     std::vector<std::string> const& arguments,
     std::size_t&                    index,
     std::string const&              argument
   );
};

}  // namespace js::adapter
