get_filename_component(EXEC_NAME "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
set(EXEC_NAME "${PROJECT_NAME}_${EXEC_NAME}")

#########################
# Dependencies download #
#########################

set(DOWNLOAD_DIR "${PROJECT_BINARY_DIR}/test_downloads")
file(MAKE_DIRECTORY "${DOWNLOAD_DIR}")

if (NOT CMAKE_SYSTEM_NAME STREQUAL "SunOS")
    include(FetchContent)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../../greatest")
        message(STATUS "Fetching greatest from local directory")
        FetchContent_Declare(
                greatest
                SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../greatest"
        )
    else()
        FetchContent_Declare(
                greatest
                URL "https://raw.githubusercontent.com/SamuelMarks/greatest/master/greatest.h"
                DOWNLOAD_NO_EXTRACT TRUE
        )
    endif()
    FetchContent_MakeAvailable(greatest)
    file(COPY "${greatest_SOURCE_DIR}/greatest.h" DESTINATION "${DOWNLOAD_DIR}")
    if (MSVC)
        file(READ "${DOWNLOAD_DIR}/greatest.h" _greatest_content)
        string(REPLACE "while (0)" "while (0,0)" _greatest_content "${_greatest_content}")
        file(WRITE "${DOWNLOAD_DIR}/greatest.h" "${_greatest_content}")
    endif ()
endif ()

#########
# Tests #
#########

set(Header_Files "test_string_extras.h" "test_safecrt.h")
source_group("Header Files" FILES "${Header_Files}")

set(Source_Files "test.c" "${CMAKE_CURRENT_SOURCE_DIR}/../c89stringutils_string_extras.c" "${CMAKE_CURRENT_SOURCE_DIR}/../c89stringutils_safecrt.c")
source_group("Source Files" FILES "${Source_Files}")

add_executable("${EXEC_NAME}" "${Header_Files}" "${Source_Files}")
c89stringutils_configure_target("${EXEC_NAME}")

target_compile_definitions("${EXEC_NAME}" PRIVATE C89STRINGUTILS_TEST_MOCKS C89STRINGUTILS_STATIC_DEFINE DEBUG)

target_include_directories(
        "${EXEC_NAME}"
        PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/.."
        "${PROJECT_BINARY_DIR}"
        "$<BUILD_INTERFACE:${DOWNLOAD_DIR}>"
)

add_test(NAME "${EXEC_NAME}" COMMAND "${EXEC_NAME}")

add_executable("test_lib" "${CMAKE_CURRENT_SOURCE_DIR}/test_lib.c")
c89stringutils_configure_target("test_lib")
target_link_libraries("test_lib" PRIVATE "${PROJECT_NAME}::${PROJECT_NAME}")
add_test(NAME "test_lib" COMMAND "test_lib")

if (${PROJECT_PREFIX}_BUILD_AMALGAMATION)
    add_executable("test_amalg" "${CMAKE_CURRENT_SOURCE_DIR}/test_amalg.c")
    c89stringutils_configure_target("test_amalg")
    target_include_directories("test_amalg" PRIVATE "${PROJECT_BINARY_DIR}")
    add_test(NAME "test_amalg" COMMAND "test_amalg")
endif()
