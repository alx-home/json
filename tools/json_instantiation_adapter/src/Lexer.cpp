/* SPDX-License-Identifier: MIT */
#include "js/adapter/Lexer.hpp"

#include "js/adapter/Diagnostic.hpp"

#include <cctype>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace js::adapter {

namespace {

[[nodiscard]] bool
IsIdentifierStart(char character) noexcept {
   auto const value = static_cast<unsigned char>(character);

   return std::isalpha(value) != 0 || character == '_' || character == '$';
}

[[nodiscard]] bool
IsIdentifierPart(char character) noexcept {
   auto const value = static_cast<unsigned char>(character);

   return std::isalnum(value) != 0 || character == '_' || character == '$';
}

[[nodiscard]] bool
IsWhitespace(char character) noexcept {
   auto const value = static_cast<unsigned char>(character);

   return std::isspace(value) != 0;
}

[[nodiscard]] bool
IsQuote(char character) noexcept {
   return character == '"' || character == '\'';
}

}  // namespace

Lexer::Lexer(std::string file, std::string_view source)
   : file_(std::move(file))
   , source_(source) {}

std::vector<Token>
Lexer::Tokenize() {
   std::vector<Token> tokens{};
   while (position_ < source_.size()) {
      if (TrySkipTrivia()) {
         continue;
      }

      tokens.push_back(ScanToken());
   }

   tokens.push_back(Token{.kind_ = TokenKind::END, .text_ = {}, .line_ = line_});

   return tokens;
}

char
Lexer::Current() const {
   return source_.at(position_);
}

bool
Lexer::TrySkipWhitespace() noexcept {
   if (position_ < source_.size() && IsWhitespace(source_.at(position_))) {
      Advance(source_.at(position_));

      return true;
   }

   return false;
}

bool
Lexer::TrySkipComment() {
   if (position_ >= source_.size() || source_.at(position_) != '/') {
      return false;
   }

   if (Peek(1) == '/') {
      SkipLineComment();

      return true;
   }

   if (Peek(1) == '*') {
      SkipBlockComment();

      return true;
   }

   return false;
}

bool
Lexer::TrySkipTrivia() {
   if (TrySkipWhitespace() || TrySkipComment()) {
      return true;
   }

   char const character = Current();
   if (character == '#' && AtLineStart()) {
      SkipLineDirective();

      return true;
   }

   if (character == 'R' && Peek(1) == '"') {
      Advance('R');
      SkipRawString();

      return true;
   }

   if (IsQuote(character)) {
      SkipQuoted(character);

      return true;
   }

   return false;
}

Token
Lexer::ScanToken() {
   char const        character  = Current();
   std::size_t const token_line = line_;
   if (IsIdentifierStart(character)) {
      return ScanIdentifier(token_line);
   }

   if (std::isdigit(static_cast<unsigned char>(character)) != 0) {
      return ScanNumber(token_line);
   }

   return ScanPunctuation(token_line);
}

Token
Lexer::ScanIdentifier(std::size_t token_line) {
   std::size_t const start = position_;
   while (position_ < source_.size() && IsIdentifierPart(Current())) {
      Advance(Current());
   }

   return Token{
     .kind_ = TokenKind::IDENTIFIER,
     .text_ = std::string{source_.substr(start, position_ - start)},
     .line_ = token_line,
   };
}

Token
Lexer::ScanNumber(std::size_t token_line) {
   std::size_t const start = position_;
   while (position_ < source_.size()) {
      char const character = Current();
      if (!IsIdentifierPart(character) && character != '\'') {
         break;
      }

      Advance(character);
   }

   return Token{
     .kind_ = TokenKind::NUMBER,
     .text_ = std::string{source_.substr(start, position_ - start)},
     .line_ = token_line,
   };
}

Token
Lexer::ScanPunctuation(std::size_t token_line) {
   char const  character = Current();
   std::string text{};
   if (character == ':' && Peek(1) == ':') {
      text = "::";
      Advance(character);
      Advance(character);
   } else if (character == '.' && Peek(1) == '.' && Peek(2) == '.') {
      text = "...";
      Advance(character);
      Advance(character);
      Advance(character);
   } else {
      text.assign(1, character);
      Advance(character);
   }

   return Token{.kind_ = TokenKind::PUNCTUATION, .text_ = std::move(text), .line_ = token_line};
}

bool
Lexer::AtLineStart() const noexcept {
   for (std::size_t index = position_; index > 0; --index) {
      char const character = source_.at(index - 1);
      if (character == '\n' || character == '\r') {
         return true;
      }

      if (character != ' ' && character != '\t') {
         return false;
      }
   }

   return true;
}

char
Lexer::Peek(std::size_t offset) const noexcept {
   if (offset >= source_.size() - position_) {
      return '\0';
   }

   return source_.at(position_ + offset);
}

void
Lexer::Advance(char character) noexcept {
   ++position_;
   if (character == '\n') {
      ++line_;
   }
}

void
Lexer::SkipLineComment() noexcept {
   while (position_ < source_.size()) {
      char const character = Current();
      if (character == '\n' || character == '\r') {
         return;
      }

      Advance(character);
   }
}

void
Lexer::SkipBlockComment() {
   std::size_t const start_line = line_;
   Advance('/');
   Advance('*');

   while (position_ < source_.size()) {
      char const character = Current();
      if (character == '*' && Peek(1) == '/') {
         Advance('*');
         Advance('/');

         return;
      }

      Advance(character);
   }

   throw ParseError(file_, start_line, "unterminated block comment");
}

void
Lexer::SkipLineDirective() noexcept {
   while (position_ < source_.size()) {
      char const character = Current();
      if (character == '\\' && (Peek(1) == '\n' || (Peek(1) == '\r' && Peek(2) == '\n'))) {
         Advance(character);
         if (Current() == '\r') {
            Advance('\r');
         }

         Advance('\n');

         continue;
      }

      if (character == '\n' || character == '\r') {
         return;
      }

      Advance(character);
   }
}

void
Lexer::SkipRawString() {
   std::size_t const start_line = line_;
   Advance('"');
   std::string delimiter{};
   while (position_ < source_.size() && Current() != '(') {
      delimiter.push_back(Current());
      Advance(Current());
   }

   if (position_ >= source_.size()) {
      throw ParseError(file_, start_line, "unterminated raw string literal");
   }

   Advance('(');
   std::string const terminator = ")" + delimiter + "\"";
   std::size_t const end        = source_.find(terminator, position_);
   if (end == std::string_view::npos) {
      throw ParseError(file_, start_line, "unterminated raw string literal");
   }

   while (position_ < end + terminator.size()) {
      Advance(Current());
   }
}

void
Lexer::SkipQuoted(char quote) {
   std::size_t const start_line = line_;
   Advance(quote);

   while (position_ < source_.size()) {
      char const character = Current();
      if (character == '\\') {
         Advance(character);
         if (position_ < source_.size()) {
            Advance(Current());
         }

         continue;
      }

      Advance(character);
      if (character == quote) {
         return;
      }
   }

   throw ParseError(file_, start_line, "unterminated quoted literal");
}

}  // namespace js::adapter
