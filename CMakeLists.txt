cmake_minimum_required(VERSION 3.22)

project(znml
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT ANDROID)
    message(FATAL_ERROR
        "Not cross-compiling for Android. Configure with a preset, e.g.\n"
        "  cmake --preset android-arm64")
endif()

find_package(Git REQUIRED)
function(fetch_pinned_dependency name repository revision)
    set(source_dir "${CMAKE_CURRENT_SOURCE_DIR}/third_party/${name}")

    if(EXISTS "${source_dir}/.git")
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" rev-parse HEAD
            RESULT_VARIABLE git_result
            OUTPUT_VARIABLE current_revision
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_VARIABLE git_error
        )
        if(git_result EQUAL 0 AND current_revision STREQUAL revision)
            set(${name}_SOURCE_DIR "${source_dir}" PARENT_SCOPE)
            return()
        endif()
    else()
        file(MAKE_DIRECTORY "${source_dir}")
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" init --quiet "${source_dir}"
            RESULT_VARIABLE git_result
            ERROR_VARIABLE git_error
        )
        if(NOT git_result EQUAL 0)
            message(FATAL_ERROR "Could not initialize ${name}: ${git_error}")
        endif()
    endif()

    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" remote get-url origin
        RESULT_VARIABLE git_result
        OUTPUT_QUIET
        ERROR_QUIET
    )
    if(git_result EQUAL 0)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" remote set-url origin "${repository}"
            RESULT_VARIABLE git_result
            ERROR_VARIABLE git_error
        )
    else()
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" remote add origin "${repository}"
            RESULT_VARIABLE git_result
            ERROR_VARIABLE git_error
        )
    endif()
    if(NOT git_result EQUAL 0)
        message(FATAL_ERROR "Could not configure ${name} remote: ${git_error}")
    endif()

    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" fetch --depth 1 origin "${revision}"
        RESULT_VARIABLE git_result
        ERROR_VARIABLE git_error
    )
    if(NOT git_result EQUAL 0)
        message(FATAL_ERROR "Could not fetch ${name}: ${git_error}")
    endif()

    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" checkout --detach FETCH_HEAD
        RESULT_VARIABLE git_result
        ERROR_VARIABLE git_error
    )
    if(NOT git_result EQUAL 0)
        message(FATAL_ERROR "Could not check out ${name}: ${git_error}")
    endif()
    set(${name}_SOURCE_DIR "${source_dir}" PARENT_SCOPE)
endfunction()

fetch_pinned_dependency(
    imgui
    https://github.com/ocornut/imgui.git
    f81df82ba56d69b58adf881525f1f0ca980c3677
)
fetch_pinned_dependency(
    imguisw
    https://github.com/multitap-org/imguisw.git
    9c48df566da1b323942cee0ab16511597ba71663
)

add_library(znml SHARED
    src/main.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imguisw_SOURCE_DIR}/src/imgui_sw.cpp
)
target_include_directories(znml PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
    ${imgui_SOURCE_DIR}
    ${imguisw_SOURCE_DIR}/src
)
target_link_libraries(znml PRIVATE
    log     
)
target_compile_options(znml PRIVATE
    -ffunction-sections
    -fdata-sections
)
target_link_options(znml PRIVATE
    -Wl,--gc-sections
    -Wl,--exclude-libs,ALL
)

set_target_properties(znml PROPERTIES
    OUTPUT_NAME "zimgui"
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libs/${ANDROID_ABI}
    POSITION_INDEPENDENT_CODE ON
)

