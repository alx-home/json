# One-line opt-in for alx-home/json explicit-instantiation generation.
#
# Usage in any target's project:
#   alx_home_json_instantiate(target)
#
# The adapter scans the target's own C/C++ sources and headers for direct
# `extern template void js::JsonImpl<T>();` declarations, generates one or more
# translation units for parallel compilation, adds them to target, and builds the C++23
# adapter if needed. Set ALX_HOME_JSON_INSTANTIATION_SHARDS to split output across shards.
# A project that prefers manual definitions simply does not call this function.

function(alx_home_json_instantiate target)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "alx_home_json_instantiate: unknown target '${target}'")
    endif()

    if(NOT TARGET alx-home-json-instantiation-adapter)
        get_filename_component(_json_source_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.." ABSOLUTE)
        set(_adapter_dir "${_json_source_dir}/tools/json_instantiation_adapter")
        if(NOT EXISTS "${_adapter_dir}/CMakeLists.txt")
            message(FATAL_ERROR "alx_home_json_instantiate: adapter directory not found: ${_adapter_dir}")
        endif()
        add_subdirectory("${_adapter_dir}" "${CMAKE_CURRENT_BINARY_DIR}/alx-home-json-instantiation-adapter" EXCLUDE_FROM_ALL)
    endif()

    get_target_property(_sources "${target}" SOURCES)
    if(NOT _sources)
        message(FATAL_ERROR "alx_home_json_instantiate: ${target} has no sources")
    endif()

    set(_inputs "")
    foreach(_source IN LISTS _sources)
        if(_source MATCHES "\\$<" OR _source MATCHES "\\.[rR][cC]$")
            continue()
        endif()
        if(NOT IS_ABSOLUTE "${_source}")
            get_filename_component(_source "${_source}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        endif()
        if(_source MATCHES "\\.(c|cc|cpp|cxx|h|hh|hpp|hxx|inl)$" AND EXISTS "${_source}")
            list(APPEND _inputs "${_source}")
        endif()
    endforeach()
    if(NOT _inputs)
        message(FATAL_ERROR "alx_home_json_instantiate: ${target} has no C/C++ source files to scan")
    endif()

    get_filename_component(_root_real "${CMAKE_SOURCE_DIR}" REALPATH)
    get_filename_component(_this_real "${CMAKE_CURRENT_SOURCE_DIR}" REALPATH)
    set(_ancestor_include_roots "")
    set(_cursor "${_this_real}")
    while(TRUE)
        list(APPEND _ancestor_include_roots "${_cursor}")
        get_filename_component(_parent "${_cursor}" DIRECTORY)
        if(_parent STREQUAL _cursor OR _cursor STREQUAL _root_real)
            break()
        endif()
        set(_cursor "${_parent}")
    endwhile()

    set(_extra_include_roots "")
    foreach(_source IN LISTS _inputs)
        get_filename_component(_source_dir "${_source}" DIRECTORY)
        get_filename_component(_source_dir "${_source_dir}" REALPATH)
        string(FIND "${_source_dir}/" "${_this_real}/" _inside_target_dir)
        if(NOT _inside_target_dir EQUAL 0)
            list(APPEND _extra_include_roots "${_source_dir}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _extra_include_roots)

    set(_include_roots ${_extra_include_roots} ${_ancestor_include_roots})
    list(REMOVE_DUPLICATES _include_roots)

    set(_generated_prefix "${CMAKE_CURRENT_BINARY_DIR}/${target}_json_instantiations")
    set(_shard_count 1)
    if(DEFINED ALX_HOME_JSON_INSTANTIATION_SHARDS)
        set(_shard_count "${ALX_HOME_JSON_INSTANTIATION_SHARDS}")
    elseif(DEFINED ENV{ALX_HOME_JSON_INSTANTIATION_SHARDS} AND NOT "$ENV{ALX_HOME_JSON_INSTANTIATION_SHARDS}" STREQUAL "")
        set(_shard_count "$ENV{ALX_HOME_JSON_INSTANTIATION_SHARDS}")
    elseif(DEFINED ENV{CMAKE_BUILD_PARALLEL_LEVEL} AND NOT "$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "")
        set(_shard_count "$ENV{CMAKE_BUILD_PARALLEL_LEVEL}")
    else()
        cmake_host_system_information(RESULT _shard_count QUERY NUMBER_OF_LOGICAL_CORES)
        if(_shard_count GREATER 8)
            set(_shard_count 8)
        endif()
    endif()
    if(NOT _shard_count MATCHES "^[1-9][0-9]*$")
        message(FATAL_ERROR "alx_home_json_instantiate: ALX_HOME_JSON_INSTANTIATION_SHARDS must be a positive integer")
    endif()
    if(_shard_count EQUAL 1)
        set(_generated "${_generated_prefix}.cpp")
        set(_generated_outputs "${_generated}")
        set(_shard_args "")
    else()
        set(_generated_outputs "")
        set(_shard_args --shards "${_shard_count}")
        math(EXPR _last_shard "${_shard_count} - 1")
        foreach(_shard RANGE ${_last_shard})
            list(APPEND _generated_outputs "${_generated_prefix}_part${_shard}.cpp")
        endforeach()
    endif()
    set(_root_args "")
    foreach(_include_root IN LISTS _include_roots)
        list(APPEND _root_args --root "${_include_root}")
    endforeach()

    add_custom_command(
        OUTPUT ${_generated_outputs}
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}"
        COMMAND $<TARGET_FILE:alx-home-json-instantiation-adapter>
            --output "${_generated_prefix}.cpp"
            ${_shard_args}
            ${_root_args}
            ${_inputs}
        DEPENDS alx-home-json-instantiation-adapter ${_inputs}
        COMMENT "Generating JSON explicit instantiations for ${target}"
        VERBATIM
    )

    target_include_directories("${target}" PRIVATE ${_include_roots})
    target_sources("${target}" PRIVATE ${_generated_outputs})
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.27)
        set_source_files_properties(${_generated_outputs} TARGET_DIRECTORY "${target}" PROPERTIES SKIP_LINTING ON)
    endif()
endfunction()
