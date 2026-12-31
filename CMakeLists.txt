cmake_minimum_required(VERSION 3.20)

project(alx-home_json LANGUAGES CXX)

include(cmake/dependencies.cmake)

win32_library(TARGET_NAME alx-home_json
    FILES 
        src/json.cpp
)

target_link_libraries(alx-home_json PUBLIC alx-home::cpp_utils)

add_library(alx-home::json ALIAS alx-home_json)

target_include_directories(alx-home_json INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(alx-home_json PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include/json")

option(ALX_HOME_JSON_BUILD_ADAPTER "Build the C++ JSON explicit-instantiation adapter" ON)
if(ALX_HOME_JSON_BUILD_ADAPTER)
    add_subdirectory(tools/json_instantiation_adapter)
endif()

include(cmake/JsonInstantiations.cmake)

option(ALX_HOME_JSON_BUILD_TESTS "Build alx-home/json adapter tests" OFF)
if(ALX_HOME_JSON_BUILD_TESTS)
    enable_testing()
    add_executable(alx-home-json-adapter-tests tests/JsonAdapterTests.cpp)
    target_compile_features(alx-home-json-adapter-tests PRIVATE cxx_std_23)
    target_link_libraries(alx-home-json-adapter-tests PRIVATE alx-home-json-instantiation-core)
    add_test(NAME alx-home-json-adapter-tests COMMAND alx-home-json-adapter-tests)
endif()
