[![Build](https://github.com/alx-home/json/actions/workflows/build.yml/badge.svg)](https://github.com/alx-home/json/actions/workflows/build.yml)
[![Quality Gate Status](https://sonarqube.alex-home.fr/api/project_badges/measure?project=alx-home_json_27394a2b-d6ee-4a71-8c9a-b28a2d20f56a&metric=alert_status)](https://sonarqube.alex-home.fr/dashboard?id=alx-home_json_27394a2b-d6ee-4a71-8c9a-b28a2d20f56a)

# alx-home json

Typed JSON parser and serializer for C++20 with compile-time reflection.
Define a struct prototype, then `js::Parse` and `js::Stringify` do the rest.

## Features

- Parse and stringify structs with `PROTOTYPE` member mappings.
- Supports `std::string`, numbers, `bool`, `js::null`.
- Containers via concepts: works with any equivalent string, map, and
  resizable sequence types (for example `std::string`, `std::map`,
  `std::unordered_map`, `std::vector`), plus tuples/arrays.
- Optional fields with `std::optional`.
- `std::variant` support for union types.
- String enums with `js::Enum<"a", "b">`.
- Pretty printing with configurable indentation.
- `js::Pparse` returns the remaining input after a value.

## Requirements

- C++20 compiler.
- CMake 3.20+.
- Dependency: `alx-home::cpp_utils` (linked by CMake).

## Basic usage

```cpp
#include <json/json.h>
#include <optional>
#include <string>
#include <vector>

struct Airport {
	 std::string icao_;
	 std::string name_;
	 std::optional<double> elevation_ft_;

	 static constexpr js::Proto PROTOTYPE{
		 js::_{"icao", &Airport::icao_},
		 js::_{"name", &Airport::name_},
		 js::_{"elevation_ft", &Airport::elevation_ft_},
	 };
};

auto airport = js::Parse<Airport>(R"({"icao":"LFPG","name":"CDG","elevation_ft":392})");
auto json = js::Stringify(airport, true); // pretty print
```

## Variants and enums

```cpp
#include <json/json.h>
#include <variant>

using Mode = js::Enum<"auto", "manual">;
using Payload = std::variant<int, std::string>;

struct Config {
	 Mode mode_{"auto"};
	 Payload payload_{42};

	 static constexpr js::Proto PROTOTYPE{
		 js::_{"mode", &Config::mode_},
		 js::_{"payload", &Config::payload_},
	 };
};

auto cfg = js::Parse<Config>(R"({"mode":"manual","payload":"hello"})");
```

## Prototype composition

Use `js::Extend` to build derived prototypes from base types.

```cpp
#include <json/json.h>
#include <string>

struct Base {
	 std::string id_;

	 static constexpr js::Proto PROTOTYPE{
		 js::_{"id", &Base::id_},
	 };
};

struct Derived : Base {
	 int value_{0};

	 static constexpr js::Proto PROTOTYPE{js::Extend{
		 Base::PROTOTYPE,
		 js::_{"value", &Derived::value_},
	 }};
};
```

## Pretty printing

`js::Stringify` supports optional indentation. The first template parameter is
the indent size, the second selects spaces (true) or tabs (false).

```cpp
auto compact = js::Stringify(value);
auto pretty = js::Stringify<2, true>(value, true);
```

## Partial parsing

`js::Pparse` parses a value and returns the remaining input so you can parse
streamed or concatenated values.

```cpp
auto [first, rest] = js::Pparse<int>("1 2 3");
auto [second, rest2] = js::Pparse<int>(rest);
```

## Explicit instantiation

### CMake one-line helper

After adding this library with `FetchContent`/`add_subdirectory`, make any target generate
the implementations with one line:

```cmake
alx_home_json_instantiate(my_target)
```

The CMake function is owned by this repository (`cmake/JsonInstantiations.cmake`). It scans
the target's C/C++ sources for `extern template void js::JsonImpl<...>();` declarations,
builds the C++23 adapter executable when necessary, adds the generated translation units to
the target, and registers source dependencies for incremental rebuilds. Do not add manual
`template void js::JsonImpl<T>();` definitions for types handled by this helper. Targets
that prefer manual definitions simply omit the helper call.

Generated instantiations are spread across independent translation units so they compile in
parallel. By default the helper emits up to eight shards based on logical CPU count (or per
`CMAKE_BUILD_PARALLEL_LEVEL` when set) as `${target}_json_instantiations_part<N>.cpp`; set the
cache or environment variable `ALX_HOME_JSON_INSTANTIATION_SHARDS` to a positive count to
override it. Each type is emitted in exactly one shard, and an unchanged shard keeps its
timestamp so incremental builds never recompile it.

The adapter accepts nested template arguments and ignores declarations inside comments,
strings, and raw strings. Diagnostics report `file:line: message` for malformed declarations.

Typical translation units include only `json/json.h`. To declare that a type is
instantiated elsewhere, add the standard explicit-instantiation declaration:

```cpp
extern template void js::JsonImpl<example::Message>();
```

The implementation can be produced automatically by a build adapter that finds
these declarations, or written manually in one `.cpp` file that includes
`json/json.inl`:

```cpp
#include <json/json.inl>
#include "Message.h"

template void js::JsonImpl<example::Message>();
```

Use one implementation per type: either the generated translation unit or a
manual definition, not both. `js::JsonImpl<T>()` has external linkage; its
definition instantiates `js::Parse<T>`, `js::Pparse<T>`, and the supported
`js::Stringify2` variants.

## Errors

Parsing throws `js::ParsingError` with a message and location when input is invalid.
