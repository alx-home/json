/* SPDX-License-Identifier: MIT */
#include "js/adapter/IncludeResolver.hpp"

#include <filesystem>
#include <utility>

namespace js::adapter {

IncludeResolver::IncludeResolver(std::vector<std::string> roots)
   : roots_(std::move(roots)) {}

std::string
IncludeResolver::Resolve(std::string const& file) const {
   namespace fs = std::filesystem;

   fs::path const absolute = fs::absolute(fs::path{file}).lexically_normal();
   for (std::string const& root_text : roots_) {
      fs::path const  root = fs::absolute(fs::path{root_text}).lexically_normal();
      std::error_code error{};
      fs::path const  relative = fs::relative(absolute, root, error);

      if (!error && !relative.empty()) {
         std::string value = relative.generic_string();
         if (!value.empty() && !value.starts_with("../") && value != "..") {
            return value;
         }
      }
   }

   return absolute.generic_string();
}

}  // namespace js::adapter
