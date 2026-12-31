/* SPDX-License-Identifier: MIT */
#include "js/adapter/IncludeScanner.hpp"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace js::adapter {

namespace {

[[nodiscard]] std::string_view
Trim(std::string_view text) noexcept {
   while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
      text.remove_prefix(1);
   }

   while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
      text.remove_suffix(1);
   }

   return text;
}

struct IncludeDirective {
   std::string include_;
   bool        quoted_ = false;
};

[[nodiscard]] std::string_view
ParseIncludeName(std::string_view line, bool& quoted) {
   if (line.empty() || (line.front() != '"' && line.front() != '<')) {
      return {};
   }

   quoted             = line.front() == '"';
   char const closing = quoted ? '"' : '>';
   line.remove_prefix(1);
   std::size_t const end = line.find(closing);
   if (end == std::string_view::npos || end == 0) {
      return {};
   }

   return line.substr(0, end);
}

[[nodiscard]] bool
IsIncludeDirective(std::string_view line, IncludeDirective& directive) {
   line = Trim(line);
   if (line.empty() || line.front() != '#') {
      return false;
   }

   line.remove_prefix(1);
   line = Trim(line);
   if (!line.starts_with("include")) {
      return false;
   }

   line.remove_prefix(std::string_view{"include"}.size());
   if (line.empty() || std::isspace(static_cast<unsigned char>(line.front())) == 0) {
      return false;
   }

   std::string_view const name = ParseIncludeName(Trim(line), directive.quoted_);
   if (name.empty()) {
      return false;
   }

   directive.include_.assign(name);

   return true;
}

[[nodiscard]] bool
StartsWithParent(std::string const& value) noexcept {
   return value == ".." || value.starts_with("../") || value.starts_with("..\\");
}

}  // namespace

IncludeScanner::IncludeScanner(std::vector<std::string> include_roots)
   : include_roots_(std::move(include_roots)) {}

std::vector<std::string>
IncludeScanner::ParseIncludes(std::filesystem::path const& path) {
   std::ifstream stream(path, std::ios::binary);
   if (!stream) {
      return {};
   }

   std::vector<std::string> includes{};
   std::string              line{};
   bool                     in_block_comment = false;
   while (std::getline(stream, line)) {
      if (in_block_comment) {
         std::size_t const end = line.find("*/");
         if (end == std::string::npos) {
            continue;
         }

         line.erase(0, end + 2);
         in_block_comment = false;
      }

      std::size_t const block = line.find("/*");
      if (block != std::string::npos && line.find("*/", block + 2) == std::string::npos) {
         in_block_comment = true;
         line.erase(block);
      }

      std::size_t const comment = line.find("//");
      if (comment != std::string::npos) {
         line.erase(comment);
      }

      IncludeDirective directive{};
      if (IsIncludeDirective(line, directive)) {
         includes.push_back(std::move(directive.include_));
      }
   }

   return includes;
}

bool
IncludeScanner::IsWithinRoots(std::filesystem::path const& path) const {
   if (include_roots_.empty()) {
      return true;
   }

   std::error_code error{};
   for (std::string const& root_text : include_roots_) {
      std::filesystem::path const root =
        std::filesystem::absolute(std::filesystem::path{root_text}, error).lexically_normal();
      if (error) {
         error.clear();

         continue;
      }

      std::filesystem::path const relative = std::filesystem::relative(path, root, error);
      if (!error && !relative.empty() && !StartsWithParent(relative.generic_string())) {
         return true;
      }

      error.clear();
   }

   return false;
}

std::filesystem::path
IncludeScanner::ResolveInclude(
  std::filesystem::path const& including,
  std::string const&           include,
  bool                         quoted
) const {
   std::error_code                    error{};
   std::vector<std::filesystem::path> candidates{};
   if (quoted) {
      candidates.push_back(including.parent_path() / include);
   }

   for (std::string const& root : include_roots_) {
      candidates.push_back(std::filesystem::path{root} / include);
   }

   for (std::filesystem::path const& candidate : candidates) {
      std::filesystem::path const absolute =
        std::filesystem::absolute(candidate, error).lexically_normal();
      if (error) {
         error.clear();

         continue;
      }

      if (std::filesystem::is_regular_file(absolute, error) && !error && IsWithinRoots(absolute)) {
         return absolute;
      }

      error.clear();
   }

   return {};
}

void
IncludeScanner::Visit(
  std::filesystem::path const& path,
  std::set<std::string>&       visited,
  std::vector<std::string>&    files
) const {
   std::error_code             error{};
   std::filesystem::path const normalized =
     std::filesystem::weakly_canonical(path, error).lexically_normal();
   if (error || normalized.empty()) {
      return;
   }

   std::string const key = normalized.generic_string();
   if (!visited.insert(key).second) {
      return;
   }

   files.push_back(normalized.string());
   for (std::string const& include : ParseIncludes(normalized)) {
      bool const                  quoted   = !include.starts_with('<');
      std::filesystem::path const resolved = ResolveInclude(normalized, include, quoted);
      if (!resolved.empty()) {
         Visit(resolved, visited, files);
      }
   }
}

std::vector<std::string>
IncludeScanner::Collect(std::string const& input) const {
   std::set<std::string>    visited{};
   std::vector<std::string> files{};
   Visit(std::filesystem::path{input}, visited, files);

   return files;
}

}  // namespace js::adapter
