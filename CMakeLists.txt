cmake_minimum_required(VERSION 3.15...4.0)

if (NOT DEFINED PROJECT_NAME AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    if (CMAKE_SYSTEM_NAME MATCHES "^(Windows|DOS)$")
        set(CMAKE_OSX_ARCHITECTURES "")
    endif ()
    if (CMAKE_SYSTEM_NAME STREQUAL "Windows" AND NOT DEFINED CMAKE_TRY_COMPILE_TARGET_TYPE)
        set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    endif ()
endif ()

project(
    c89stringutils
    VERSION 0.0.4
    DESCRIPTION "string functions from newer standards / common non-standards for C89"
    LANGUAGES C
)

if (NOT DEFINED PROJECT_IS_TOP_LEVEL)
    string(COMPARE EQUAL "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}" PROJECT_IS_TOP_LEVEL)
endif ()

if ((CMAKE_SYSTEM_NAME STREQUAL "DOS" OR NOT CMAKE_SIZEOF_VOID_P)
        AND NOT DEFINED CMAKE_INSTALL_LIBDIR)
    set(CMAKE_INSTALL_LIBDIR "lib" CACHE PATH "Object code libraries")
endif ()
include(GNUInstallDirs)

###########
# Options #
###########

if (PROJECT_IS_TOP_LEVEL)
    include(CTest)
    set(_c89su_default_testing "${BUILD_TESTING}")
else ()
    set(_c89su_default_testing OFF)
endif ()
foreach (_test_alias IN ITEMS
        C89STRINGUTILS_BUILD_TESTS
        C89STRINGUTILS_TESTING
        BUILD_TESTING_C89STRINGUTILS
        c89stringutils_TESTING
        BUILD_TESTING_c89stringutils)
    if (DEFINED ${_test_alias})
        set(_c89su_default_testing "${${_test_alias}}")
    endif ()
endforeach ()
unset(_test_alias)

set(_c89su_default_install "${PROJECT_IS_TOP_LEVEL}")
if (CMAKE_SYSTEM_NAME STREQUAL "DOS")
    set(_c89su_default_install OFF)
endif ()

option(C89STRINGUTILS_BUILD_TESTING "Build c89stringutils tests" "${_c89su_default_testing}")
option(C89STRINGUTILS_INSTALL "Generate install and packaging targets for c89stringutils" "${_c89su_default_install}")
option(C89STRINGUTILS_BUILD_AMALGAMATION "Generate STB-style single-file header amalgamation" OFF)
option(C89STRINGUTILS_FORCE_FALLBACKS "Force pure C89 fallbacks for coverage testing" OFF)
option(C89STRINGUTILS_USE_STATIC_CRT "Use static CRT (/MT, /MTd) on MSVC" OFF)
option(C89STRINGUTILS_USE_UNICODE "Use UNICODE charset definitions" OFF)
option(C89STRINGUTILS_MULTI_THREADED "Enable multi-threaded build mode" ON)
option(C89STRINGUTILS_LTO "Enable Link-Time Optimization (LTO)" OFF)
option(C89STRINGUTILS_COVERAGE "Enable code coverage instrumentation" OFF)
option(CODE_COVERAGE "Enable code coverage instrumentation" OFF)
unset(_c89su_default_testing)
unset(_c89su_default_install)

set(C89STRINGUTILS_CRT_LINKAGE "" CACHE STRING "MSVC CRT Linkage: Static, Shared, or empty for default")
set(C89STRINGUTILS_CHARSET "" CACHE STRING "Character set: UNICODE, ANSI, MBCS, or empty for default")
set(C89STRINGUTILS_THREADING "" CACHE STRING "Threading: Multi-threaded/ON, Single-threaded/OFF, or empty for default")
set(C89STRINGUTILS_MSVC_RTC "" CACHE STRING "MSVC Runtime Checks: RTC1, RTCs, RTCu, RTCsu, RTCus, OFF, or empty")

foreach (_c89su_opt IN ITEMS CRT_LINKAGE CHARSET THREADING MSVC_RTC)
    if (DEFINED "CDD_${_c89su_opt}" AND NOT "${CDD_${_c89su_opt}}" STREQUAL ""
            AND "${C89STRINGUTILS_${_c89su_opt}}" STREQUAL "")
        set(_C89SU_EFFECTIVE_${_c89su_opt} "${CDD_${_c89su_opt}}")
    else ()
        set(_C89SU_EFFECTIVE_${_c89su_opt} "${C89STRINGUTILS_${_c89su_opt}}")
    endif ()
endforeach ()
unset(_c89su_opt)

set(_C89SU_EFFECTIVE_LTO "${C89STRINGUTILS_LTO}")
if (DEFINED CDD_LTO AND CDD_LTO)
    set(_C89SU_EFFECTIVE_LTO ON)
endif ()

# Acknowledge shared CI matrix variables so CMake emits zero unused-CLI warnings
if (PROJECT_IS_TOP_LEVEL)
    foreach (_c89su_ci_var IN ITEMS
            BUILD_SHARED_LIBS
            CMAKE_BUILD_TYPE
            VCPKG_CRT_LINKAGE
            TARGET_ARCH
            CDD_CHARSET
            CDD_THREADING
            CDD_MSVC_RTC
            CDD_CRT_LINKAGE
            CDD_LTO
            CDD_DEPS
            C89STRINGUTILS_TESTING
            c89stringutils_TESTING
            FETCHCONTENT_SOURCE_DIR_AUTO-WIN-MSVC
            FETCHCONTENT_SOURCE_DIR_AUTO_WIN_MSVC
            FETCHCONTENT_SOURCE_DIR_C-ABSTRACT-HTTP
            FETCHCONTENT_SOURCE_DIR_C_ABSTRACT_HTTP
            FETCHCONTENT_SOURCE_DIR_C-ORM
            FETCHCONTENT_SOURCE_DIR_C_ORM
            FETCHCONTENT_SOURCE_DIR_C-STR-SPAN
            FETCHCONTENT_SOURCE_DIR_C_STR_SPAN
            FETCHCONTENT_SOURCE_DIR_C89STRINGUTILS
            FETCHCONTENT_SOURCE_DIR_CDD-C
            FETCHCONTENT_SOURCE_DIR_CDD_C
            FETCHCONTENT_SOURCE_DIR_CFS
            FETCHCONTENT_SOURCE_DIR_C_FS
            FETCHCONTENT_SOURCE_DIR_GREATEST
            FETCHCONTENT_SOURCE_DIR_PARSON)
        if (DEFINED ${_c89su_ci_var})
            set(_c89su_cli_ack "${${_c89su_ci_var}}")
        endif ()
    endforeach ()
    unset(_c89su_ci_var)
    unset(_c89su_cli_ack)
endif ()

string(REGEX REPLACE "^[/-]" "" _C89SU_RTC_CLEAN "${_C89SU_EFFECTIVE_MSVC_RTC}")
set(_C89SU_MSVC_RTC_ACTIVE FALSE)
if (_C89SU_RTC_CLEAN MATCHES "^RTC(1|s|u|su|us)$")
    set(_C89SU_MSVC_RTC_ACTIVE TRUE)
endif ()

if (MSVC)
    set(_c89su_strip_re "[/-]M[TD]d?")
    if (_C89SU_RTC_CLEAN MATCHES "^([Oo][Ff][Ff]|[Nn][Oo][Nn][Ee]|RTC(1|s|u|su|us))$")
        string(APPEND _c89su_strip_re "|[/-]RTC[1csu]+")
    endif ()
    string(REGEX REPLACE "[/-]W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
    foreach (_cfg "" _DEBUG _RELEASE _MINSIZEREL _RELWITHDEBINFO)
        if (DEFINED CMAKE_C_FLAGS${_cfg})
            string(REGEX REPLACE "${_c89su_strip_re}" "" CMAKE_C_FLAGS${_cfg} "${CMAKE_C_FLAGS${_cfg}}")
        endif ()
    endforeach ()
    unset(_c89su_strip_re)
    unset(_cfg)
endif ()

########################
# Target configuration #
########################

function(_c89stringutils_dos16_flags out_c_flags out_link_flag)
    set(_c_flags "")
    set(_link_flag "")
    if (CMAKE_SYSTEM_NAME STREQUAL "DOS" AND CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        get_filename_component(_ow_cc "${CMAKE_C_COMPILER}" NAME)
        if (_ow_cc MATCHES [[^wcl(\.exe)?$]])
            if (NOT CMAKE_C_FLAGS MATCHES "(^| )-m[smlchf]( |$)")
                set(_c_flags -mm -zm -zc -zt=128)
            endif ()
            if (NOT CMAKE_EXE_LINKER_FLAGS MATCHES "stack=")
                set(_link_flag "option stack=16384")
            endif ()
        endif ()
    endif ()
    set("${out_c_flags}" "${_c_flags}" PARENT_SCOPE)
    set("${out_link_flag}" "${_link_flag}" PARENT_SCOPE)
endfunction()

function(c89stringutils_configure_target target_name)
    get_target_property(_target_type "${target_name}" TYPE)

    set_target_properties("${target_name}" PROPERTIES
        C_STANDARD 90
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
    )
    if ("c_std_90" IN_LIST CMAKE_C_COMPILE_FEATURES
            AND DEFINED CMAKE_C90_STANDARD_COMPILE_OPTION
            AND NOT CMAKE_C_COMPILER_ID MATCHES "Watcom")
        target_compile_features("${target_name}" PRIVATE c_std_90)
    endif ()
    if (NOT CMAKE_C_COMPILER_ID MATCHES "Watcom")
        set_property(TARGET "${target_name}" PROPERTY C_EXTENSIONS OFF)
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
            set_property(TARGET "${target_name}" PROPERTY C_STANDARD_REQUIRED ON)
        endif ()
    endif ()

    if (CMAKE_C_COMPILER_ID MATCHES "^(ARMClang|AppleClang|Clang|GNU|LCC)$")
        target_compile_options("${target_name}" PRIVATE
            -Werror -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Wconversion
            -Wsign-conversion -Wcast-align -Wundef -Wpointer-arith -Wcast-qual
            -Wwrite-strings
            "$<$<COMPILE_LANGUAGE:C>:-Wstrict-prototypes;-Wold-style-definition;-Wmissing-prototypes;-Wmissing-declarations;-Wdeclaration-after-statement>"
        )
        if (CMAKE_C_COMPILER_ID MATCHES "Clang")
            target_compile_options("${target_name}" PRIVATE
                -Wdocumentation
                -Wshorten-64-to-32
                "$<$<COMPILE_LANGUAGE:C>:-Wc99-extensions;-Wc11-extensions>"
            )
        endif ()
        if (PROJECT_IS_TOP_LEVEL AND (C89STRINGUTILS_COVERAGE OR CODE_COVERAGE
                OR CMAKE_C_FLAGS MATCHES "--coverage|-ftest-coverage"))
            if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
                target_compile_options("${target_name}" PRIVATE
                    "$<$<CONFIG:Debug>:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=0;-fno-builtin>"
                )
            endif ()
            target_compile_options("${target_name}" PRIVATE
                "$<$<CONFIG:Debug>:-fprofile-arcs;-ftest-coverage>"
            )
            target_link_options("${target_name}" PRIVATE
                "$<$<CONFIG:Debug>:--coverage>"
            )
        endif ()
    elseif (CMAKE_C_COMPILER_ID MATCHES "Watcom")
        target_compile_options("${target_name}" PRIVATE -w4 -we)
        if (CMAKE_SYSTEM_NAME STREQUAL "DOS")
            target_compile_options("${target_name}" PRIVATE -d0)
            if (_target_type STREQUAL "EXECUTABLE")
                target_link_options("${target_name}" PRIVATE "SHELL:option eliminate")
            endif ()
        endif ()
    elseif (MSVC)
        target_compile_options("${target_name}" PRIVATE -W4 -WX)
        if (CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL "19.10")
            target_compile_options("${target_name}" PRIVATE -permissive-)
        endif ()
        if (NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
            if (_target_type MATCHES "^(EXECUTABLE|SHARED_LIBRARY)$")
                target_link_options("${target_name}" PRIVATE "/MANIFEST:NO")
            endif ()
            if (POLICY CMP0141 AND (NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
                    OR CMAKE_MSVC_DEBUG_INFORMATION_FORMAT STREQUAL ""))
                set_property(TARGET "${target_name}" PROPERTY
                    MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
            endif ()
        endif ()

        string(TOUPPER "${_C89SU_EFFECTIVE_CRT_LINKAGE}" _crt_upper)
        if (_crt_upper STREQUAL "MULTITHREADED")
            set(_msvc_rt "MultiThreaded")
        elseif (_crt_upper STREQUAL "MULTITHREADEDDEBUG")
            set(_msvc_rt "MultiThreadedDebug")
        elseif (_crt_upper MATCHES "^(STATIC|[/-]?MTD?)$" OR C89STRINGUTILS_USE_STATIC_CRT)
            set(_msvc_rt "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        elseif (_crt_upper STREQUAL "MULTITHREADEDDLL")
            set(_msvc_rt "MultiThreadedDLL")
        elseif (_crt_upper STREQUAL "MULTITHREADEDDEBUGDLL")
            set(_msvc_rt "MultiThreadedDebugDLL")
        elseif (_crt_upper MATCHES "^(SHARED|DYNAMIC|[/-]?MDD?)$")
            set(_msvc_rt "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
        elseif (DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND NOT CMAKE_MSVC_RUNTIME_LIBRARY STREQUAL "")
            set(_msvc_rt "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        elseif ((DEFINED VCPKG_CRT_LINKAGE AND VCPKG_CRT_LINKAGE STREQUAL "static")
                OR (DEFINED VCPKG_TARGET_TRIPLET AND VCPKG_TARGET_TRIPLET MATCHES "-static$" AND NOT DEFINED VCPKG_CRT_LINKAGE))
            set(_msvc_rt "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        else ()
            set(_msvc_rt "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
        endif ()
        set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_LIBRARY "${_msvc_rt}")

        set(_cmp0184 "")
        if (POLICY CMP0184)
            cmake_policy(GET CMP0184 _cmp0184)
        endif ()
        if (_C89SU_RTC_CLEAN MATCHES "^([Oo][Ff][Ff]|[Nn][Oo][Nn][Ee]|RTC(1|s|u|su|us))$")
            if (_cmp0184 STREQUAL "NEW")
                set(_rtc_prop "")
                if (_C89SU_RTC_CLEAN MATCHES "^RTC(1|su|us)$")
                    set(_rtc_prop "$<$<CONFIG:Debug>:StackFrameErrorCheck;UninitializedVariable>")
                elseif (_C89SU_RTC_CLEAN STREQUAL "RTCs")
                    set(_rtc_prop "$<$<CONFIG:Debug>:StackFrameErrorCheck>")
                elseif (_C89SU_RTC_CLEAN STREQUAL "RTCu")
                    set(_rtc_prop "$<$<CONFIG:Debug>:UninitializedVariable>")
                endif ()
                set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_CHECKS "${_rtc_prop}")
                if (_C89SU_MSVC_RTC_ACTIVE)
                    target_compile_options("${target_name}" PRIVATE "$<$<CONFIG:Debug>:/Od;/Ob0>")
                endif ()
            elseif (_C89SU_MSVC_RTC_ACTIVE)
                target_compile_options("${target_name}" PRIVATE "$<$<CONFIG:Debug>:/Od;/Ob0;/${_C89SU_RTC_CLEAN}>")
            endif ()
        endif ()
    endif ()

    string(TOUPPER "${_C89SU_EFFECTIVE_CHARSET}" _charset_upper)
    if (_charset_upper MATCHES "^(UNICODE|ON|TRUE|1)$" OR C89STRINGUTILS_USE_UNICODE)
        target_compile_definitions("${target_name}" PRIVATE UNICODE _UNICODE)
    elseif (_charset_upper MATCHES "^(ANSI|_?MBCS)$" AND (WIN32 OR MSVC))
        target_compile_definitions("${target_name}" PRIVATE _MBCS)
    endif ()

    string(TOUPPER "${_C89SU_EFFECTIVE_THREADING}" _threading_upper)
    set(_use_mt "${C89STRINGUTILS_MULTI_THREADED}")
    if (_threading_upper MATCHES "^(ON|TRUE|1|MULTI|MULTI[-_]?THREADED)$")
        set(_use_mt TRUE)
    elseif (_threading_upper MATCHES "^(OFF|FALSE|0|SINGLE|SINGLE[-_]?THREADED)$")
        set(_use_mt FALSE)
    endif ()
    if (_use_mt)
        target_compile_definitions("${target_name}" PRIVATE
            C89STRINGUTILS_MULTI_THREADED=1
            GREATEST_MULTI_THREADED=1
        )
        if (NOT WIN32 AND NOT MSVC AND NOT CMAKE_SYSTEM_NAME STREQUAL "DOS")
            set(THREADS_PREFER_PTHREAD_FLAG ON)
            find_package(Threads QUIET)
            if (Threads_FOUND)
                target_link_libraries("${target_name}" PRIVATE Threads::Threads)
            endif ()
        endif ()
    else ()
        target_compile_definitions("${target_name}" PRIVATE
            C89STRINGUTILS_SINGLE_THREADED=1
            GREATEST_SINGLE_THREADED=1
        )
    endif ()

    _c89stringutils_dos16_flags(_dos_c_flags _dos_link_flag)
    if (_dos_c_flags)
        target_compile_options("${target_name}" PRIVATE ${_dos_c_flags})
    endif ()
    if (_dos_link_flag AND _target_type STREQUAL "EXECUTABLE")
        target_link_options("${target_name}" PRIVATE "SHELL:${_dos_link_flag}")
    endif ()

    if (MSVC AND _C89SU_MSVC_RTC_ACTIVE)
        set_property(TARGET "${target_name}" PROPERTY INTERPROCEDURAL_OPTIMIZATION FALSE)
    elseif ((_C89SU_EFFECTIVE_LTO OR CMAKE_INTERPROCEDURAL_OPTIMIZATION)
            AND NOT CMAKE_C_COMPILER_ID MATCHES "Watcom"
            AND NOT CMAKE_SYSTEM_NAME STREQUAL "DOS")
        if (NOT DEFINED _C89STRINGUTILS_IPO_SUPPORTED)
            include(CheckIPOSupported)
            check_ipo_supported(RESULT _ipo_ok LANGUAGES C)
            set(_C89STRINGUTILS_IPO_SUPPORTED "${_ipo_ok}" CACHE INTERNAL "IPO support")
        endif ()
        set_property(TARGET "${target_name}" PROPERTY INTERPROCEDURAL_OPTIMIZATION "${_C89STRINGUTILS_IPO_SUPPORTED}")
    endif ()

    if (PROJECT_IS_TOP_LEVEL)
        if (WIN32 OR CYGWIN OR MSYS OR CMAKE_SYSTEM_NAME STREQUAL "DOS")
            set(_lib_dir "${PROJECT_BINARY_DIR}")
            set(_bin_dir "${PROJECT_BINARY_DIR}")
        else ()
            set(_lib_dir "${PROJECT_BINARY_DIR}/lib")
            set(_bin_dir "${PROJECT_BINARY_DIR}/bin")
        endif ()
        if (NOT DEFINED CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY ARCHIVE_OUTPUT_DIRECTORY "${_lib_dir}")
        endif ()
        if (NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY LIBRARY_OUTPUT_DIRECTORY "${_lib_dir}")
        endif ()
        if (NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY RUNTIME_OUTPUT_DIRECTORY "${_bin_dir}")
        endif ()
    endif ()
endfunction()

#####################
# Feature detection #
#####################

function(_c89stringutils_generate_config out_header)
    if (MSVC)
        set(C89STRINGUTILS_HAVE_WCHAR_H ON)
        set(C89STRINGUTILS_HAVE_VSWPRINTF ON)
        set(C89STRINGUTILS_HAVE__VSCPRINTF ON)
        set(C89STRINGUTILS_HAVE_PRINTF_I64D ON)
        set(C89STRINGUTILS_HAVE_PRINTF_IU ON)
        set(C89STRINGUTILS_HAVE___INT64 ON)
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1310)
            set(C89STRINGUTILS_HAVE_LONG_LONG ON)
        endif ()
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1400)
            set(C89STRINGUTILS_HAVE_ERRNO_T ON)
        endif ()
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1900)
            set(C89STRINGUTILS_HAVE_PRINTF_ZU ON)
            set(C89STRINGUTILS_HAVE_PRINTF_LLD ON)
        endif ()
        if (NOT C89STRINGUTILS_FORCE_FALLBACKS)
            set(C89STRINGUTILS_HAVE__VSNPRINTF ON)
            set(C89STRINGUTILS_HAVE__STRNICMP ON)
            set(C89STRINGUTILS_HAVE__STRICMP ON)
            if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1400)
                set(C89STRINGUTILS_HAVE_VSNPRINTF_S ON)
                set(C89STRINGUTILS_HAVE__VSNPRINTF_S ON)
                set(C89STRINGUTILS_HAVE_VFPRINTF_S ON)
                set(C89STRINGUTILS_HAVE_FPRINTF_S ON)
                set(C89STRINGUTILS_HAVE_STRNCPY_S ON)
                set(C89STRINGUTILS_HAVE_STRCPY_S ON)
                set(C89STRINGUTILS_HAVE_STRCAT_S ON)
                set(C89STRINGUTILS_HAVE_STRNCAT_S ON)
                set(C89STRINGUTILS_HAVE_STRNLEN ON)
                set(C89STRINGUTILS_HAVE_STRNLEN_S ON)
                set(C89STRINGUTILS_HAVE_MEMCPY_S ON)
                set(C89STRINGUTILS_HAVE_TMPFILE_S ON)
                set(C89STRINGUTILS_HAVE_FOPEN_S ON)
                set(C89STRINGUTILS_HAVE_FREOPEN_S ON)
                set(C89STRINGUTILS_HAVE_STRERROR_S ON)
            endif ()
            if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1800)
                set(C89STRINGUTILS_HAVE_VSSCANF ON)
                set(C89STRINGUTILS_HAVE_VSSCANF_S ON)
                set(C89STRINGUTILS_HAVE_VFSCANF ON)
                set(C89STRINGUTILS_HAVE_VFSCANF_S ON)
            endif ()
            if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1900)
                set(C89STRINGUTILS_HAVE_VSNPRINTF ON)
                set(C89STRINGUTILS_HAVE_VSNPRINTF_NULL ON)
            endif ()
        endif ()
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.h.in"
            "${out_header}"
        )
        return()
    endif ()

    include(CheckIncludeFile)
    include(CheckSymbolExists)
    include(CheckCSourceCompiles)
    include(CMakePushCheckState)

    set(CMAKE_C_STANDARD 90)
    if ("c_std_90" IN_LIST CMAKE_C_COMPILE_FEATURES AND DEFINED CMAKE_C90_STANDARD_COMPILE_OPTION)
        set(CMAKE_C_EXTENSIONS OFF)
        set(CMAKE_C_STANDARD_REQUIRED ON)
    endif ()

    cmake_push_check_state()
    _c89stringutils_dos16_flags(_dos_c_flags _dos_link_flag)
    if (_dos_c_flags)
        string(REPLACE ";" " " _dos_c_str "${_dos_c_flags}")
        set(CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} ${_dos_c_str}")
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
        check_symbol_exists(vswprintf "wchar.h;stdarg.h" C89STRINGUTILS_HAVE_VSWPRINTF)
    endif ()
    if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        check_symbol_exists(_vscprintf "stdio.h;stdarg.h" C89STRINGUTILS_HAVE__VSCPRINTF)
    endif ()

    macro(_c89su_check_symbols headers)
        foreach (_sym ${ARGN})
            string(TOUPPER "${_sym}" _sym_upper)
            if (C89STRINGUTILS_FORCE_FALLBACKS)
                set("C89STRINGUTILS_HAVE_${_sym_upper}" OFF)
            else ()
                check_symbol_exists("${_sym}" "${headers}" "C89STRINGUTILS_HAVE_${_sym_upper}")
            endif ()
        endforeach ()
    endmacro()

    _c89su_check_symbols("string.h"
        strncpy_s strcpy_s strncat_s strcat_s strnlen strnlen_s memcpy_s strerror_s
    )
    _c89su_check_symbols("stdio.h"
        tmpfile_s fopen_s freopen_s snprintf_s fprintf_s
    )
    _c89su_check_symbols("stdio.h;stdarg.h"
        vsscanf vsscanf_s vfscanf vfscanf_s vsnprintf vsnprintf_s vfprintf_s
    )
    if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        _c89su_check_symbols("stdio.h;stdarg.h" _vsnprintf _vsnprintf_s)
        _c89su_check_symbols("${_string_headers}" _strnicmp _stricmp)
    endif ()
    if (NOT MSVC)
        _c89su_check_symbols("string.h" strlcpy strlcat strnstr strcasestr strerror_r)
        _c89su_check_symbols("${_string_headers}" strncasecmp strcasecmp)
        _c89su_check_symbols("stdlib.h" reallocarray)
        _c89su_check_symbols("stdio.h" vasprintf asprintf)
    endif ()

    if (C89STRINGUTILS_FORCE_FALLBACKS)
        set(C89STRINGUTILS_STRERROR_R_CHAR_P OFF)
        set(C89STRINGUTILS_HAVE_VSNPRINTF_NULL OFF)
    else ()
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

    macro(_c89su_check_printf_fmt out_var decl fmt)
        check_c_source_compiles("
            #include <stdio.h>
            #include <stddef.h>
            int main(void) {
                char buf[32];
                ${decl}
                #if defined(_MSC_VER) && _MSC_VER >= 1400
                return sprintf_s(buf, sizeof(buf), \"${fmt}\", s);
                #else
                return sprintf(buf, \"${fmt}\", s);
                #endif
            }
        " "${out_var}")
    endmacro()

    _c89su_check_printf_fmt(C89STRINGUTILS_HAVE_PRINTF_ZU "size_t s = 0;" "%zu")
    _c89su_check_printf_fmt(
        C89STRINGUTILS_HAVE_PRINTF_LLD
        "#if defined(__GNUC__) || defined(__clang__)\n__extension__\n#endif\nlong long s = 0;"
        "%lld"
    )
    if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        _c89su_check_printf_fmt(C89STRINGUTILS_HAVE_PRINTF_I64D "__int64 s = 0;" "%I64d")
        _c89su_check_printf_fmt(C89STRINGUTILS_HAVE_PRINTF_IU "size_t s = 0;" "%Iu")
    endif ()
    cmake_pop_check_state()

    if (NOT MSVC)
        check_c_source_compiles([[
            void my_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
            int main(void) { return 0; }
        ]] C89STRINGUTILS_HAVE_ATTR_FORMAT)

        check_c_source_compiles([[
            void my_func(const char *s) __attribute__((nonnull(1)));
            int main(void) { return 0; }
        ]] C89STRINGUTILS_HAVE_ATTR_NONNULL)
    endif ()

    check_c_source_compiles([[
        #if defined(__GNUC__) || defined(__clang__)
        __extension__ typedef long long c89su_ll_t;
        #else
        typedef long long c89su_ll_t;
        #endif
        int main(void) { c89su_ll_t x = 0; return (int)x; }
    ]] C89STRINGUTILS_HAVE_LONG_LONG)

    if (WIN32 OR MSVC OR CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        check_c_source_compiles([[
            int main(void) { __int64 x = 0; return (int)x; }
        ]] C89STRINGUTILS_HAVE___INT64)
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

    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.h.in"
        "${out_header}"
    )
endfunction()

_c89stringutils_generate_config("${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.h")

###########
# Targets #
###########

add_subdirectory(c89stringutils)

if (C89STRINGUTILS_BUILD_TESTING)
    enable_testing()
    if (PROJECT_IS_TOP_LEVEL)
        file(WRITE "${PROJECT_BINARY_DIR}/CTestCustom.cmake"
            [[set(CTEST_CUSTOM_COVERAGE_EXCLUDE ".*tests/.*" ".*test_.*" ".*CMakeFiles.*" ".*greatest.*" ".*stb_sprintf\.h" ".*_amalgamation\.h")]] "\n"
        )
    endif ()
    add_subdirectory(c89stringutils/tests)
endif ()

#############
# Packaging #
#############

if (C89STRINGUTILS_INSTALL AND PROJECT_IS_TOP_LEVEL)
    if (CMAKE_HOST_WIN32)
        include(InstallRequiredSystemLibraries)
    endif ()
    set(CPACK_BUNDLE_NAME "${PROJECT_NAME}")
    set(CPACK_PACKAGE_VENDOR "Samuel Marks")
    set(CPACK_PACKAGE_DESCRIPTION "${PROJECT_DESCRIPTION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
    set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
    set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
    set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
    set(CPACK_PACKAGE_CONTACT "https://github.com/offscale/${PROJECT_NAME}")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/LICENSE.txt")
    set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/cmake/README.txt")
    set(CPACK_RESOURCE_FILE_WELCOME "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Welcome.txt")
    if (APPLE)
        set(CPACK_BUNDLE_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist")
        set(CPACK_BUNDLE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BundleIcon.icns")
        set(CPACK_PACKAGE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CustomVolumeIcon.icns")
    endif ()
    include(CPack)
endif ()
