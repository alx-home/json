/* SPDX-License-Identifier: MIT */
#include "js/adapter/Application.hpp"

#include "js/adapter/CommandLine.hpp"
#include "js/adapter/Diagnostic.hpp"
#include "js/adapter/Generator.hpp"
#include "js/adapter/IncludeScanner.hpp"
#include "js/adapter/Parser.hpp"
#include "js/adapter/Registration.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace js::adapter {

namespace {

std::string
ReadFile(std::string const& path) {
   std::ifstream stream(path, std::ios::binary);
   if (!stream) {
      throw std::runtime_error(path + ": unable to open input file");
   }

   std::ostringstream buffer{};
   buffer << stream.rdbuf();

   return buffer.str();
}

std::string
ReadOptionalFile(std::string const& path) {
   std::ifstream stream(path, std::ios::binary);
   if (!stream) {
      return {};
   }

   std::ostringstream buffer{};
   buffer << stream.rdbuf();

   return buffer.str();
}

void
WriteIfChanged(std::string const& path, std::string const& content) {
   // Keep the existing file (and its timestamp) so build systems never recompile unchanged output.
   if (ReadOptionalFile(path) == content) {
      return;
   }

   std::ofstream stream(path, std::ios::binary | std::ios::trunc);
   if (!stream) {
      throw std::runtime_error(path + ": unable to write generated file");
   }

   stream << content;
   if (!stream) {
      throw std::runtime_error(path + ": failed while writing generated file");
   }
}

int
Execute(CommandLine::Options const& options) {
   if (options.show_help_) {
      CommandLine::PrintUsage();

      return 0;
   }

   if (options.output_path_.empty() || options.input_files_.empty()) {
      CommandLine::PrintUsage();

      return 2;
   }

   IncludeScanner            scanner{options.include_roots_};
   std::vector<Registration> registrations{};
   for (std::string const& input : options.input_files_) {
      std::vector<std::string> const files = scanner.Collect(input);
      for (std::string const& file : files) {
         Parser                    parser{file, ReadFile(file)};
         std::vector<Registration> parsed = parser.Parse();
         registrations.insert(
           registrations.end(),
           std::make_move_iterator(parsed.begin()),
           std::make_move_iterator(parsed.end())
         );
      }
   }

   Generator const generator{options.include_roots_};
   if (options.shard_count_ == 0) {
      WriteIfChanged(options.output_path_, generator.Render(registrations));

      return 0;
   }

   std::string const stem =
     std::filesystem::path{options.output_path_}.replace_extension().string();
   for (std::size_t shard = 0; shard < options.shard_count_; ++shard) {
      std::string const path = stem + "_part" + std::to_string(shard) + ".cpp";
      WriteIfChanged(path, generator.RenderShard(registrations, shard, options.shard_count_));
   }

   return 0;
}

}  // namespace

int
Application::Run(int argc, char** argv) const {
   try {
      return Execute(CommandLine::Parse(argc, argv));
   } catch (ParseError const& error) {
      std::cerr << error.what() << "\n";

      return 1;
   } catch (std::exception const& error) {
      std::cerr << "json instantiation adapter: " << error.what() << "\n";

      return 1;
   }
}

}  // namespace js::adapter
