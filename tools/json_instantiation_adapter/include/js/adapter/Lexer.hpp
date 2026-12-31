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

#include "js/adapter/Token.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace js::adapter {

/** C++ lexer that emits only tokens relevant to explicit-instantiation parsing. */
class Lexer {
public:
   /** Construct a lexer.
    *
    * @param file Source file name.
    * @param source Source text. */
   Lexer(std::string file, std::string_view source);

   /** Tokenize the source.
    *
    * @return Token sequence ending with TokenKind::END. */
   std::vector<Token> Tokenize();

private:
   /** Return whether the current position is at line start. */
   [[nodiscard]] bool AtLineStart() const noexcept;
   /** Return the character at the current position.
    *
    * @return Current character. */
   [[nodiscard]] char Current() const;
   /** Skip whitespace and comments.
    *
    * @return Whether trivia was skipped. */
   [[nodiscard]] bool TrySkipTrivia();
   /** Skip whitespace when present.
    *
    * @return Whether whitespace was skipped. */
   [[nodiscard]] bool TrySkipWhitespace() noexcept;
   /** Skip a comment when present.
    *
    * @return Whether a comment was skipped. */
   [[nodiscard]] bool TrySkipComment();
   /** Scan the token at the current position.
    *
    * @return Scanned token. */
   [[nodiscard]] Token ScanToken();
   /** Scan an identifier token.
    *
    * @param token_line Line where the token starts.
    *
    * @return Scanned token. */
   [[nodiscard]] Token ScanIdentifier(std::size_t token_line);
   /** Scan a numeric literal token.
    *
    * @param token_line Line where the token starts.
    *
    * @return Scanned token. */
   [[nodiscard]] Token ScanNumber(std::size_t token_line);
   /** Scan punctuation or a multi-character operator.
    *
    * @param token_line Line where the token starts.
    *
    * @return Scanned token. */
   [[nodiscard]] Token ScanPunctuation(std::size_t token_line);
   /** Inspect a character ahead.
    *
    * @param offset Offset from the current position.
    *
    * @return Character or null. */
   [[nodiscard]] char Peek(std::size_t offset) const noexcept;
   /** Advance one character.
    *
    * @param character Character being consumed. */
   void Advance(char character) noexcept;
   /** Skip a line comment. */
   void SkipLineComment() noexcept;
   /** Skip a block comment. */
   void SkipBlockComment();
   /** Skip a preprocessor directive line. */
   void SkipLineDirective() noexcept;
   /** Skip a quoted literal.
    *
    * @param quote Quoting character. */
   void SkipQuoted(char quote);
   /** Skip an R-prefixed raw string literal. */
   void SkipRawString();

   /** @brief Source file name. */
   std::string file_;
   /** @brief Source text. */
   std::string_view source_;
   /** @brief Current scan offset. */
   std::size_t position_ = 0;
   /** @brief Current source line. */
   std::size_t line_ = 1;
};

}  // namespace js::adapter
