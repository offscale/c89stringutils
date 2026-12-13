function(_c89stringutils_prepare_greatest)
    add_library(c89stringutils_greatest INTERFACE)
    if (CMAKE_SYSTEM_NAME STREQUAL "SunOS")
        return()
    endif ()

    include(FetchContent)
    set(_local_greatest "${CMAKE_CURRENT_SOURCE_DIR}/../../../greatest")
    if (EXISTS "${_local_greatest}/greatest.h")
        message(STATUS "Fetching greatest from local directory")
        FetchContent_Declare(greatest SOURCE_DIR "${_local_greatest}")
    else ()
        FetchContent_Declare(
            greatest
            URL "https://raw.githubusercontent.com/SamuelMarks/greatest/master/greatest.h"
            DOWNLOAD_NO_EXTRACT TRUE
        )
    endif ()

    if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.14")
        FetchContent_MakeAvailable(greatest)
    else ()
        FetchContent_GetProperties(greatest)
        if (NOT greatest_POPULATED)
            FetchContent_Populate(greatest)
        endif ()
    endif ()

    set(_inc_dir "${PROJECT_BINARY_DIR}/test_downloads")
    set(_dst_hdr "${_inc_dir}/greatest.h")
    if (NOT EXISTS "${_dst_hdr}")
        file(MAKE_DIRECTORY "${_inc_dir}")
        file(READ "${greatest_SOURCE_DIR}/greatest.h" _content)
        if (MSVC)
            string(REPLACE "while (0)" "while (0,0)" _content "${_content}")
        endif ()
        file(WRITE "${_dst_hdr}" "${_content}")
    endif ()

    target_include_directories(c89stringutils_greatest
        INTERFACE "$<BUILD_INTERFACE:${_inc_dir}>"
    )
endfunction()

function(_c89stringutils_add_test target_name)
    add_executable("${target_name}")
    target_sources("${target_name}" PRIVATE ${ARGN})
    c89stringutils_configure_target("${target_name}")
    add_test(NAME "${target_name}" COMMAND "${target_name}")
endfunction()

_c89stringutils_prepare_greatest()

_c89stringutils_add_test(c89stringutils_tests
    "${CMAKE_CURRENT_SOURCE_DIR}/test.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_safecrt.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_string_extras.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../c89stringutils_safecrt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../c89stringutils_string_extras.c"
)
target_compile_definitions(c89stringutils_tests
    PRIVATE
        C89STRINGUTILS_TEST_MOCKS
        C89STRINGUTILS_STATIC_DEFINE
        DEBUG
)
target_include_directories(c89stringutils_tests
    PRIVATE
        "$<TARGET_PROPERTY:c89stringutils,INTERFACE_INCLUDE_DIRECTORIES>"
)
target_link_libraries(c89stringutils_tests PRIVATE c89stringutils_greatest)

_c89stringutils_add_test(test_lib "${CMAKE_CURRENT_SOURCE_DIR}/test_lib.c")
target_link_libraries(test_lib PRIVATE c89stringutils::c89stringutils)

if (C89STRINGUTILS_BUILD_AMALGAMATION)
    _c89stringutils_add_test(test_amalg "${CMAKE_CURRENT_SOURCE_DIR}/test_amalg.c")
    target_link_libraries(test_amalg PRIVATE c89stringutils::amalgamation)
endif ()
