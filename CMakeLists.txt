cmake_minimum_required(VERSION 3.11...3.28)
if (POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif ()
if (POLICY CMP0092)
    cmake_policy(SET CMP0092 NEW)
endif ()

if ((CMAKE_SYSTEM_NAME STREQUAL "Windows" OR CMAKE_SYSTEM_NAME STREQUAL "DOS")
        AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "")
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "Windows" AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
endif ()

project(c89stringutils VERSION 0.0.4 LANGUAGES C)

string(TOUPPER "${PROJECT_NAME}" PROJECT_PREFIX)
string(REPLACE "-" "_" PROJECT_PREFIX "${PROJECT_PREFIX}")

if (CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    set(_c89su_is_top_level ON)
else ()
    set(_c89su_is_top_level OFF)
endif ()

if (CMAKE_SYSTEM_NAME STREQUAL "DOS" AND NOT DEFINED CMAKE_INSTALL_LIBDIR)
    set(CMAKE_INSTALL_LIBDIR "lib" CACHE PATH "Object code libraries")
endif ()
include(GNUInstallDirs)

# Options
set(_c89su_default_testing "${_c89su_is_top_level}")
foreach (_test_alias
        "${PROJECT_PREFIX}_TESTING"
        "BUILD_TESTING_${PROJECT_PREFIX}"
        "${PROJECT_NAME}_TESTING"
        "BUILD_TESTING_${PROJECT_NAME}")
    if (DEFINED ${_test_alias})
        set(_c89su_default_testing "${${_test_alias}}")
    endif ()
endforeach ()
option(${PROJECT_PREFIX}_BUILD_TESTING "Build ${PROJECT_NAME} tests" "${_c89su_default_testing}")
option(${PROJECT_PREFIX}_INSTALL "Generate install and packaging targets for ${PROJECT_NAME}" "${_c89su_is_top_level}")
option(${PROJECT_PREFIX}_FORCE_FALLBACKS "Force pure C89 fallbacks for coverage testing" OFF)
option(${PROJECT_PREFIX}_LTO "Enable Link-Time Optimization (LTO)" OFF)
set(${PROJECT_PREFIX}_CRT_LINKAGE "" CACHE STRING "MSVC CRT Linkage: Static, Shared, or empty for default")
set(${PROJECT_PREFIX}_MSVC_RTC "" CACHE STRING "MSVC Runtime Checks: RTC1, RTCs, RTCu, RTCsu, RTCus, OFF, or empty")

set(_c89su_dos_watcom_c_flags FALSE)
set(_c89su_dos_watcom_link_flags FALSE)
if (CMAKE_SYSTEM_NAME STREQUAL "DOS" AND CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    get_filename_component(_ow_cc_name "${CMAKE_C_COMPILER}" NAME)
    if (_ow_cc_name MATCHES [[^wcl(\.exe)?$]])
        if (NOT CMAKE_C_FLAGS MATCHES "(^| )-m[smlchf]( |$)")
            set(_c89su_dos_watcom_c_flags TRUE)
        endif ()
        if (NOT CMAKE_EXE_LINKER_FLAGS MATCHES "stack=")
            set(_c89su_dos_watcom_link_flags TRUE)
        endif ()
    endif ()
endif ()

if (MSVC)
    if (CMAKE_C_FLAGS MATCHES "[/-]W[0-4]")
        string(REGEX REPLACE "[/-]W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
    endif ()

    foreach (_flag_var
            CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
            CMAKE_C_FLAGS_MINSIZEREL CMAKE_C_FLAGS_RELWITHDEBINFO)
        string(REGEX REPLACE "[/-]M[TD]d?" "" ${_flag_var} "${${_flag_var}}")
    endforeach ()

    string(TOUPPER "${${PROJECT_PREFIX}_CRT_LINKAGE}" _crt_linkage_upper)
    if (_crt_linkage_upper STREQUAL "STATIC")
        set(_c89su_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    elseif (_crt_linkage_upper STREQUAL "SHARED")
        set(_c89su_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    elseif (DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND NOT CMAKE_MSVC_RUNTIME_LIBRARY STREQUAL "")
        set(_c89su_msvc_runtime_library "${CMAKE_MSVC_RUNTIME_LIBRARY}")
    elseif ((DEFINED VCPKG_CRT_LINKAGE AND VCPKG_CRT_LINKAGE STREQUAL "static")
            OR (DEFINED VCPKG_TARGET_TRIPLET AND VCPKG_TARGET_TRIPLET MATCHES "-static$" AND NOT DEFINED VCPKG_CRT_LINKAGE))
        set(_c89su_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    else ()
        set(_c89su_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    endif ()

    string(TOUPPER "${${PROJECT_PREFIX}_MSVC_RTC}" _msvc_rtc_upper)
    if (_msvc_rtc_upper STREQUAL "OFF" OR _msvc_rtc_upper STREQUAL "NONE"
            OR ${PROJECT_PREFIX}_MSVC_RTC MATCHES "^RTC(1|s|u|su|us)$")
        foreach (_flag_var
                CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
                CMAKE_C_FLAGS_MINSIZEREL CMAKE_C_FLAGS_RELWITHDEBINFO)
            string(REGEX REPLACE "[/-]RTC[1su]+" "" ${_flag_var} "${${_flag_var}}")
        endforeach ()
    endif ()
endif ()

add_library("${PROJECT_NAME}_compiler_flags" INTERFACE)
if ((NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
        AND NOT CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    target_compile_features("${PROJECT_NAME}_compiler_flags" INTERFACE "c_std_90")
endif ()
if (_c89su_dos_watcom_c_flags)
    target_compile_options(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:-mm;-zm;-zc;-zt=128>"
    )
endif ()
if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.15")
    set(_gcc_like "$<OR:$<C_COMPILER_ID:ARMClang>,$<C_COMPILER_ID:AppleClang>,$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:LCC>>")
    set(_msvc "$<C_COMPILER_ID:MSVC>")
    target_compile_options(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<${_gcc_like}:$<BUILD_INTERFACE:-Werror;-Wall;-Wextra;-Wpedantic;-Wshadow;-Wformat=2;-Wconversion;-Wcast-align;-Wstrict-prototypes;-Wold-style-definition;-Wmissing-prototypes;-Wmissing-declarations;-Wundef;-Wpointer-arith;-Wcast-qual;-Wwrite-strings>>"
            "$<${_msvc}:$<BUILD_INTERFACE:-W4;-WX;$<$<VERSION_GREATER_EQUAL:$<C_COMPILER_VERSION>,19.10>:-permissive->>>"
    )
endif ()
if (MSVC AND ${PROJECT_PREFIX}_MSVC_RTC MATCHES "^RTC(1|s|u|su|us)$")
    target_compile_options(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:$<$<CONFIG:Debug>:/${${PROJECT_PREFIX}_MSVC_RTC}>>"
    )
endif ()

function(c89stringutils_configure_target target_name)
    target_link_libraries("${target_name}" PRIVATE "$<BUILD_INTERFACE:${PROJECT_NAME}_compiler_flags>")

    set_target_properties("${target_name}" PROPERTIES
            C_STANDARD 90
            C_VISIBILITY_PRESET hidden
    )
    if (NOT CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        set_property(TARGET "${target_name}" PROPERTY C_EXTENSIONS OFF)
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
            set_property(TARGET "${target_name}" PROPERTY C_STANDARD_REQUIRED ON)
        endif ()
    endif ()

    if (MSVC AND DEFINED _c89su_msvc_runtime_library)
        set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_LIBRARY "${_c89su_msvc_runtime_library}")
    endif ()

    get_target_property(_target_type "${target_name}" TYPE)
    if (_c89su_dos_watcom_link_flags AND _target_type STREQUAL "EXECUTABLE")
        if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.13")
            target_link_options("${target_name}" PRIVATE "SHELL:option stack=16384")
        else ()
            set_property(TARGET "${target_name}" APPEND_STRING PROPERTY LINK_FLAGS " option stack=16384")
        endif ()
    endif ()

    if (_c89su_is_top_level)
        if (CMAKE_SYSTEM_NAME STREQUAL "Windows"
                OR CMAKE_SYSTEM_NAME STREQUAL "CYGWIN"
                OR CMAKE_SYSTEM_NAME MATCHES "MINGW.*")
            set(_default_archive_dir "${PROJECT_BINARY_DIR}")
            set(_default_runtime_dir "${PROJECT_BINARY_DIR}")
            set(_default_library_dir "${PROJECT_BINARY_DIR}")
        else ()
            set(_default_archive_dir "${PROJECT_BINARY_DIR}/lib")
            set(_default_runtime_dir "${PROJECT_BINARY_DIR}/bin")
            set(_default_library_dir "${PROJECT_BINARY_DIR}/lib")
        endif ()
        if (NOT DEFINED CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY ARCHIVE_OUTPUT_DIRECTORY "${_default_archive_dir}")
        endif ()
        if (NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY RUNTIME_OUTPUT_DIRECTORY "${_default_runtime_dir}")
        endif ()
        if (NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY LIBRARY_OUTPUT_DIRECTORY "${_default_library_dir}")
        endif ()
    endif ()
endfunction()

######################
# Feature detection  #
######################

include(CheckIncludeFile)
include(CheckSymbolExists)
include(CheckTypeSize)
include(CheckCSourceCompiles)
include(CMakePushCheckState)

foreach (_std_var CMAKE_C_STANDARD CMAKE_C_EXTENSIONS CMAKE_C_STANDARD_REQUIRED)
    if (DEFINED ${_std_var})
        set(_saved_has_${_std_var} TRUE)
        set(_saved_${_std_var} "${${_std_var}}")
    else ()
        set(_saved_has_${_std_var} FALSE)
    endif ()
endforeach ()

set(CMAKE_C_STANDARD 90)
if (NOT CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    set(CMAKE_C_EXTENSIONS OFF)
    if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
        set(CMAKE_C_STANDARD_REQUIRED ON)
    endif ()
endif ()

cmake_push_check_state()
if (_c89su_dos_watcom_c_flags)
    set(CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -mm -zm -zc -zt=128")
endif ()
if (NOT MSVC AND NOT CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    list(APPEND CMAKE_REQUIRED_DEFINITIONS "-D_GNU_SOURCE")
endif ()

if (NOT MSVC)
    check_include_file(strings.h C89STRINGUTILS_HAVE_STRINGS_H)
    check_include_file(sys/param.h C89STRINGUTILS_HAVE_SYS_PARAM_H)
endif ()
check_include_file(wchar.h C89STRINGUTILS_HAVE_WCHAR_H)

set(_string_headers "string.h")
if (C89STRINGUTILS_HAVE_STRINGS_H)
    list(APPEND _string_headers "strings.h")
endif ()

if (C89STRINGUTILS_HAVE_WCHAR_H)
    check_symbol_exists(wcscpy "wchar.h" C89STRINGUTILS_HAVE_WCSCPY)
    check_symbol_exists(wcsncpy "wchar.h" C89STRINGUTILS_HAVE_WCSNCPY)
    check_symbol_exists(vswprintf "wchar.h;stdarg.h" C89STRINGUTILS_HAVE_VSWPRINTF)
    check_symbol_exists(swprintf "wchar.h;stdarg.h" C89STRINGUTILS_HAVE_SWPRINTF)
endif ()

if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    check_symbol_exists(_vscprintf "stdio.h;stdarg.h" C89STRINGUTILS_HAVE__VSCPRINTF)
endif ()

set(_c89su_fallback_vars
        C89STRINGUTILS_HAVE_STRNCPY_S
        C89STRINGUTILS_HAVE_STRCPY_S
        C89STRINGUTILS_HAVE_STRNCAT_S
        C89STRINGUTILS_HAVE_STRCAT_S
        C89STRINGUTILS_HAVE_STRLCPY
        C89STRINGUTILS_HAVE_STRLCAT
        C89STRINGUTILS_HAVE_STRNLEN
        C89STRINGUTILS_HAVE_STRNLEN_S
        C89STRINGUTILS_HAVE_MEMCPY_S
        C89STRINGUTILS_HAVE_REALLOCARRAY
        C89STRINGUTILS_HAVE_TMPFILE_S
        C89STRINGUTILS_HAVE_FOPEN_S
        C89STRINGUTILS_HAVE_FREOPEN_S
        C89STRINGUTILS_HAVE_VSSCANF
        C89STRINGUTILS_HAVE_VSSCANF_S
        C89STRINGUTILS_HAVE_VFSCANF
        C89STRINGUTILS_HAVE_VFSCANF_S
        C89STRINGUTILS_HAVE_WCSCPY_S
        C89STRINGUTILS_HAVE_WCSNCPY_S
        C89STRINGUTILS_HAVE_VSWPRINTF_S
        C89STRINGUTILS_HAVE_SWPRINTF_S
        C89STRINGUTILS_HAVE_VSNPRINTF
        C89STRINGUTILS_HAVE__VSNPRINTF
        C89STRINGUTILS_HAVE_VSNPRINTF_S
        C89STRINGUTILS_HAVE__VSNPRINTF_S
        C89STRINGUTILS_HAVE_SNPRINTF_S
        C89STRINGUTILS_HAVE_VFPRINTF_S
        C89STRINGUTILS_HAVE_FPRINTF_S
        C89STRINGUTILS_HAVE_SNPRINTF
        C89STRINGUTILS_HAVE_STRNCASECMP
        C89STRINGUTILS_HAVE__STRNICMP
        C89STRINGUTILS_HAVE_STRCASECMP
        C89STRINGUTILS_HAVE__STRICMP
        C89STRINGUTILS_HAVE_STRNSTR
        C89STRINGUTILS_HAVE_STRCASESTR
        C89STRINGUTILS_HAVE_VASPRINTF
        C89STRINGUTILS_HAVE_ASPRINTF
        C89STRINGUTILS_HAVE_STRERROR_S
        C89STRINGUTILS_HAVE_STRERROR_R
        C89STRINGUTILS_STRERROR_R_CHAR_P
        C89STRINGUTILS_HAVE_VSNPRINTF_NULL
)

if (${PROJECT_PREFIX}_FORCE_FALLBACKS)
    foreach (_fb_var IN LISTS _c89su_fallback_vars)
        set(${_fb_var} OFF)
    endforeach ()
else ()
    check_symbol_exists(strncpy_s "string.h" C89STRINGUTILS_HAVE_STRNCPY_S)
    check_symbol_exists(strcpy_s "string.h" C89STRINGUTILS_HAVE_STRCPY_S)
    check_symbol_exists(strncat_s "string.h" C89STRINGUTILS_HAVE_STRNCAT_S)
    check_symbol_exists(strcat_s "string.h" C89STRINGUTILS_HAVE_STRCAT_S)
    check_symbol_exists(strnlen "string.h" C89STRINGUTILS_HAVE_STRNLEN)
    check_symbol_exists(strnlen_s "string.h" C89STRINGUTILS_HAVE_STRNLEN_S)
    check_symbol_exists(memcpy_s "string.h" C89STRINGUTILS_HAVE_MEMCPY_S)
    check_symbol_exists(tmpfile_s "stdio.h" C89STRINGUTILS_HAVE_TMPFILE_S)
    check_symbol_exists(fopen_s "stdio.h" C89STRINGUTILS_HAVE_FOPEN_S)
    check_symbol_exists(freopen_s "stdio.h" C89STRINGUTILS_HAVE_FREOPEN_S)
    check_symbol_exists(vsscanf "stdio.h;stdarg.h" C89STRINGUTILS_HAVE_VSSCANF)
    check_symbol_exists(vsscanf_s "stdio.h;stdarg.h" C89STRINGUTILS_HAVE_VSSCANF_S)
    check_symbol_exists(vfscanf "stdio.h;stdarg.h" C89STRINGUTILS_HAVE_VFSCANF)
    check_symbol_exists(vfscanf_s "stdio.h;stdarg.h" C89STRINGUTILS_HAVE_VFSCANF_S)
    check_symbol_exists(vsnprintf "stdio.h;stdarg.h" C89STRINGUTILS_HAVE_VSNPRINTF)
    check_symbol_exists(vsnprintf_s "stdio.h;stdarg.h" C89STRINGUTILS_HAVE_VSNPRINTF_S)
    check_symbol_exists(snprintf_s "stdio.h" C89STRINGUTILS_HAVE_SNPRINTF_S)
    check_symbol_exists(vfprintf_s "stdio.h;stdarg.h" C89STRINGUTILS_HAVE_VFPRINTF_S)
    check_symbol_exists(fprintf_s "stdio.h" C89STRINGUTILS_HAVE_FPRINTF_S)
    check_symbol_exists(snprintf "stdio.h" C89STRINGUTILS_HAVE_SNPRINTF)
    check_symbol_exists(strerror_s "string.h" C89STRINGUTILS_HAVE_STRERROR_S)

    if (C89STRINGUTILS_HAVE_WCHAR_H)
        check_symbol_exists(wcscpy_s "wchar.h" C89STRINGUTILS_HAVE_WCSCPY_S)
        check_symbol_exists(wcsncpy_s "wchar.h" C89STRINGUTILS_HAVE_WCSNCPY_S)
        check_symbol_exists(vswprintf_s "wchar.h;stdarg.h" C89STRINGUTILS_HAVE_VSWPRINTF_S)
        check_symbol_exists(swprintf_s "wchar.h;stdarg.h" C89STRINGUTILS_HAVE_SWPRINTF_S)
    endif ()

    if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        check_symbol_exists(_vsnprintf "stdio.h;stdarg.h" C89STRINGUTILS_HAVE__VSNPRINTF)
        check_symbol_exists(_vsnprintf_s "stdio.h;stdarg.h" C89STRINGUTILS_HAVE__VSNPRINTF_S)
        check_symbol_exists(_strnicmp "${_string_headers}" C89STRINGUTILS_HAVE__STRNICMP)
        check_symbol_exists(_stricmp "${_string_headers}" C89STRINGUTILS_HAVE__STRICMP)
    endif ()

    if (NOT MSVC)
        check_symbol_exists(strlcpy "string.h" C89STRINGUTILS_HAVE_STRLCPY)
        check_symbol_exists(strlcat "string.h" C89STRINGUTILS_HAVE_STRLCAT)
        check_symbol_exists(reallocarray "stdlib.h" C89STRINGUTILS_HAVE_REALLOCARRAY)
        check_symbol_exists(strncasecmp "${_string_headers}" C89STRINGUTILS_HAVE_STRNCASECMP)
        check_symbol_exists(strcasecmp "${_string_headers}" C89STRINGUTILS_HAVE_STRCASECMP)
        check_symbol_exists(strnstr "string.h" C89STRINGUTILS_HAVE_STRNSTR)
        check_symbol_exists(strcasestr "string.h" C89STRINGUTILS_HAVE_STRCASESTR)
        check_symbol_exists(vasprintf "stdio.h" C89STRINGUTILS_HAVE_VASPRINTF)
        check_symbol_exists(asprintf "stdio.h" C89STRINGUTILS_HAVE_ASPRINTF)
        check_symbol_exists(strerror_r "string.h" C89STRINGUTILS_HAVE_STRERROR_R)
    endif ()

    if (C89STRINGUTILS_HAVE_STRERROR_R)
        check_c_source_compiles([[
            #include <string.h>
            int main(void) {
                char buf[256];
                char c = *strerror_r(0, buf, sizeof(buf));
                return (int)c;
            }
        ]] C89STRINGUTILS_STRERROR_R_CHAR_P)
    endif ()

    if (C89STRINGUTILS_HAVE_VSNPRINTF)
        check_c_source_compiles([[
            #include <stdio.h>
            #include <stdarg.h>
            static int check_vsn(const char *fmt, ...) {
                int rc;
                va_list ap;
                va_start(ap, fmt);
                rc = vsnprintf((char *)0, 0, fmt, ap);
                va_end(ap);
                return rc;
            }
            int main(void) {
                return check_vsn("%d", 1) == 1 ? 0 : 1;
            }
        ]] C89STRINGUTILS_HAVE_VSNPRINTF_NULL)
    endif ()
endif ()

cmake_push_check_state()
if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set(CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -Wformat -Werror")
elseif (MSVC)
    set(CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} /W4 /WX")
endif ()

check_c_source_compiles([[
    #include <stdio.h>
    #include <stddef.h>
    int main(void) {
        char buf[32];
        size_t s = 0;
        #if defined(_MSC_VER) && _MSC_VER >= 1400
        return sprintf_s(buf, sizeof(buf), "%zu", s);
        #else
        return sprintf(buf, "%zu", s);
        #endif
    }
]] C89STRINGUTILS_HAVE_PRINTF_ZU)

check_c_source_compiles([[
    #include <stdio.h>
    #if defined(__GNUC__) || defined(__clang__)
    __extension__ typedef long long test_ll_t;
    #else
    typedef long long test_ll_t;
    #endif
    int main(void) {
        char buf[32];
        test_ll_t s = 0;
        #if defined(_MSC_VER) && _MSC_VER >= 1400
        return sprintf_s(buf, sizeof(buf), "%lld", s);
        #else
        return sprintf(buf, "%lld", s);
        #endif
    }
]] C89STRINGUTILS_HAVE_PRINTF_LLD)

if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    check_c_source_compiles([[
        #include <stdio.h>
        int main(void) {
            char buf[32];
            __int64 s = 0;
            #if defined(_MSC_VER) && _MSC_VER >= 1400
            return sprintf_s(buf, sizeof(buf), "%I64d", s);
            #else
            return sprintf(buf, "%I64d", s);
            #endif
        }
    ]] C89STRINGUTILS_HAVE_PRINTF_I64D)

    check_c_source_compiles([[
        #include <stdio.h>
        #include <stddef.h>
        int main(void) {
            char buf[32];
            size_t s = 0;
            #if defined(_MSC_VER) && _MSC_VER >= 1400
            return sprintf_s(buf, sizeof(buf), "%Iu", s);
            #else
            return sprintf(buf, "%Iu", s);
            #endif
        }
    ]] C89STRINGUTILS_HAVE_PRINTF_IU)
endif ()
cmake_pop_check_state()

check_c_source_compiles([[
    #include <stdarg.h>
    int main(void) { va_list a, b; va_copy(a, b); return 0; }
]] C89STRINGUTILS_HAVE_VA_COPY)

if (NOT MSVC)
    check_c_source_compiles([[
        #include <stdarg.h>
        int main(void) { va_list a, b; __va_copy(a, b); return 0; }
    ]] C89STRINGUTILS_HAVE___VA_COPY)

    check_c_source_compiles([[
        void my_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
        int main(void) { return 0; }
    ]] C89STRINGUTILS_HAVE_ATTR_FORMAT)

    check_c_source_compiles([[
        void my_func(const char *s) __attribute__((nonnull(1)));
        int main(void) { return 0; }
    ]] C89STRINGUTILS_HAVE_ATTR_NONNULL)
endif ()

if (WIN32 OR MSVC)
    check_c_source_compiles([[
        #include <sal.h>
        _Ret_notnull_ void* my_func(_In_z_ const char* s) { return (void*)s; }
        int main(void) { return 0; }
    ]] C89STRINGUTILS_HAVE_SAL)
endif ()

check_type_size("long long" C89STRINGUTILS_SIZEOF_LONG_LONG)
if (HAVE_C89STRINGUTILS_SIZEOF_LONG_LONG)
    set(C89STRINGUTILS_HAVE_LONG_LONG 1)
endif ()
if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    check_type_size("__int64" C89STRINGUTILS_SIZEOF___INT64)
    if (HAVE_C89STRINGUTILS_SIZEOF___INT64)
        set(C89STRINGUTILS_HAVE___INT64 1)
    endif ()
endif ()

check_c_source_compiles([[
    #include <errno.h>
    #include <stddef.h>
    int main(void) { errno_t e = 0; return (int)e; }
]] C89STRINGUTILS_HAVE_ERRNO_T)

check_c_source_compiles([[
    #include <stddef.h>
    int main(void) { rsize_t s = 0; return (int)s; }
]] C89STRINGUTILS_HAVE_RSIZE_T)

cmake_pop_check_state()

foreach (_std_var CMAKE_C_STANDARD CMAKE_C_EXTENSIONS CMAKE_C_STANDARD_REQUIRED)
    if (_saved_has_${_std_var})
        set(${_std_var} "${_saved_${_std_var}}")
    else ()
        unset(${_std_var})
    endif ()
    unset(_saved_has_${_std_var})
    unset(_saved_${_std_var})
endforeach ()

configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.h.in"
        "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.h"
)

if (CMAKE_INTERPROCEDURAL_OPTIMIZATION OR ${PROJECT_PREFIX}_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _c89su_ipo_supported)
else ()
    set(_c89su_ipo_supported FALSE)
endif ()

add_subdirectory("${PROJECT_NAME}")
if (_c89su_ipo_supported)
    set_property(TARGET "${PROJECT_NAME}" PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
endif ()

if (${PROJECT_PREFIX}_BUILD_TESTING)
    if (_c89su_is_top_level)
        include(CTest)
        file(WRITE "${PROJECT_BINARY_DIR}/CTestCustom.cmake"
            [[set(CTEST_CUSTOM_COVERAGE_EXCLUDE ".*tests/.*" ".*test_.*" ".*CMakeFiles.*" ".*greatest.*" ".*stb_sprintf\\.h")]] "\n"
        )
        if (BUILD_TESTING)
            add_subdirectory("${PROJECT_NAME}/tests")
        endif ()
    else ()
        enable_testing()
        add_subdirectory("${PROJECT_NAME}/tests")
    endif ()
endif ()

###########
# Install #
###########

if (${PROJECT_PREFIX}_INSTALL)
    install(
            FILES "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.h"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
    if (CMAKE_HOST_WIN32)
        include(InstallRequiredSystemLibraries)
    endif ()

    if (_c89su_is_top_level)
        set(CPACK_BUNDLE_NAME "${PROJECT_NAME}")
        set(CPACK_PACKAGE_VENDOR "Samuel Marks")
        set(CPACK_PACKAGE_DESCRIPTION "string functions from newer standards / common non-standards for C89")
        set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${CPACK_PACKAGE_DESCRIPTION}")
        if (APPLE)
            set(CPACK_BUNDLE_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist")
            set(CPACK_BUNDLE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BundleIcon.icns")
            set(CPACK_PACKAGE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CustomVolumeIcon.icns")
        endif ()
        set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/LICENSE.txt")
        set(CPACK_PACKAGE_VERSION_MAJOR "${${PROJECT_NAME}_VERSION_MAJOR}")
        set(CPACK_PACKAGE_VERSION_MINOR "${${PROJECT_NAME}_VERSION_MINOR}")
        set(CPACK_PACKAGE_VERSION_PATCH "${${PROJECT_NAME}_VERSION_PATCH}")
        set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/cmake/README.txt")
        set(CPACK_RESOURCE_FILE_WELCOME "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Welcome.txt")
        set(CPACK_PACKAGE_CONTACT "https://github.com/offscale/${PROJECT_NAME}")
        include(CPack)
    endif ()

    include(CMakePackageConfigHelpers)

    configure_package_config_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Config.cmake.in"
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
            INSTALL_DESTINATION "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}"
            NO_SET_AND_CHECK_MACRO
            NO_CHECK_REQUIRED_COMPONENTS_MACRO
    )

    write_basic_package_version_file(
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
            VERSION "${${PROJECT_NAME}_VERSION}"
            COMPATIBILITY AnyNewerVersion
    )
    install(FILES
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}")
endif ()
