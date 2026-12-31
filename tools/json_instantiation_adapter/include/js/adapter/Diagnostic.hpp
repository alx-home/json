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
#include <stdexcept>
#include <string>

namespace js::adapter {

/** Parse diagnostic carrying the source location that caused it. */
class ParseError final : public std::runtime_error {
public:
   /** Construct a diagnostic.
    *
    * @param file Source file name.
    * @param line Source line number.
    * @param message Diagnostic message. */
   ParseError(std::string file, std::size_t line, std::string message);

   /** @brief Return the source file name. */
   [[nodiscard]] std::string const& File() const noexcept { return file_; }

   /** @brief Return the source line number. */
   [[nodiscard]] std::size_t Line() const noexcept { return line_; }

private:
   /** @brief Source file name. */
   std::string file_;
   /** @brief Source line number. */
   std::size_t line_;
};

}  // namespace js::adapter
