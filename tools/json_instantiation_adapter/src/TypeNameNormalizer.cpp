/* SPDX-License-Identifier: MIT */
#include "js/adapter/TypeNameNormalizer.hpp"

#include "js/adapter/Diagnostic.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace js::adapter {

namespace {

constexpr std::array<std::string_view, 15> SUPPORTED_PUNCTUATION{
  "::",
  "<",
  ">",
  "(",
  ")",
  "[",
  "]",
  ",",
  "*",
  "&",
  "&&",
  "...",
  "+",
  "-",
  "/"
};
constexpr std::array<std::string_view, 7> NO_SPACE_BEFORE{"::", "<", ">", ")", "]", "(", "["};
constexpr std::array<std::string_view, 11>
  OPERAND_PREFIXES{"::", "<", "(", "[", "*", "&", "&&", "...", "+", "-", "/"};
constexpr std::array<std::string_view, 5> SPACE_AFTER_PREVIOUS{">", "*", "&", "&&", "..."};

template <std::size_t SIZE>
[[nodiscard]] bool
Contains(std::array<std::string_view, SIZE> const& values, std::string_view value) noexcept {
   return std::ranges::find(values, value) != values.end();
}

[[nodiscard]] bool
IsWord(Token const& token) noexcept {
   return token.kind_ == TokenKind::IDENTIFIER || token.kind_ == TokenKind::NUMBER;
}

/** Builds the canonical spelling of one JsonImpl template argument. */
class TypeNameFormatter final {
public:
   TypeNameFormatter(std::string file, std::size_t line)
      : file_(std::move(file))
      , line_(line) {}

   void Process(Token const& token) {
      if (!IsSupportedToken(token)) {
         throw ParseError(
           file_, token.line_, "unsupported token '" + token.text_ + "' in JsonImpl argument"
         );
      }

      if (token.text_ == ",") {
         AppendComma(token);
         return;
      }

      UpdateDepth(token);
      AppendToken(token);
      expect_operand_ = Contains(OPERAND_PREFIXES, token.text_);
      previous_       = &token;
   }

   [[nodiscard]] std::string Finish() const {
      if (bracket_depth_ != 0 || parenthesis_depth_ != 0 || expect_operand_ || result_.empty()) {
         throw ParseError(file_, line_, "incomplete JsonImpl template argument");
      }

      return result_;
   }

private:
   [[nodiscard]] static bool IsSupportedToken(Token const& token) noexcept {
      if (IsWord(token)) {
         return true;
      }

      return Contains(SUPPORTED_PUNCTUATION, token.text_);
   }

   [[nodiscard]] static bool NeedsSpace(Token const& token, Token const* previous) noexcept {
      if (previous == nullptr) {
         return false;
      }

      if (Contains(SPACE_AFTER_PREVIOUS, previous->text_)) {
         return true;
      }

      return IsWord(*previous) && (IsWord(token) || token.text_ == "(" || token.text_ == "[");
   }

   void AppendComma(Token const& token) {
      if (expect_operand_ || (bracket_depth_ == 0 && parenthesis_depth_ == 0)) {
         throw ParseError(file_, token.line_, "unexpected ',' in JsonImpl argument");
      }

      result_ += ", ";
      expect_operand_ = true;
      previous_       = &token;
   }

   void UpdateDepth(Token const& token) {
      if (token.text_ == "<") {
         ++bracket_depth_;
         return;
      }

      if (token.text_ == ">") {
         if (bracket_depth_ == 0) {
            throw ParseError(file_, token.line_, "unbalanced template argument list");
         }

         --bracket_depth_;
         return;
      }

      if (token.text_ == "(") {
         ++parenthesis_depth_;
         return;
      }

      if (token.text_ == ")") {
         if (parenthesis_depth_ == 0) {
            throw ParseError(file_, token.line_, "unbalanced parentheses in JsonImpl argument");
         }

         --parenthesis_depth_;
      }
   }

   void AppendToken(Token const& token) {
      if (!Contains(NO_SPACE_BEFORE, token.text_) && NeedsSpace(token, previous_)) {
         result_ += ' ';
      }

      result_ += token.text_;
   }

   std::string  file_;
   std::size_t  line_;
   std::string  result_;
   Token const* previous_          = nullptr;
   std::size_t  bracket_depth_     = 0;
   std::size_t  parenthesis_depth_ = 0;
   bool         expect_operand_    = true;
};

}  // namespace

TypeNameNormalizer::TypeNameNormalizer(std::string file, std::size_t line)
   : file_(std::move(file))
   , line_(line) {}

std::string
TypeNameNormalizer::Normalize(std::span<Token const> tokens) const {
   if (tokens.empty()) {
      throw ParseError(file_, line_, "empty JsonImpl template argument");
   }

   TypeNameFormatter formatter{file_, line_};
   for (Token const& token : tokens) {
      if (token.kind_ == TokenKind::END) {
         break;
      }

      formatter.Process(token);
   }

   return formatter.Finish();
}

}  // namespace js::adapter
