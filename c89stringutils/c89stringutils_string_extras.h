/**
 * @file c89stringutils_string_extras.h
 * @brief string functions helpful on Linux (and sometimes BSD)
 * are now made available on other platforms (Windows, SunOS, &etc.)
 */

#ifndef C89STRINGUTILS_STRING_EXTRAS_H
#define C89STRINGUTILS_STRING_EXTRAS_H

/* clang-format off */
#ifdef C89STRINGUTILS_NO_CMAKE_CONFIG
#ifndef C89STRINGUTILS_EXPORT
#if defined(_WIN32)
/** @brief Export macro when building or using the shared library on Windows */
#define C89STRINGUTILS_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
/** @brief Export macro for default symbol visibility */
#define C89STRINGUTILS_EXPORT __attribute__((visibility("default")))
#else
/** @brief Export macro fallback for compilers without visibility attributes */
#define C89STRINGUTILS_EXPORT
#endif
#endif

/* Standalone feature detection when CMake is not used */
#if defined(__INTEL_COMPILER)
# if defined(_WIN32)
#  define C89STRINGUTILS_HAVE__VSNPRINTF 1
#  define C89STRINGUTILS_HAVE__VSCPRINTF 1
#  define C89STRINGUTILS_HAVE__STRNICMP 1
#  define C89STRINGUTILS_HAVE__STRICMP 1
#  define C89STRINGUTILS_HAVE_PRINTF_I64D 1
#  define C89STRINGUTILS_HAVE_PRINTF_IU 1
#  define C89STRINGUTILS_HAVE___INT64 1
#  define C89STRINGUTILS_HAVE_SAL 1
#  define C89STRINGUTILS_HAVE_VSSCANF 1
#  define C89STRINGUTILS_HAVE_VFSCANF 1
#  if defined(_MSC_VER) && _MSC_VER >= 1400
#   define C89STRINGUTILS_HAVE_SPRINTF_S 1
#   define C89STRINGUTILS_HAVE_VSNPRINTF_S 1
#   define C89STRINGUTILS_HAVE__VSNPRINTF_S 1
#   define C89STRINGUTILS_HAVE_SNPRINTF_S 1
#   define C89STRINGUTILS_HAVE__SNPRINTF_S 1
#   define C89STRINGUTILS_HAVE_STRERROR_S 1
#   define C89STRINGUTILS_HAVE_STRCPY_S 1
#   define C89STRINGUTILS_HAVE_STRNCPY_S 1
#   define C89STRINGUTILS_HAVE_STRCAT_S 1
#   define C89STRINGUTILS_HAVE_STRNCAT_S 1
#   define C89STRINGUTILS_HAVE_STRNLEN_S 1
#   define C89STRINGUTILS_HAVE_MEMCPY_S 1
#   define C89STRINGUTILS_HAVE_FOPEN_S 1
#   define C89STRINGUTILS_HAVE_FREOPEN_S 1
#   define C89STRINGUTILS_HAVE_TMPFILE_S 1
#   define C89STRINGUTILS_HAVE_VSSCANF_S 1
#   define C89STRINGUTILS_HAVE_VFSCANF_S 1
#  endif
# else
#  define C89STRINGUTILS_HAVE_VSNPRINTF 1
#  define C89STRINGUTILS_HAVE_SNPRINTF 1
#  define C89STRINGUTILS_HAVE_LONG_LONG 1
#  define C89STRINGUTILS_HAVE_STRNCASECMP 1
#  define C89STRINGUTILS_HAVE_STRCASECMP 1
#  define C89STRINGUTILS_HAVE_PRINTF_ZU 1
#  define C89STRINGUTILS_HAVE_PRINTF_LLD 1
# endif
#elif defined(__TINYC__)
# define C89STRINGUTILS_HAVE_VSNPRINTF 1
# define C89STRINGUTILS_HAVE_SNPRINTF 1
# define C89STRINGUTILS_HAVE_LONG_LONG 1
# define C89STRINGUTILS_HAVE_PRINTF_LLD 1
# if defined(_WIN32)
#  define C89STRINGUTILS_HAVE__VSNPRINTF 1
#  define C89STRINGUTILS_HAVE__VSCPRINTF 1
#  define C89STRINGUTILS_HAVE__STRNICMP 1
#  define C89STRINGUTILS_HAVE__STRICMP 1
#  define C89STRINGUTILS_HAVE_PRINTF_I64D 1
#  define C89STRINGUTILS_HAVE_PRINTF_IU 1
# endif
#elif defined(__SUNPRO_C)
# define C89STRINGUTILS_HAVE_VSNPRINTF 1
# define C89STRINGUTILS_HAVE_SNPRINTF 1
# define C89STRINGUTILS_HAVE_LONG_LONG 1
# define C89STRINGUTILS_HAVE_WCHAR_H 1
# define C89STRINGUTILS_HAVE_PRINTF_ZU 1
# define C89STRINGUTILS_HAVE_PRINTF_LLD 1
#elif defined(__WATCOMC__)
# define C89STRINGUTILS_HAVE_VSNPRINTF 1
# define C89STRINGUTILS_HAVE_SNPRINTF 1
# define C89STRINGUTILS_HAVE_VSNPRINTF_NULL 1
# define C89STRINGUTILS_HAVE_VSSCANF 1
# define C89STRINGUTILS_HAVE_VFSCANF 1
# define C89STRINGUTILS_HAVE_WCHAR_H 1
# define C89STRINGUTILS_HAVE_WCSCPY 1
# define C89STRINGUTILS_HAVE_WCSNCPY 1
# define C89STRINGUTILS_HAVE_VSWPRINTF 1
# define C89STRINGUTILS_HAVE_SWPRINTF 1
# define C89STRINGUTILS_HAVE_PRINTF_ZU 1
# define C89STRINGUTILS_HAVE_PRINTF_LLD 1
# define C89STRINGUTILS_HAVE_LONG_LONG 1
# define C89STRINGUTILS_HAVE_STRLCPY 1
# define C89STRINGUTILS_HAVE_STRLCAT 1
# define C89STRINGUTILS_HAVE_STRINGS_H 1
# define C89STRINGUTILS_HAVE_STRNCASECMP 1
# define C89STRINGUTILS_HAVE_STRCASECMP 1
#elif defined(__BORLANDC__)
/* Rely on fallbacks */
#elif defined(_MSC_VER)
#define C89STRINGUTILS_HAVE__VSNPRINTF 1
#define C89STRINGUTILS_HAVE__VSCPRINTF 1
#define C89STRINGUTILS_HAVE__STRNICMP 1
#define C89STRINGUTILS_HAVE__STRICMP 1
#if _MSC_VER >= 1400 /* MSVC 2005+ */
#define C89STRINGUTILS_HAVE_ERRNO_T 1
#define C89STRINGUTILS_HAVE_SPRINTF_S 1
#define C89STRINGUTILS_HAVE_VSNPRINTF_S 1
#define C89STRINGUTILS_HAVE__VSNPRINTF_S 1
#define C89STRINGUTILS_HAVE_SNPRINTF_S 1
#define C89STRINGUTILS_HAVE__SNPRINTF_S 1
#define C89STRINGUTILS_HAVE_STRERROR_S 1
#define C89STRINGUTILS_HAVE_STRCPY_S 1
#define C89STRINGUTILS_HAVE_STRNCPY_S 1
#define C89STRINGUTILS_HAVE_STRCAT_S 1
#define C89STRINGUTILS_HAVE_STRNCAT_S 1
#define C89STRINGUTILS_HAVE_STRNLEN_S 1
#define C89STRINGUTILS_HAVE_MEMCPY_S 1
#define C89STRINGUTILS_HAVE_FOPEN_S 1
#define C89STRINGUTILS_HAVE_FREOPEN_S 1
#define C89STRINGUTILS_HAVE_TMPFILE_S 1
#define C89STRINGUTILS_HAVE_WCSCPY_S 1
#define C89STRINGUTILS_HAVE_WCSNCPY_S 1
#define C89STRINGUTILS_HAVE_VSWPRINTF_S 1
#define C89STRINGUTILS_HAVE_SWPRINTF_S 1
#define C89STRINGUTILS_HAVE_VFPRINTF_S 1
#define C89STRINGUTILS_HAVE_FPRINTF_S 1
#endif
#if _MSC_VER >= 1800 /* MSVC 2013+ */
#define C89STRINGUTILS_HAVE_VSSCANF 1
#define C89STRINGUTILS_HAVE_VFSCANF 1
#define C89STRINGUTILS_HAVE_VSSCANF_S 1
#define C89STRINGUTILS_HAVE_VFSCANF_S 1
#endif
#define C89STRINGUTILS_HAVE_WCHAR_H 1
#define C89STRINGUTILS_HAVE_WCSCPY 1
#define C89STRINGUTILS_HAVE_WCSNCPY 1
#define C89STRINGUTILS_HAVE_VSWPRINTF 1
#define C89STRINGUTILS_HAVE_SWPRINTF 1
#define C89STRINGUTILS_HAVE_PRINTF_I64D 1
#define C89STRINGUTILS_HAVE_PRINTF_IU 1
#define C89STRINGUTILS_HAVE___INT64 1
#define C89STRINGUTILS_HAVE_SAL 1
#elif defined(__GNUC__) || defined(__clang__)
#define C89STRINGUTILS_HAVE_VSNPRINTF 1
#define C89STRINGUTILS_HAVE_SNPRINTF 1
#if (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || !defined(__STRICT_ANSI__)
#define C89STRINGUTILS_HAVE_VA_COPY 1
#endif
#define C89STRINGUTILS_HAVE___VA_COPY 1
#define C89STRINGUTILS_HAVE_ATTR_FORMAT 1
#define C89STRINGUTILS_HAVE_ATTR_NONNULL 1
#define C89STRINGUTILS_HAVE_TYPEOF 1
#define C89STRINGUTILS_HAVE_PRINTF_ZU 1
#define C89STRINGUTILS_HAVE_PRINTF_LLD 1
#define C89STRINGUTILS_HAVE_LONG_LONG 1
#define C89STRINGUTILS_HAVE_WCHAR_H 1
#endif

/* Unix/POSIX detection */
#if defined(__unix__) || defined(__APPLE__) || defined(__linux__) || defined(__CYGWIN__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__) || defined(__sun) || defined(__BIONIC__)
#if !defined(C89STRINGUTILS_HAVE_STRNCASECMP)
#define C89STRINGUTILS_HAVE_STRNCASECMP 1
#endif
#if !defined(C89STRINGUTILS_HAVE_STRCASECMP)
#define C89STRINGUTILS_HAVE_STRCASECMP 1
#endif
#if defined(_GNU_SOURCE) || defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__)
#define C89STRINGUTILS_HAVE_VASPRINTF 1
#define C89STRINGUTILS_HAVE_ASPRINTF 1
#endif
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__) || defined(__BIONIC__)
#define C89STRINGUTILS_HAVE_STRLCPY 1
#define C89STRINGUTILS_HAVE_STRLCAT 1
#define C89STRINGUTILS_HAVE_STRNSTR 1
#define C89STRINGUTILS_HAVE_STRCASESTR 1
#endif
#if defined(__linux__) || defined(__CYGWIN__)
#if (_POSIX_C_SOURCE >= 200112L) || defined(_XOPEN_SOURCE) || defined(_GNU_SOURCE)
#define C89STRINGUTILS_HAVE_STRERROR_R 1
#endif
#if defined(_GNU_SOURCE)
#define C89STRINGUTILS_STRERROR_R_CHAR_P 1
#define C89STRINGUTILS_HAVE_STRCASESTR 1
#endif
#define C89STRINGUTILS_HAVE_STRNLEN 1
#endif
#endif
#else
#include "c89stringutils_export.h"
#include "c89stringutilsConfig.h"
#endif

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#ifdef C89STRINGUTILS_HAVE_SYS_PARAM_H
#include <sys/param.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <sys/param.h>
#endif

#ifdef C89STRINGUTILS_HAVE_STRINGS_H
#include <strings.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <strings.h>
#endif
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#if defined(__GNUC__) || defined(__clang__)
/** @brief Extension keyword suppressing GNU/Clang C89 pedantic diagnostics */
#define C89STRINGUTILS_EXTENSION __extension__
#else
/** @brief Extension keyword fallback on non-GNU compilers */
#define C89STRINGUTILS_EXTENSION
#endif

#if defined(__LP64__) || defined(_LP64)
/** @brief 64-bit signed integer type on LP64 targets */
typedef long c89stringutils_int64_t;
/** @brief 64-bit unsigned integer type on LP64 targets */
typedef unsigned long c89stringutils_uint64_t;
/**
 * @brief 64-bit signed integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_INT64_C(c) c##L
/**
 * @brief 64-bit unsigned integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_UINT64_C(c) c##UL
#elif defined(C89STRINGUTILS_HAVE_LONG_LONG)
#if defined(__GNUC__) || defined(__clang__)
/** @brief 64-bit signed integer type */
__extension__ typedef long long c89stringutils_int64_t;
/** @brief 64-bit unsigned integer type */
__extension__ typedef unsigned long long c89stringutils_uint64_t;
/**
 * @brief 64-bit signed integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_INT64_C(c) (__extension__(c##LL))
/**
 * @brief 64-bit unsigned integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_UINT64_C(c) (__extension__(c##ULL))
#else
/** @brief 64-bit signed integer type */
typedef long long c89stringutils_int64_t;
/** @brief 64-bit unsigned integer type */
typedef unsigned long long c89stringutils_uint64_t;
/**
 * @brief 64-bit signed integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_INT64_C(c) c##LL
/**
 * @brief 64-bit unsigned integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_UINT64_C(c) c##ULL
#endif
#elif defined(C89STRINGUTILS_HAVE___INT64)
/** @brief 64-bit signed integer type */
typedef __int64 c89stringutils_int64_t;
/** @brief 64-bit unsigned integer type */
typedef unsigned __int64 c89stringutils_uint64_t;
/**
 * @brief 64-bit signed integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_INT64_C(c) c##i64
/**
 * @brief 64-bit unsigned integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_UINT64_C(c) c##ui64
#else
/** @brief 64-bit fallback signed integer type (aliased to 32-bit long to
 * prevent printf crashes) */
typedef long c89stringutils_int64_t;
/** @brief 64-bit fallback unsigned integer type (aliased to 32-bit unsigned
 * long) */
typedef unsigned long c89stringutils_uint64_t;
/**
 * @brief 32-bit fallback signed integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_INT64_C(c) c##L
/**
 * @brief 32-bit fallback unsigned integer literal macro.
 * @param c Integer constant token.
 */
#define C89STRINGUTILS_UINT64_C(c) c##UL
#endif

#if defined(C89STRINGUTILS_HAVE_ATTR_FORMAT)
#if defined(__MINGW_PRINTF_FORMAT)
/**
 * @brief Printf format-checking attribute macro.
 * @param fmt_idx 1-based index of the format string parameter.
 * @param arg_idx 1-based index of the first variadic argument, or 0 for
 * va_list.
 */
#define C89STRINGUTILS_FORMAT_PRINTF(fmt_idx, arg_idx)                         \
  __attribute__((__format__(__MINGW_PRINTF_FORMAT, fmt_idx, arg_idx)))
#else
/**
 * @brief Printf format-checking attribute macro.
 * @param fmt_idx 1-based index of the format string parameter.
 * @param arg_idx 1-based index of the first variadic argument, or 0 for
 * va_list.
 */
#define C89STRINGUTILS_FORMAT_PRINTF(fmt_idx, arg_idx)                         \
  __attribute__((__format__(__printf__, fmt_idx, arg_idx)))
#endif
#if defined(__MINGW_SCANF_FORMAT)
/**
 * @brief Scanf format-checking attribute macro.
 * @param fmt_idx 1-based index of the format string parameter.
 * @param arg_idx 1-based index of the first variadic argument, or 0 for
 * va_list.
 */
#define C89STRINGUTILS_FORMAT_SCANF(fmt_idx, arg_idx)                          \
  __attribute__((__format__(__MINGW_SCANF_FORMAT, fmt_idx, arg_idx)))
#else
/**
 * @brief Scanf format-checking attribute macro.
 * @param fmt_idx 1-based index of the format string parameter.
 * @param arg_idx 1-based index of the first variadic argument, or 0 for
 * va_list.
 */
#define C89STRINGUTILS_FORMAT_SCANF(fmt_idx, arg_idx)                          \
  __attribute__((__format__(__scanf__, fmt_idx, arg_idx)))
#endif
#else
/**
 * @brief Printf format-checking attribute macro fallback.
 * @param fmt_idx 1-based index of the format string parameter.
 * @param arg_idx 1-based index of the first variadic argument, or 0 for
 * va_list.
 */
#define C89STRINGUTILS_FORMAT_PRINTF(fmt_idx, arg_idx)
/**
 * @brief Scanf format-checking attribute macro fallback.
 * @param fmt_idx 1-based index of the format string parameter.
 * @param arg_idx 1-based index of the first variadic argument, or 0 for
 * va_list.
 */
#define C89STRINGUTILS_FORMAT_SCANF(fmt_idx, arg_idx)
#endif

#if defined(C89STRINGUTILS_HAVE_ATTR_NONNULL)
/**
 * @brief Non-null pointer parameter attribute macro.
 * @param args Parenthesized list of 1-based parameter indices.
 */
#define C89STRINGUTILS_NONNULL(args) __attribute__((nonnull args))
#else
/**
 * @brief Non-null pointer parameter attribute macro fallback.
 * @param args Parenthesized list of 1-based parameter indices.
 */
#define C89STRINGUTILS_NONNULL(args)
#endif

#if defined(__LP64__) || defined(_LP64)
/** @brief Standard 64-bit signed format string on LP64 targets */
#define NUM_FORMAT "%ld"
/** @brief Standard 64-bit unsigned format string on LP64 targets */
#define UNUM_FORMAT "%lu"
/** @brief 64-bit signed decimal format conversion specifier */
#define C89STRINGUTILS_PRId64 "ld"
/** @brief 64-bit unsigned decimal format conversion specifier */
#define C89STRINGUTILS_PRIu64 "lu"
/** @brief 64-bit unsigned hexadecimal format conversion specifier */
#define C89STRINGUTILS_PRIx64 "lx"
#elif defined(C89STRINGUTILS_HAVE_PRINTF_I64D) && defined(_WIN32)
/** @brief MSVC 64-bit format string */
#define NUM_FORMAT "%I64d"
/** @brief MSVC unsigned 64-bit format string */
#define UNUM_FORMAT "%I64u"
/** @brief 64-bit signed decimal format conversion specifier */
#define C89STRINGUTILS_PRId64 "I64d"
/** @brief 64-bit unsigned decimal format conversion specifier */
#define C89STRINGUTILS_PRIu64 "I64u"
/** @brief 64-bit unsigned hexadecimal format conversion specifier */
#define C89STRINGUTILS_PRIx64 "I64x"
#elif defined(C89STRINGUTILS_HAVE_PRINTF_LLD)
/** @brief Standard 64-bit format string for non-MSVC */
#define NUM_FORMAT "%lld"
/** @brief Standard unsigned 64-bit format string for non-MSVC */
#define UNUM_FORMAT "%llu"
/** @brief 64-bit signed decimal format conversion specifier */
#define C89STRINGUTILS_PRId64 "lld"
/** @brief 64-bit unsigned decimal format conversion specifier */
#define C89STRINGUTILS_PRIu64 "llu"
/** @brief 64-bit unsigned hexadecimal format conversion specifier */
#define C89STRINGUTILS_PRIx64 "llx"
#elif defined(C89STRINGUTILS_HAVE_LONG_LONG) && !defined(_WIN32)
/** @brief Fallback 64-bit format string */
#define NUM_FORMAT "%lld"
/** @brief Fallback unsigned 64-bit format string */
#define UNUM_FORMAT "%llu"
/** @brief 64-bit signed decimal format conversion specifier */
#define C89STRINGUTILS_PRId64 "lld"
/** @brief 64-bit unsigned decimal format conversion specifier */
#define C89STRINGUTILS_PRIu64 "llu"
/** @brief 64-bit unsigned hexadecimal format conversion specifier */
#define C89STRINGUTILS_PRIx64 "llx"
#else
/** @brief Fallback format string for 32-bit targets */
#define NUM_FORMAT "%ld"
/** @brief Fallback unsigned format string for 32-bit targets */
#define UNUM_FORMAT "%lu"
/** @brief 64-bit fallback signed decimal format conversion specifier */
#define C89STRINGUTILS_PRId64 "ld"
/** @brief 64-bit fallback unsigned decimal format conversion specifier */
#define C89STRINGUTILS_PRIu64 "lu"
/** @brief 64-bit fallback unsigned hexadecimal format conversion specifier */
#define C89STRINGUTILS_PRIx64 "lx"
#endif

#if defined(C89STRINGUTILS_HAVE_PRINTF_I64D) && defined(_WIN32)
/** @brief 32-bit signed decimal format conversion specifier */
#define C89STRINGUTILS_PRId32 "I32d"
/** @brief 32-bit unsigned decimal format conversion specifier */
#define C89STRINGUTILS_PRIu32 "I32u"
/** @brief 32-bit unsigned hexadecimal format conversion specifier */
#define C89STRINGUTILS_PRIx32 "I32x"
#if defined(_MSC_VER) && _MSC_VER < 1400
/** @brief Fallback pointer format for older MSVC */
#define C89STRINGUTILS_PRI_PTR "I"
#else
/** @brief Standard pointer format */
#define C89STRINGUTILS_PRI_PTR "p"
#endif
/** @brief Standard long double format for MSVC */
#define C89STRINGUTILS_PRI_LDBL "f"
#elif defined(__I86__) || defined(_M_I86) ||                                   \
    (defined(INT_MAX) && INT_MAX <= 32767)
/** @brief 32-bit signed format string on 16-bit targets */
#define C89STRINGUTILS_PRId32 "ld"
/** @brief 32-bit unsigned format string on 16-bit targets */
#define C89STRINGUTILS_PRIu32 "lu"
/** @brief 32-bit hex format string on 16-bit targets */
#define C89STRINGUTILS_PRIx32 "lx"
/** @brief Standard pointer format */
#define C89STRINGUTILS_PRI_PTR "p"
/** @brief Standard long double format */
#define C89STRINGUTILS_PRI_LDBL "Lf"
#else
/** @brief 32-bit signed decimal format conversion specifier */
#define C89STRINGUTILS_PRId32 "d"
/** @brief 32-bit unsigned decimal format conversion specifier */
#define C89STRINGUTILS_PRIu32 "u"
/** @brief 32-bit unsigned hexadecimal format conversion specifier */
#define C89STRINGUTILS_PRIx32 "x"
/** @brief Standard pointer format */
#define C89STRINGUTILS_PRI_PTR "p"
/** @brief Standard long double format */
#define C89STRINGUTILS_PRI_LDBL "Lf"
#endif

#if defined(__I86__) || defined(_M_I86) ||                                     \
    (defined(UINT_MAX) && UINT_MAX <= 65535U)
/** @brief Maximum exponential buffer cap for vasprintf on 16-bit targets */
#define C89STRINGUTILS_VASPRINTF_MAX_SZ ((size_t)4096)
#else
/** @brief Maximum exponential buffer cap for vasprintf on 32/64-bit targets */
#define C89STRINGUTILS_VASPRINTF_MAX_SZ ((size_t)1048576)
#endif

#if defined(__LP64__) || defined(_LP64)
/** @brief Standard C89 size_t format string on LP64 targets */
#define SIZE_T_FORMAT "%lu"
/** @brief Standard C89 size_t hex format string on LP64 targets */
#define SIZE_T_HEX_FORMAT "%lx"
/** @brief Standard C89 ptrdiff_t format string on LP64 targets */
#define PTRDIFF_T_FORMAT "%ld"
#elif defined(C89STRINGUTILS_HAVE_PRINTF_ZU)
/** @brief Standard size_t format string */
#define SIZE_T_FORMAT "%zu"
/** @brief Standard size_t hex format string */
#define SIZE_T_HEX_FORMAT "%zx"
/** @brief Standard ptrdiff_t format string */
#define PTRDIFF_T_FORMAT "%td"
#elif defined(C89STRINGUTILS_HAVE_PRINTF_IU)
/** @brief MSVC size_t format string */
#define SIZE_T_FORMAT "%Iu"
/** @brief MSVC size_t hex format string */
#define SIZE_T_HEX_FORMAT "%Ix"
/** @brief MSVC ptrdiff_t format string */
#define PTRDIFF_T_FORMAT "%Id"
#else
/** @brief Fallback size_t format string */
#define SIZE_T_FORMAT "%lu"
/** @brief Fallback size_t hex format string */
#define SIZE_T_HEX_FORMAT "%lx"
/** @brief Fallback ptrdiff_t format string */
#define PTRDIFF_T_FORMAT "%ld"
#endif

#ifndef C89STRINGUTILS_NO_DISCARD
#if (defined(__cplusplus) && __cplusplus >= 201703L) ||                        \
    (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L) ||                          \
    (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L)
/** @brief Compiler attribute requiring callers to inspect return values */
#define C89STRINGUTILS_NO_DISCARD [[nodiscard]]
#elif defined(__clang__) || defined(__GNUC__)
/** @brief Compiler attribute requiring callers to inspect return values */
#define C89STRINGUTILS_NO_DISCARD __attribute__((warn_unused_result))
#elif defined(_MSC_VER)
#if defined(_Check_return_)
/** @brief Compiler attribute requiring callers to inspect return values */
#define C89STRINGUTILS_NO_DISCARD _Check_return_
#elif defined(__checkReturn)
/** @brief Compiler attribute requiring callers to inspect return values */
#define C89STRINGUTILS_NO_DISCARD __checkReturn
#else
/** @brief Fallback no-op attribute on pre-SAL MSVC toolchains */
#define C89STRINGUTILS_NO_DISCARD
#endif
#else
/** @brief Fallback no-op attribute when nodiscard is unsupported */
#define C89STRINGUTILS_NO_DISCARD
#endif
#endif /* !C89STRINGUTILS_NO_DISCARD */

/**
 * @brief Error codes returned by c89stringutils operations.
 */
typedef enum c89stringutils_error {
  /** @brief Success, operation completed without error */
  C89STRINGUTILS_SUCCESS = 0,
  /** @brief No such file or directory */
  C89STRINGUTILS_ENOENT = 2,
  /** @brief I/O error */
  C89STRINGUTILS_EIO = 5,
  /** @brief Out of memory */
  C89STRINGUTILS_ENOMEM = 12,
  /** @brief Invalid argument or parameter constraint violation */
  C89STRINGUTILS_EINVAL = 22,
  /** @brief Result out of range or destination buffer too small */
  C89STRINGUTILS_ERANGE = 34,
  /** @brief Function or feature not supported */
  C89STRINGUTILS_ENOSYS = 38,
  /** @brief String copy or concatenation truncated (_TRUNCATE) */
  C89STRINGUTILS_STRUNCATE = 80,
  /** @brief Operation not supported on this platform */
  C89STRINGUTILS_ENOTSUP = 129
} c89stringutils_error_t;

/**
 * @brief Custom heap allocation callback signature.
 * @param size Number of bytes to allocate.
 * @param udata User-supplied allocator context pointer.
 * @param out_ptr Output pointer receiving the allocated block.
 * @return C89STRINGUTILS_SUCCESS on success, or C89STRINGUTILS_ENOMEM /
 * C89STRINGUTILS_EINVAL on failure.
 */
typedef c89stringutils_error_t (*c89stringutils_alloc_cb)(size_t size,
                                                          void *udata,
                                                          void **out_ptr);

/**
 * @brief Custom zero-initialized array allocation callback signature.
 * @param count Number of elements to allocate.
 * @param size Size in bytes of each element.
 * @param udata User-supplied allocator context pointer.
 * @param out_ptr Output pointer receiving the zeroed block.
 * @return C89STRINGUTILS_SUCCESS on success, or C89STRINGUTILS_ENOMEM /
 * C89STRINGUTILS_ERANGE / C89STRINGUTILS_EINVAL on failure.
 */
typedef c89stringutils_error_t (*c89stringutils_calloc_cb)(size_t count,
                                                           size_t size,
                                                           void *udata,
                                                           void **out_ptr);

/**
 * @brief Custom heap reallocation callback signature.
 * @param ptr Existing block pointer (or NULL).
 * @param new_size New requested byte capacity.
 * @param udata User-supplied allocator context pointer.
 * @param out_ptr Output pointer receiving the resized block.
 * @return C89STRINGUTILS_SUCCESS on success, or C89STRINGUTILS_ENOMEM /
 * C89STRINGUTILS_EINVAL on failure.
 */
typedef c89stringutils_error_t (*c89stringutils_realloc_cb)(void *ptr,
                                                            size_t new_size,
                                                            void *udata,
                                                            void **out_ptr);

/**
 * @brief Custom heap deallocation callback signature.
 * @param ptr Block pointer to free (or NULL).
 * @param udata User-supplied allocator context pointer.
 * @return C89STRINGUTILS_SUCCESS on success, or error code on invalid free.
 */
typedef c89stringutils_error_t (*c89stringutils_free_cb)(void *ptr,
                                                         void *udata);

/**
 * @brief Pluggable memory allocator vtable for c89stringutils dynamic string
 * operations and deterministic OOM fault-injection testing.
 */
typedef struct c89stringutils_allocator {
  /** @brief Allocation callback (required when registering vtable). */
  c89stringutils_alloc_cb alloc_fn;
  /** @brief Zeroed array allocation callback (required). */
  c89stringutils_calloc_cb calloc_fn;
  /** @brief Reallocation callback (required). */
  c89stringutils_realloc_cb realloc_fn;
  /** @brief Deallocation callback (required). */
  c89stringutils_free_cb free_fn;
  /** @brief Opaque user context pointer passed to every callback. */
  void *udata;
} c89stringutils_allocator_t;

#if !defined(C89STRINGUTILS_HAVE_ERRNO_T) && !defined(errno_t) &&              \
    !defined(_ERRNO_T_DEFINED) && !defined(__DEFINED_errno_t)
/** @brief POSIX errno_t alias for systems missing it */
typedef int errno_t;
#endif

#if !defined(C89STRINGUTILS_HAVE_RSIZE_T) && !defined(rsize_t) &&              \
    !defined(_RSIZE_T_DEFINED) && !defined(__DEFINED_rsize_t)
/** @brief POSIX rsize_t alias for systems missing it */
typedef size_t rsize_t;
#endif

#ifndef C89STRINGUTILS_INLINE
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
/** @brief Portable inline function specifier */
#define C89STRINGUTILS_INLINE inline
#elif defined(__GNUC__) || defined(__clang__) || defined(__TINYC__)
/** @brief Portable inline function specifier */
#define C89STRINGUTILS_INLINE __inline__
#elif defined(_MSC_VER) || defined(__INTEL_COMPILER)
/** @brief Portable inline function specifier */
#define C89STRINGUTILS_INLINE __inline
#elif defined(__SUNPRO_C)
#if __SUNPRO_C < 0x590
/** @brief Portable inline function specifier fallback */
#define C89STRINGUTILS_INLINE
#else
/** @brief Portable inline function specifier */
#define C89STRINGUTILS_INLINE inline
#endif
#else
/** @brief Portable inline function specifier fallback */
#define C89STRINGUTILS_INLINE
#endif
#endif
/**
 * @brief Get error string safely.
 * @param s Buffer to store the error string.
 * @param maxsize Maximum size of the buffer.
 * @param errnum Error number.
 * @return 0 on success, non-zero on error.
 */
#if defined(C89STRINGUTILS_HAVE_STRERROR_S)
#define c89stringutils_strerror_s strerror_s
#else
extern C89STRINGUTILS_EXPORT errno_t c89stringutils_strerror_s(char *s,
                                                               rsize_t maxsize,
                                                               errno_t errnum);
#endif

/**
 * @brief Copy string safely.
 * @param dest Destination buffer.
 * @param destsz Size of the destination buffer.
 * @param src Source string.
 * @return 0 on success, non-zero on error.
 */
#if defined(C89STRINGUTILS_HAVE_STRCPY_S)
#define c89stringutils_strcpy_s strcpy_s
#else
extern C89STRINGUTILS_EXPORT errno_t c89stringutils_strcpy_s(char *dest,
                                                             rsize_t destsz,
                                                             const char *src);
#endif

/**
 * @brief Copy string safely up to a maximum length.
 * @param dest Destination buffer.
 * @param destsz Size of the destination buffer.
 * @param src Source string.
 * @param count Maximum number of characters to copy.
 * @return 0 on success, non-zero on error.
 */
#if defined(C89STRINGUTILS_HAVE_STRNCPY_S)
#define c89stringutils_strncpy_s strncpy_s
#else
extern C89STRINGUTILS_EXPORT errno_t c89stringutils_strncpy_s(char *dest,
                                                              rsize_t destsz,
                                                              const char *src,
                                                              rsize_t count);
#endif

/**
 * @brief Concatenate string safely.
 * @param dest Destination buffer.
 * @param destsz Size of the destination buffer.
 * @param src Source string.
 * @return 0 on success, non-zero on error.
 */
#if defined(C89STRINGUTILS_HAVE_STRCAT_S)
#define c89stringutils_strcat_s strcat_s
#else
extern C89STRINGUTILS_EXPORT errno_t c89stringutils_strcat_s(char *dest,
                                                             rsize_t destsz,
                                                             const char *src);
#endif

/**
 * @brief Concatenate string safely up to a maximum length.
 * @param dest Destination buffer.
 * @param destsz Size of the destination buffer.
 * @param src Source string.
 * @param count Maximum number of characters to append.
 * @return 0 on success, non-zero on error.
 */
#if defined(C89STRINGUTILS_HAVE_STRNCAT_S)
#define c89stringutils_strncat_s strncat_s
#else
extern C89STRINGUTILS_EXPORT errno_t c89stringutils_strncat_s(char *dest,
                                                              rsize_t destsz,
                                                              const char *src,
                                                              rsize_t count);
#endif

/**
 * @brief Write formatted output to a bounded string safely.
 * @param s Buffer to write to.
 * @param n Maximum number of characters to write.
 * @param format Format string.
 * @param arg va_list of arguments.
 * @return Number of characters written, or negative on error.
 */
#if defined(C89STRINGUTILS_HAVE_VSNPRINTF_S) && !defined(_WIN32)
#define c89stringutils_vsnprintf_s vsnprintf_s
#else
extern C89STRINGUTILS_EXPORT int
c89stringutils_vsnprintf_s(char *s, rsize_t n, const char *format, va_list arg)
    C89STRINGUTILS_FORMAT_PRINTF(3, 0);
#endif

/**
 * @brief Write formatted output to a bounded string safely.
 * @param s Buffer to write to.
 * @param n Maximum number of characters to write.
 * @param format Format string.
 * @param ... Arguments.
 * @return Number of characters written, or negative on error.
 */
#if defined(C89STRINGUTILS_HAVE_SNPRINTF_S) && !defined(_WIN32)
#define c89stringutils_snprintf_s snprintf_s
#else
extern C89STRINGUTILS_EXPORT int
c89stringutils_snprintf_s(char *s, rsize_t n, const char *format, ...)
    C89STRINGUTILS_FORMAT_PRINTF(3, 4);
#endif

/**
 * @brief Write formatted output to a bounded string (snprintf fallback).
 * @param s Buffer to write to.
 * @param n Maximum number of characters to write.
 * @param format Format string.
 * @param ... Arguments.
 * @return Number of characters written, or negative on error.
 */
extern C89STRINGUTILS_EXPORT int
c89stringutils_snprintf(char *s, size_t n, const char *format, ...)
    C89STRINGUTILS_FORMAT_PRINTF(3, 4);

/**
 * @brief Write formatted output to a bounded string using a va_list (vsnprintf
 * fallback).
 * @param s Buffer to write to.
 * @param n Maximum number of characters to write.
 * @param format Format string.
 * @param arg va_list of arguments.
 * @return Number of characters written, or negative on error.
 */
extern C89STRINGUTILS_EXPORT int
c89stringutils_vsnprintf(char *s, size_t n, const char *format, va_list arg)
    C89STRINGUTILS_FORMAT_PRINTF(3, 0);

/**
 * @brief Compare at most n characters of two strings, ignoring case.
 * @param s1 The first string to compare.
 * @param s2 The second string to compare.
 * @param n The maximum number of characters to compare.
 * @return An integer less than, equal to, or greater than zero if s1 is found,
 * respectively, to be less than, to match, or be greater than s2.
 */
#if defined(C89STRINGUTILS_HAVE__STRNICMP)
#define c89stringutils_strncasecmp(s1, s2, n)                                  \
  ((((const void *)(s1)) == NULL && ((const void *)(s2)) == NULL) ? 0          \
   : (((const void *)(s1)) == NULL)                               ? -1         \
   : (((const void *)(s2)) == NULL)                               ? 1          \
                                    : _strnicmp((s1), (s2), (n)))
#elif defined(C89STRINGUTILS_HAVE_STRNCASECMP)
#define c89stringutils_strncasecmp(s1, s2, n)                                  \
  ((((const void *)(s1)) == NULL && ((const void *)(s2)) == NULL) ? 0          \
   : (((const void *)(s1)) == NULL)                               ? -1         \
   : (((const void *)(s2)) == NULL)                               ? 1          \
                                    : strncasecmp((s1), (s2), (n)))
#else
extern C89STRINGUTILS_EXPORT int
c89stringutils_strncasecmp(const char *s1, const char *s2, size_t n);
#endif

/**
 * @brief Compare two strings, ignoring case.
 * @param s1 The first string to compare.
 * @param s2 The second string to compare.
 * @return An integer less than, equal to, or greater than zero if s1 is found,
 * respectively, to be less than, to match, or be greater than s2.
 */
#if defined(C89STRINGUTILS_HAVE__STRICMP)
#define c89stringutils_strcasecmp(s1, s2)                                      \
  ((((const void *)(s1)) == NULL && ((const void *)(s2)) == NULL) ? 0          \
   : (((const void *)(s1)) == NULL)                               ? -1         \
   : (((const void *)(s2)) == NULL)                               ? 1          \
                                    : _stricmp((s1), (s2)))
#elif defined(C89STRINGUTILS_HAVE_STRCASECMP)
#define c89stringutils_strcasecmp(s1, s2)                                      \
  ((((const void *)(s1)) == NULL && ((const void *)(s2)) == NULL) ? 0          \
   : (((const void *)(s1)) == NULL)                               ? -1         \
   : (((const void *)(s2)) == NULL)                               ? 1          \
                                    : strcasecmp((s1), (s2)))
#else
extern C89STRINGUTILS_EXPORT int c89stringutils_strcasecmp(const char *s1,
                                                           const char *s2);
#endif

/**
 * @brief Locate a substring in a string, looking at no more than len
 * characters.
 * @param buffer The string to search.
 * @param target The substring to find.
 * @param bufferLength The maximum number of characters to search.
 * @return A pointer to the first occurrence of little in big, or NULL if not
 * found.
 */
#if defined(C89STRINGUTILS_HAVE_STRNSTR)
#define c89stringutils_strnstr(buffer, target, bufferLength)                   \
  ((((const void *)(buffer)) == NULL || ((const void *)(target)) == NULL)      \
       ? NULL                                                                  \
       : (strnstr)((buffer), (target), (bufferLength)))
#else
extern C89STRINGUTILS_EXPORT char *c89stringutils_strnstr(const char *buffer,
                                                          const char *target,
                                                          size_t bufferLength);
#endif

/**
 * @brief Locate a substring in a string, ignoring case.
 * @param h The string to search.
 * @param n The substring to find.
 * @return A pointer to the first occurrence of little in big, or NULL if not
 * found.
 */
#if defined(C89STRINGUTILS_HAVE_STRCASESTR)
#define c89stringutils_strcasestr(h, n)                                        \
  ((((const void *)(h)) == NULL || ((const void *)(n)) == NULL)                \
       ? NULL                                                                  \
       : (strcasestr)((h), (n)))
#else
extern C89STRINGUTILS_EXPORT char *c89stringutils_strcasestr(const char *h,
                                                             const char *n);
#endif

/**
 * @brief Get the length of a string describing an error number.
 * @param errnum The error number.
 * @return The length of the string describing the error.
 */
extern C89STRINGUTILS_EXPORT size_t
c89stringutils_strerrorlen_s(errno_t errnum);

/**
 * @brief Write formatted output to a dynamically allocated string using a
 * va_list.
 * @param str A pointer to a string pointer where the allocated string will be
 * stored.
 * @param fmt The format string.
 * @param ap The va_list of arguments.
 * @return 0 on success, or -1 on error.
 */
extern C89STRINGUTILS_EXPORT int
c89stringutils_vasprintf(char **str, const char *fmt, va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(2, 0);

/**
 * @brief Write formatted output to a dynamically allocated string.
 * @param str A pointer to a string pointer where the allocated string will be
 * stored.
 * @param fmt The format string.
 * @param ... The arguments.
 * @return 0 on success, or -1 on error.
 */
extern C89STRINGUTILS_EXPORT int c89stringutils_asprintf(char **str,
                                                         const char *fmt, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);

/**
 * @brief `jasprintf`, a version of `asprintf` that concatenates on successive
 * calls: char *s = NULL; c89stringutils_jasprintf(&s, "foo%s", "bar");
 * c89stringutils_jasprintf(&s, "can%s", "haz"); free(s);
 * @param unto The string to append to.
 * @param fmt The format string.
 * @param ... The arguments.
 * @return 0 on success, or -1 on error.
 */
extern C89STRINGUTILS_EXPORT int c89stringutils_jasprintf(char **unto,
                                                          const char *fmt, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);

#if !defined(C89STRINGUTILS_HAVE_VASPRINTF) ||                                 \
    !defined(C89STRINGUTILS_HAVE_ASPRINTF)
/**
 * @brief Write formatted output to a dynamically allocated string using a
 * va_list.
 * @param str A pointer to a string pointer where the allocated string will be
 * stored.
 * @param fmt The format string.
 * @param ap The va_list of arguments.
 * @return 0 on success, or -1 on error.
 */
extern C89STRINGUTILS_EXPORT int vasprintf(char **str, const char *fmt,
                                           va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(2, 0);

/**
 * @brief Write formatted output to a dynamically allocated string.
 * @param str A pointer to a string pointer where the allocated string will be
 * stored.
 * @param fmt The format string.
 * @param ... The arguments.
 * @return 0 on success, or -1 on error.
 */
extern C89STRINGUTILS_EXPORT int asprintf(char **str, const char *fmt, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);
#endif

/**
 * @brief `jasprintf`, a version of `asprintf` that concatenates on successive
 * calls.
 * @param unto The string to append to.
 * @param fmt The format string.
 * @param ... The arguments.
 * @return 0 on success, or -1 on error.
 */
extern C89STRINGUTILS_EXPORT int jasprintf(char **unto, const char *fmt, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);

/**
 * @brief Install a custom memory allocator vtable, or restore the default C
 * runtime allocator when NULL is passed.
 * @param allocator Custom allocator vtable (all four callbacks must be
 * non-NULL), or NULL to reset to the default CRT allocator.
 * @return C89STRINGUTILS_SUCCESS on success, or C89STRINGUTILS_EINVAL if any
 * required callback in allocator is NULL.
 */
C89STRINGUTILS_NO_DISCARD extern C89STRINGUTILS_EXPORT c89stringutils_error_t
c89stringutils_set_allocator(const c89stringutils_allocator_t *allocator);

/**
 * @brief Query the currently installed memory allocator vtable.
 * @param out_allocator Destination struct receiving the active allocator.
 * @return C89STRINGUTILS_SUCCESS on success, or C89STRINGUTILS_EINVAL if
 * out_allocator is NULL.
 */
C89STRINGUTILS_NO_DISCARD extern C89STRINGUTILS_EXPORT c89stringutils_error_t
c89stringutils_get_allocator(c89stringutils_allocator_t *out_allocator);

/**
 * @brief Allocate heap memory using the active c89stringutils allocator.
 * @param size Number of bytes to allocate.
 * @param out_ptr Output pointer receiving the allocated memory block.
 * @return C89STRINGUTILS_SUCCESS on success, C89STRINGUTILS_EINVAL if out_ptr
 * is NULL, or C89STRINGUTILS_ENOMEM on allocation failure.
 */
C89STRINGUTILS_NO_DISCARD extern C89STRINGUTILS_EXPORT c89stringutils_error_t
c89stringutils_alloc(size_t size, void **out_ptr);

/**
 * @brief Allocate zero-initialized array memory using the active c89stringutils
 * allocator with overflow protection.
 * @param count Number of elements to allocate.
 * @param size Size in bytes of each element.
 * @param out_ptr Output pointer receiving the zeroed memory block.
 * @return C89STRINGUTILS_SUCCESS on success, C89STRINGUTILS_EINVAL if out_ptr
 * is NULL, C89STRINGUTILS_ERANGE on multiplication overflow, or
 * C89STRINGUTILS_ENOMEM on allocation failure.
 */
C89STRINGUTILS_NO_DISCARD extern C89STRINGUTILS_EXPORT c89stringutils_error_t
c89stringutils_calloc(size_t count, size_t size, void **out_ptr);

/**
 * @brief Resize heap memory using the active c89stringutils allocator.
 * @param ptr Existing allocated block pointer (or NULL).
 * @param new_size New requested byte capacity.
 * @param out_ptr Output pointer receiving the resized memory block.
 * @return C89STRINGUTILS_SUCCESS on success, C89STRINGUTILS_EINVAL if out_ptr
 * is NULL, or C89STRINGUTILS_ENOMEM on allocation failure (preserving ptr).
 */
C89STRINGUTILS_NO_DISCARD extern C89STRINGUTILS_EXPORT c89stringutils_error_t
c89stringutils_realloc(void *ptr, size_t new_size, void **out_ptr);

/**
 * @brief Deallocate heap memory using the active c89stringutils allocator and
 * return its status enum.
 * @param ptr Pointer to the allocated buffer to free, or NULL.
 * @return C89STRINGUTILS_SUCCESS on success, or error code reported by the
 * active allocator's free callback.
 */
C89STRINGUTILS_NO_DISCARD extern C89STRINGUTILS_EXPORT c89stringutils_error_t
c89stringutils_dealloc(void *ptr);

/**
 * @brief Convert a c89stringutils_error_t enumerator to its symbolic string
 * name.
 * @param err Error enum value to describe.
 * @param out_str Output pointer receiving a static NUL-terminated name string.
 * @return C89STRINGUTILS_SUCCESS on success, or C89STRINGUTILS_EINVAL if
 * out_str is NULL.
 */
C89STRINGUTILS_NO_DISCARD extern C89STRINGUTILS_EXPORT c89stringutils_error_t
c89stringutils_error_string(c89stringutils_error_t err, const char **out_str);

/**
 * @brief Free heap memory allocated by c89stringutils dynamic string functions
 * (such as c89stringutils_asprintf, c89stringutils_vasprintf, and
 * c89stringutils_jasprintf) using the active allocator or C runtime heap.
 * @param ptr Pointer to the allocated buffer to free, or NULL.
 */
extern C89STRINGUTILS_EXPORT void c89stringutils_free(void *ptr);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* !C89STRINGUTILS_STRING_EXTRAS_H */
