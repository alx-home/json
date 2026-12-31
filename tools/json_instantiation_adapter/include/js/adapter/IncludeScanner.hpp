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

#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace js::adapter {

/** Resolves local include directives so declarations in target headers are scanned too. */
class IncludeScanner {
public:
   /** Construct a scanner.
    *
    * @param include_roots Roots used to resolve include paths. */
   explicit IncludeScanner(std::vector<std::string> include_roots);

   /** Collect an input file and all local headers it includes recursively.
    *
    * @param input Input source or header path.
    *
    * @return Unique existing files in deterministic traversal order. */
   [[nodiscard]] std::vector<std::string> Collect(std::string const& input) const;

private:
   /** Extract include names from a source file.
    *
    * @param path File path.
    *
    * @return Include specifications. */
   [[nodiscard]] static std::vector<std::string> ParseIncludes(std::filesystem::path const& path);
   /** Visit a file and its local includes.
    *
    * @param path Current file.
    * @param visited Already visited keys.
    * @param files Collected files. */
   void Visit(
     std::filesystem::path const& path,
     std::set<std::string>&       visited,
     std::vector<std::string>&    files
   ) const;
   /** Resolve an include name to an existing local file.
    *
    * @param including File containing the directive.
    * @param include Include spelling.
    * @param quoted Whether the directive uses quotes.
    *
    * @return Existing path, or empty when unresolved. */
   [[nodiscard]] std::filesystem::path ResolveInclude(
     std::filesystem::path const& including,
     std::string const&           include,
     bool                         quoted
   ) const;
   /** Return whether a path is inside one of the configured roots.
    *
    * @param path Candidate path.
    *
    * @return Whether the path is below a root. */
   [[nodiscard]] bool IsWithinRoots(std::filesystem::path const& path) const;

   /** @brief Include roots. */
   std::vector<std::string> include_roots_;
};

}  // namespace js::adapter
