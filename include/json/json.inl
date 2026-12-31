/*
MIT License

Copyright (c) 2025 Alexandre GARCIN

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#pragma once

#include "json.h"

#include "utils/String.h"

#include <optional>
#include <tuple>

namespace js {

template <std::size_t INDENT_SIZE, bool INDENT_SPACE, bool CONTAINER = false>
static constexpr auto
NextIndent(std::optional<std::size_t> indent) {
   auto const indent_str =
     std::string(std::size_t{indent ? *indent : 0}, INDENT_SPACE ? ' ' : '\t');
   auto const next_indent_size = indent ? *indent + INDENT_SIZE : indent;
   auto const next_indent = indent ? std::string(*next_indent_size, INDENT_SPACE ? ' ' : '\t') : "";

   return std::make_tuple(
     (CONTAINER && indent) ? "\n" + indent_str : indent_str,
     (CONTAINER && indent) ? "\n" + next_indent : next_indent,
     next_indent_size
   );
}

}  // namespace js

#include "concepts.inl"

template <class TYPE, utils::String... VALUES2>
[[nodiscard]] constexpr auto
operator<=>(js::Enum<VALUES2...> const& lhs, TYPE const& rhs) noexcept {
   return static_cast<std::string_view>(lhs) <=> rhs;
}

template <class TYPE, utils::String... VALUES2>
[[nodiscard]] constexpr auto
operator<=>(TYPE const& lhs, js::Enum<VALUES2...> const& rhs) noexcept {
   return lhs <=> static_cast<std::string_view>(rhs);
}

#include "null.inl"
#include "number.inl"
#include "boolean.inl"
#include "string.inl"
#include "array.inl"
#include "vector.inl"
#include "struct.inl"
#include "map.inl"
#include "variant.inl"
#include "constant.inl"

namespace js {
template <class TYPE>
TYPE
Parse(std::string_view json) noexcept(false) {
   return Serializer<TYPE>::Parse(json).first;
}

template <class TYPE>
std::tuple<TYPE, std::string_view>
Pparse(std::string_view json) noexcept(false) {
   return Serializer<TYPE>::Parse(json);
}

template <class TYPE>
void
JsonImpl() {
   (void)::js::Parse<TYPE>("");
   (void)::js::Pparse<TYPE>("");

   if constexpr (requires(TYPE const& value, bool indent) {
                    ::js::Stringify2<TYPE, 1, true>(value, indent);
                    ::js::Stringify2<TYPE, 2, true>(value, indent);
                    ::js::Stringify2<TYPE, 3, true>(value, indent);
                    ::js::Stringify2<TYPE, 4, true>(value, indent);

                    ::js::Stringify2<TYPE, 1, false>(value, indent);
                    ::js::Stringify2<TYPE, 2, false>(value, indent);
                    ::js::Stringify2<TYPE, 3, false>(value, indent);
                    ::js::Stringify2<TYPE, 4, false>(value, indent);
                 }) {
      auto const stringify = []<std::size_t INDENT_SIZE, bool INDENT_SPACE>() {
         TYPE const* value = nullptr;
         (void)::js::Stringify2<TYPE, INDENT_SIZE, INDENT_SPACE>(*value, false);
      };

      stringify.template operator()<1, true>();
      stringify.template operator()<2, true>();
      stringify.template operator()<3, true>();
      stringify.template operator()<4, true>();

      stringify.template operator()<1, false>();
      stringify.template operator()<2, false>();
      stringify.template operator()<3, false>();
      stringify.template operator()<4, false>();
   }
}

template <class TYPE, std::size_t INDENT_SIZE, bool INDENT_SPACE>
std::string
Stringify2(TYPE const& elem, bool indent) noexcept(false) {
   return Serializer<std::remove_cvref_t<TYPE>>::template Stringify<INDENT_SIZE, INDENT_SPACE>(
     elem, indent ? std::optional<std::size_t>(0) : std::nullopt
   );
}

}  // namespace js