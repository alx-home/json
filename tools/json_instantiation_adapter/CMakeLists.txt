cmake_minimum_required(VERSION 3.20)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
   project(alx-home-json-instantiation-adapter LANGUAGES CXX)
endif()

add_library(alx-home-json-instantiation-core STATIC
   src/Application.cpp
   src/CommandLine.cpp
   src/Diagnostic.cpp
   src/Generator.cpp
   src/IncludeResolver.cpp
   src/IncludeScanner.cpp
   src/Lexer.cpp
   src/Parser.cpp
   src/TypeNameNormalizer.cpp
)

target_compile_features(alx-home-json-instantiation-core PUBLIC cxx_std_23)
target_include_directories(alx-home-json-instantiation-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
add_library(alx-home::json_instantiation_core ALIAS alx-home-json-instantiation-core)

add_executable(alx-home-json-instantiation-adapter src/main.cpp)
target_compile_features(alx-home-json-instantiation-adapter PRIVATE cxx_std_23)
target_link_libraries(alx-home-json-instantiation-adapter PRIVATE alx-home-json-instantiation-core)
