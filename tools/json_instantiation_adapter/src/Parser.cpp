/* SPDX-License-Identifier: MIT */
#include "js/adapter/Parser.hpp"

#include "js/adapter/Diagnostic.hpp"
#include "js/adapter/Lexer.hpp"
#include "js/adapter/TypeNameNormalizer.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace js::adapter {

Parser::Parser(std::string file, std::string_view source)
   : file_(std::move(file))
   , tokens_(Lexer{file_, source}.Tokenize()) {}

bool
Parser::Is(std::size_t index, std::string_view text) const noexcept {
   return !IsEnd(index) && At(index).text_ == text;
}

Token const&
Parser::At(std::size_t index) const {
   return tokens_.at(index);
}

bool
Parser::IsEnd(std::size_t index) const noexcept {
   return index >= tokens_.size() || tokens_.at(index).kind_ == TokenKind::END;
}

void
Parser::SkipToSemicolon(std::size_t& index) const noexcept {
   int parenthesis_depth = 0;
   int brace_depth       = 0;

   while (!IsEnd(index)) {
      Token const& token = At(index);
      if (token.text_ == ";") {
         ++index;

         return;
      }

      parenthesis_depth += token.text_ == "(" ? 1 : 0;
      parenthesis_depth -= token.text_ == ")" ? 1 : 0;
      brace_depth += token.text_ == "{" ? 1 : 0;
      brace_depth -= token.text_ == "}" ? 1 : 0;
      ++index;
   }
}

std::vector<Token>
Parser::CollectTemplateArgument(std::size_t& index) {
   std::vector<Token> argument{};
   std::size_t        depth = 1;

   while (!IsEnd(index)) {
      Token const& token = At(index);
      if (token.text_ == "<") {
         ++depth;
      } else if (token.text_ == ">") {
         --depth;
         if (depth == 0) {
            ++index;

            return argument;
         }
      }

      argument.push_back(token);
      ++index;
   }

   throw ParseError(file_, At(index).line_, "unterminated js::JsonImpl template argument");
}

Registration
Parser::ParseJsonImpl(std::size_t& index, std::size_t declaration_line) {
   if (!Is(index, "<")) {
      throw ParseError(file_, declaration_line, "expected '<' after js::JsonImpl");
   }

   ++index;
   std::size_t const  type_line = IsEnd(index) ? declaration_line : At(index).line_;
   std::vector<Token> argument  = CollectTemplateArgument(index);

   if (!Is(index, "(") || !Is(index + 1, ")") || !Is(index + 2, ";")) {
      throw ParseError(
        file_, declaration_line, "expected '();' after js::JsonImpl template argument"
      );
   }

   index += 3;
   std::string const type = TypeNameNormalizer{file_, type_line}.Normalize(argument);

   return Registration{.type_ = type, .file_ = file_, .line_ = declaration_line};
}

bool
Parser::IsJsonImplDeclaration(std::size_t& cursor) const noexcept {
   if (Is(cursor, "::")) {
      ++cursor;
   }

   if (!Is(cursor, "js") || !Is(cursor + 1, "::") || !Is(cursor + 2, "JsonImpl")) {
      return false;
   }

   cursor += 3;

   return true;
}

std::size_t
Parser::ParseCandidate(std::size_t index, std::vector<Registration>& result) {
   if (!Is(index, "extern") || !Is(index + 1, "template")) {
      return index + 1;
   }

   std::size_t const declaration_line = At(index).line_;
   std::size_t       cursor           = index + 2;
   if (!Is(cursor, "void")) {
      SkipToSemicolon(cursor);

      return cursor;
   }

   ++cursor;
   if (!IsJsonImplDeclaration(cursor)) {
      SkipToSemicolon(cursor);

      return cursor;
   }

   result.push_back(ParseJsonImpl(cursor, declaration_line));

   return cursor;
}

std::vector<Registration>
Parser::Parse() {
   std::vector<Registration> result{};
   std::size_t               index = 0;
   while (!IsEnd(index)) {
      index = ParseCandidate(index, result);
   }

   return result;
}

}  // namespace js::adapter
