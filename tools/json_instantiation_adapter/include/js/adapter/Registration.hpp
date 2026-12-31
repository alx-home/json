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

namespace js::adapter {

/** One direct `extern template void js::JsonImpl<T>();` declaration. */
struct Registration {
   /** @brief Qualified type name. */
   std::string type_;
   /** @brief Declaring source file. */
   std::string file_;
   /** @brief Declaration line number. */
   std::size_t line_ = 0;

   /** @brief Compare registrations for equality. */
   [[nodiscard]] bool operator==(Registration const&) const noexcept = default;
};

}  // namespace js::adapter
