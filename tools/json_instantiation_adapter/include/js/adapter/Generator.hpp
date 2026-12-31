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

#include "js/adapter/Registration.hpp"

#include <cstddef>
#include <iosfwd>
#include <span>
#include <string>
#include <vector>

namespace js::adapter {

/** Renders generated explicit-instantiation translation units. */
class Generator {
public:
   /** Construct a generator.
    *
    * @param include_roots Roots used to shorten include paths. */
   explicit Generator(std::vector<std::string> include_roots);

   /** Render all instantiations as one translation unit.
    *
    * @param registrations Explicit-instantiation declarations.
    *
    * @return Generated C++ source. */
   [[nodiscard]] std::string Render(std::span<Registration const> registrations) const;

   /** Render one shard of the explicit instantiations.
    *
    * @param registrations Explicit-instantiation declarations.
    * @param shard_index Zero-based shard to render.
    * @param shard_count Total number of shards.
    *
    * @return Generated C++ source for the requested shard. */
   [[nodiscard]] std::string RenderShard(
     std::span<Registration const> registrations,
     std::size_t                   shard_index,
     std::size_t                   shard_count
   ) const;

private:
   /** Resolve a source file to an include path.
    *
    * @param file Source path.
    *
    * @return Include path. */
   [[nodiscard]] std::string IncludePath(std::string const& file) const;
   /** Emit explicit instantiations for one type.
    *
    * @param output Destination stream.
    * @param type Qualified type name. */
   static void RenderType(std::ostream& output, std::string const& type);

   /** @brief Include roots. */
   std::vector<std::string> include_roots_;
};

}  // namespace js::adapter
