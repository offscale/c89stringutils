include(FetchContent)

if (NOT TARGET greatest::greatest)
    if (DEFINED VCPKG_TOOLCHAIN)
        find_package(greatest CONFIG QUIET)
    endif ()
    if (NOT TARGET greatest::greatest)
        set(_c89su_local_greatest "${PROJECT_SOURCE_DIR}/../greatest")
        if (NOT FETCHCONTENT_SOURCE_DIR_GREATEST
                AND EXISTS "${_c89su_local_greatest}/CMakeLists.txt")
            message(STATUS "Fetching greatest from local directory: ${_c89su_local_greatest}")
            FetchContent_Declare(
                greatest
                SOURCE_DIR "${_c89su_local_greatest}"
            )
        else ()
            FetchContent_Declare(
                greatest
                GIT_REPOSITORY https://github.com/SamuelMarks/greatest.git
                GIT_TAG        master
            )
        endif ()
        unset(_c89su_local_greatest)
        FetchContent_MakeAvailable(greatest)
        if (TARGET greatest AND NOT TARGET greatest::greatest)
            add_library(greatest::greatest ALIAS greatest)
        endif ()
    endif ()
endif ()

function(_c89stringutils_add_test target_name)
    add_executable("${target_name}")
    target_sources("${target_name}" PRIVATE ${ARGN})
    c89stringutils_configure_target("${target_name}")
    add_test(NAME "${target_name}" COMMAND "${target_name}")
endfunction()

_c89stringutils_add_test(c89stringutils_tests
    "${CMAKE_CURRENT_SOURCE_DIR}/test.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_safecrt.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_string_extras.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_greatest_oom.h"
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
target_include_directories(c89stringutils_tests
    SYSTEM PRIVATE
        "$<TARGET_PROPERTY:greatest::greatest,INTERFACE_INCLUDE_DIRECTORIES>"
)
target_link_libraries(c89stringutils_tests PRIVATE greatest::greatest)

_c89stringutils_add_test(test_lib "${CMAKE_CURRENT_SOURCE_DIR}/test_lib.c")
target_include_directories(test_lib
    SYSTEM PRIVATE
        "$<TARGET_PROPERTY:greatest::greatest,INTERFACE_INCLUDE_DIRECTORIES>"
)
target_link_libraries(test_lib
    PRIVATE
        c89stringutils::c89stringutils
        greatest::greatest
)

if (C89STRINGUTILS_BUILD_AMALGAMATION)
    _c89stringutils_add_test(test_amalg "${CMAKE_CURRENT_SOURCE_DIR}/test_amalg.c")
    target_link_libraries(test_amalg PRIVATE c89stringutils::amalgamation)
endif ()
