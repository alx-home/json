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
#include "js/adapter/Token.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace js::adapter {

/** Parser for direct `extern template void js::JsonImpl<T>();` declarations. */
class Parser {
public:
   /** Construct a parser.
    *
    * @param file Source file name.
    * @param source Source text. */
   Parser(std::string file, std::string_view source);

   /** Parse declarations from the source.
    *
    * @return Parsed registrations. */
   std::vector<Registration> Parse();

private:
   /** Return whether the token at index matches text.
    *
    * @param index Token index.
    * @param text Expected token text.
    *
    * @return Whether the token matches. */
   [[nodiscard]] bool Is(std::size_t index, std::string_view text) const noexcept;
   /** Return the token at a valid index.
    *
    * @param index Token index.
    *
    * @return Token at index. */
   [[nodiscard]] Token const& At(std::size_t index) const;
   /** Return whether index is at end of token stream.
    *
    * @param index Token index.
    *
    * @return Whether at end. */
   [[nodiscard]] bool IsEnd(std::size_t index) const noexcept;
   /** Skip tokens through the next top-level semicolon.
    *
    * @param index Current token index. */
   void SkipToSemicolon(std::size_t& index) const noexcept;
   /** Try to parse the template argument of a JsonImpl declaration.
    *
    * @param index Current token index.
    * @param declaration_line Declaration line.
    *
    * @return Parsed registration. */
   [[nodiscard]] Registration ParseJsonImpl(std::size_t& index, std::size_t declaration_line);
   /** Collect tokens up to the matching closing angle bracket.
    *
    * @param index Current token index, positioned after '<'.
    * @return Collected argument tokens. */
   [[nodiscard]] std::vector<Token> CollectTemplateArgument(std::size_t& index);
   /** Return whether a declaration names js::JsonImpl.
    *
    * @param cursor Token index of the declaration prefix.
    * @return Whether the cursor points at js::JsonImpl. */
   [[nodiscard]] bool IsJsonImplDeclaration(std::size_t& cursor) const noexcept;
   /** Parse one explicit-instantiation candidate at index.
    *
    * @param index Token index.
    * @param result Destination registrations.
    * @return Next token index to inspect. */
   std::size_t ParseCandidate(std::size_t index, std::vector<Registration>& result);

   /** @brief Source file name. */
   std::string file_;
   /** @brief Tokenized source. */
   std::vector<Token> tokens_;
};

}  // namespace js::adapter
