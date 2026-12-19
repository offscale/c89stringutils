/**
 * @file test.c
 * @brief Main entry point for greatest tests.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
/* clang-format off */
#include <greatest.h>
#include <c89stringutils_log.h>
#include <c89stringutils_safecrt.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#if defined(_MSC_VER)
#include <crtdbg.h>
#endif
#include "test_string_extras.h"
#include "test_safecrt.h"
#include "test_greatest_oom.h"
/* clang-format on */

/** @brief Mock state for malloc failure */
int g_mock_malloc_fail = 0;
/** @brief Mock state for calloc failure */
int g_mock_calloc_fail = 0;
/** @brief Mock state for realloc failure */
int g_mock_realloc_fail = 0;
/** @brief Route CRT mocks through greatest.h TRACK_ALLOC..TRACK_FREE */
int g_mock_use_greatest_oom = 0;
/** @brief Mock state for vsnprintf failure */
int g_mock_vsnprintf_fail = 0;
/** @brief Mock state for vsnprintf return */
int g_mock_vsnprintf_ret = 0;
/** @brief Mock state for strerror returning null */
int g_mock_strerror_null = 0;
/** @brief Mock state for log_debug failure */
int g_mock_log_debug_fail = 0;

int g_mock_strncpy_s_countdown = -1;
int g_mock_memcpy_s_countdown = -1;
int g_mock_strcpy_s_countdown = -1;
int g_mock_strcat_s_countdown = -1;
int g_mock_ungetc_countdown = -1;
int g_mock_fprintf_countdown = -1;

void *mock_malloc(size_t size);
void *mock_calloc(size_t nmemb, size_t size);
void *mock_realloc(void *ptr, size_t size);
void *mock_reallocarray(void *ptr, size_t nmemb, size_t size);
void mock_free(void *ptr);
#if defined(C89STRINGUTILS_HAVE_STRERROR_S)
int mock_strerror_s(char *buffer, size_t sizeInBytes, int errnum);
#endif
char *mock_strerror(int errnum);
#if defined(C89STRINGUTILS_HAVE_STRERROR_R)
#if defined(C89STRINGUTILS_STRERROR_R_CHAR_P)
char *mock_strerror_r(int errnum, char *buf, size_t buflen);
#else
int mock_strerror_r(int errnum, char *buf, size_t buflen);
#endif
#endif
FILE *mock_fopen(const char *filename, const char *mode);
FILE *mock_freopen(const char *filename, const char *mode, FILE *stream);
FILE *mock_tmpfile(void);
int real_main(int argc, char **argv);

#if defined(C89STRINGUTILS_HAVE_STRNCPY_S)
int mock_strncpy_s(char *dest, size_t destsz, const char *src, size_t count);
#endif
#if defined(C89STRINGUTILS_HAVE_MEMCPY_S)
int mock_memcpy_s(void *dest, size_t destsz, const void *src, size_t count);
#endif
#if defined(C89STRINGUTILS_HAVE_STRCPY_S)
int mock_strcpy_s(char *dest, size_t destsz, const char *src);
#endif
#if defined(C89STRINGUTILS_HAVE_STRCAT_S)
int mock_strcat_s(char *dest, size_t destsz, const char *src);
#endif
int mock_ungetc(int c, FILE *stream);

/**
 * @brief Mock for malloc
 * @param size the size
 * @return the allocated memory
 */
void *mock_malloc(size_t size) {
  if (g_mock_use_greatest_oom) {
    void *p = NULL;
    greatest_err_t grc = TRACK_ALLOC(size, &p);
    return grc == GREATEST_ERR_SUCCESS ? p : NULL;
  }
  if (g_mock_malloc_fail)
    return NULL;
  return malloc(size);
}

/**
 * @brief Mock for calloc
 * @param nmemb element count
 * @param size element size
 * @return zeroed memory
 */
void *mock_calloc(size_t nmemb, size_t size) {
  if (g_mock_use_greatest_oom) {
    void *p = NULL;
    greatest_err_t grc = TRACK_CALLOC(nmemb, size, &p);
    return grc == GREATEST_ERR_SUCCESS ? p : NULL;
  }
  if (g_mock_calloc_fail)
    return NULL;
  return calloc(nmemb, size);
}

/**
 * @brief Mock for realloc
 * @param ptr the pointer
 * @param size the size
 * @return the reallocated memory
 */
void *mock_realloc(void *ptr, size_t size) {
  if (g_mock_use_greatest_oom) {
    void *p = NULL;
    greatest_err_t grc = TRACK_REALLOC(ptr, size, &p);
    return grc == GREATEST_ERR_SUCCESS ? p : NULL;
  }
  if (g_mock_realloc_fail)
    return NULL;
  return realloc(ptr, size);
}

void *mock_reallocarray(void *ptr, size_t nmemb, size_t size) {
  if (g_mock_use_greatest_oom) {
    void *p = NULL;
    greatest_err_t grc = GREATEST_ERR_SUCCESS;
    if (nmemb != 0U && size > ((~(size_t)0U) / nmemb)) {
      return NULL;
    }
    grc = TRACK_REALLOC(ptr, nmemb * size, &p);
    return grc == GREATEST_ERR_SUCCESS ? p : NULL;
  }
  if (g_mock_realloc_fail)
    return NULL;
#if defined(C89STRINGUTILS_HAVE_REALLOCARRAY) &&                               \
    !defined(C89STRINGUTILS_FORCE_FALLBACKS)
  return reallocarray(ptr, nmemb, size);
#else
  return realloc(ptr, nmemb * size);
#endif
}

/**
 * @brief Mock for free
 * @param ptr pointer to release
 */
void mock_free(void *ptr) {
  if (g_mock_use_greatest_oom) {
    greatest_err_t grc = TRACK_FREE(ptr);
    if (grc != GREATEST_ERR_SUCCESS) {
      return;
    }
    return;
  }
  free(ptr);
}

/** @brief Mock state for vsnprintf call count trigger */
int g_mock_vsnprintf_fail_call = 0;
/** @brief Mock state for vsnprintf call count */
int g_mock_vsnprintf_call_count = 0;
/** @brief Mock state for vsnprintf second return */
int g_mock_vsnprintf_ret2 = 0; /* for second call */
/** @brief Mock state for vsnprintf failing on large sizes */
int g_mock_vsnprintf_fail_on_large_size = 0;

/**
 * @brief Mock vsnprintf core logic
 * @param size the size
 * @param ret the return value
 * @return the processed return value
 */
static int do_mock_vsnprintf(size_t size, int ret) {
  g_mock_vsnprintf_call_count++;
  if (g_mock_vsnprintf_fail_on_large_size == 1 &&
      (size > 150 || (size == 0 && g_mock_vsnprintf_call_count >= 3))) {
    return -1;
  }
  if (g_mock_vsnprintf_fail_on_large_size == 2 &&
      (size > 150 || (size == 0 && g_mock_vsnprintf_call_count >= 3))) {
    return 9999; /* Return something >= size */
  }
  if (g_mock_vsnprintf_fail_call == g_mock_vsnprintf_call_count)
    return g_mock_vsnprintf_ret2;
  if (g_mock_vsnprintf_fail)
    return g_mock_vsnprintf_ret < 0 ? -1 : g_mock_vsnprintf_ret;
  return ret;
}

/**
 * @brief Mock vsnprintf
 * @param str the string
 * @param size the size
 * @param format the format string
 * @param ap the va_list
 * @return the written length
 */
int mock_vsnprintf(char *str, size_t size, const char *format, va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(3, 0);
int mock_vscprintf(const char *format, va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(1, 0);
int mock_vsnprintf_s(char *buffer, size_t sizeOfBuffer, size_t count,
                     const char *format, va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(4, 0);
int mock_vsprintf(char *buffer, const char *format, va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(2, 0);
int mock_vfprintf(FILE *stream, const char *format, va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(2, 0);
int mock_fprintf(FILE *stream, const char *format, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);
#if defined(C89STRINGUTILS_HAVE_VFPRINTF_S)
int mock_vfprintf_s(FILE *stream, const char *format, va_list ap)
    C89STRINGUTILS_FORMAT_PRINTF(2, 0);
#endif
#if defined(C89STRINGUTILS_HAVE_FPRINTF_S)
int mock_fprintf_s(FILE *stream, const char *format, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);
#endif

#undef vsnprintf
#undef vsprintf
#undef vfprintf
#undef vscprintf

int mock_vsnprintf(char *str, size_t size, const char *format, va_list ap) {
  int ret = -1;
#if defined(_MSC_VER)
  if (str == NULL || size == 0) {
    ret = _vscprintf(format, ap);
  } else {
    ret = _vsnprintf_s(str, size, (size_t)-1, format, ap);
  }
#elif defined(__WATCOMC__)
  {
    char scratch[1024];
    ret = vsnprintf(scratch, sizeof(scratch), format, ap);
    if (str != NULL && size > 0) {
      size_t copy_len =
          (ret >= 0 && (size_t)ret < size) ? (size_t)ret : (size - 1);
      if (ret < 0) {
        copy_len = 0;
      }
      memcpy(str, scratch, copy_len);
      str[copy_len] = '\0';
    }
  }
#elif defined(C89STRINGUTILS_HAVE_VSNPRINTF) || defined(__CYGWIN__) ||         \
    defined(__linux__) || defined(__APPLE__) || defined(_WIN32)
  if (str == NULL) {
    ret = vsnprintf(NULL, 0, format, ap);
  } else {
    ret = vsnprintf(str, size, format, ap);
  }
#else
  {
    char scratch[1024];
    ret = vsprintf(scratch, format, ap);
    if (str != NULL && size > 0) {
      size_t copy_len =
          (ret >= 0 && (size_t)ret < size) ? (size_t)ret : (size - 1);
      if (ret < 0) {
        copy_len = 0;
      }
      memcpy(str, scratch, copy_len);
      str[copy_len] = '\0';
    }
  }
#endif
  return do_mock_vsnprintf(size, ret);
}

/**
 * @brief Mock vscprintf
 * @param format the format string
 * @param ap the va_list
 * @return the written length
 */
int mock_vscprintf(const char *format, va_list ap) {
  int ret = -1;
#if defined(_MSC_VER) ||                                                       \
    (defined(_WIN32) &&                                                        \
     (!defined(__MINGW32__) ||                                                 \
      (!defined(_UCRT) &&                                                      \
       (!defined(__USE_MINGW_ANSI_STDIO) || !__USE_MINGW_ANSI_STDIO))))
  ret = _vscprintf(format, ap);
#elif defined(__WATCOMC__)
  {
    char scratch[1024];
    ret = vsnprintf(scratch, sizeof(scratch), format, ap);
  }
#elif defined(C89STRINGUTILS_HAVE_VSNPRINTF) || defined(__CYGWIN__) ||         \
    defined(__linux__) || defined(__APPLE__) || defined(_WIN32)
  ret = vsnprintf(NULL, 0, format, ap);
#else
  {
    char scratch[1024];
    ret = vsprintf(scratch, format, ap);
  }
#endif
  return do_mock_vsnprintf(0, ret);
}

/**
 * @brief Mock vsnprintf_s
 * @param buffer the buffer
 * @param sizeOfBuffer the size of the buffer
 * @param count the count
 * @param format the format string
 * @param ap the va_list
 * @return the written length
 */
int mock_vsnprintf_s(char *buffer, size_t sizeOfBuffer, size_t count,
                     const char *format, va_list ap) {
  int ret = -1;
#if defined(C89STRINGUTILS_HAVE__VSNPRINTF_S) &&                               \
    (!defined(__MINGW32__) ||                                                  \
     (!defined(_UCRT) &&                                                       \
      (!defined(__USE_MINGW_ANSI_STDIO) || !__USE_MINGW_ANSI_STDIO)))
  ret = _vsnprintf_s(buffer, sizeOfBuffer, count, format, ap);
#else
  {
    size_t max_len = (count < sizeOfBuffer) ? (count + 1) : sizeOfBuffer;
    ret = vsnprintf(buffer, max_len, format, ap);
  }
#endif
  return do_mock_vsnprintf(sizeOfBuffer, ret);
}

/**
 * @brief Mock vsprintf
 * @param buffer the buffer
 * @param format the format string
 * @param ap the va_list
 * @return the written length
 */
int mock_vsprintf(char *buffer, const char *format, va_list ap) {
  int ret;
#if defined(_MSC_VER)
  ret = _vsnprintf_s(buffer, 9999, (size_t)-1, format, ap);
#elif defined(__APPLE__) || defined(__CYGWIN__) || defined(__linux__) ||       \
    defined(_WIN32)
  ret = vsnprintf(buffer, 9999, format, ap);
#else
  ret = vsprintf(buffer, format, ap);
#endif
  return do_mock_vsnprintf(9999, ret); /* size unknown, pass large */
}

/**
 * @brief Mock vfprintf
 * @param stream the stream
 * @param format the format string
 * @param ap the va_list
 * @return the written length
 */
int mock_vfprintf(FILE *stream, const char *format, va_list ap) {
  if (g_mock_log_debug_fail)
    return -1;
  return vfprintf(stream, format, ap);
}

/**
 * @brief Mock fprintf
 * @param stream the stream
 * @param format the format string
 * @param ... the va_list
 * @return the written length
 */
int mock_fprintf(FILE *stream, const char *format, ...) {
  int ret;
  va_list ap;
  if (g_mock_log_debug_fail)
    return -1;
  if (g_mock_fprintf_countdown >= 0) {
    if (g_mock_fprintf_countdown == 0)
      return -1;
    g_mock_fprintf_countdown--;
  }
  va_start(ap, format);
  ret = vfprintf(stream, format, ap);
  va_end(ap);
  return ret;
}

#if defined(C89STRINGUTILS_HAVE_VFPRINTF_S)
/**
 * @brief Mock vfprintf_s
 * @param stream the stream
 * @param format the format string
 * @param ap the va_list
 * @return the written length
 */
int mock_vfprintf_s(FILE *stream, const char *format, va_list ap) {
  if (g_mock_log_debug_fail)
    return -1;
  return vfprintf_s(stream, format, ap);
}
#endif

#if defined(C89STRINGUTILS_HAVE_FPRINTF_S)
/**
 * @brief Mock fprintf_s
 * @param stream the stream
 * @param format the format string
 * @param ... the va_list
 * @return the written length
 */
int mock_fprintf_s(FILE *stream, const char *format, ...) {
  int ret;
  va_list ap;
  if (g_mock_log_debug_fail)
    return -1;
  if (g_mock_fprintf_countdown >= 0) {
    if (g_mock_fprintf_countdown == 0)
      return -1;
    g_mock_fprintf_countdown--;
  }
  va_start(ap, format);
  ret = vfprintf_s(stream, format, ap);
  va_end(ap);
  return ret;
}
#endif

#if defined(C89STRINGUTILS_HAVE_STRERROR_S)
/**
 * @brief Mock strerror_s
 * @param buffer the buffer
 * @param sizeInBytes the size
 * @param errnum the error number
 * @return the error code
 */
int mock_strerror_s(char *buffer, size_t sizeInBytes, int errnum) {
  if (g_mock_strerror_null)
    return 22; /* EINVAL */
  return strerror_s(buffer, sizeInBytes, errnum);
}
#endif

/**
 * @brief Mock strerror
 * @param errnum the error number
 * @return the error string
 */
char *mock_strerror(int errnum) {
  if (g_mock_strerror_null)
    return NULL;
#if defined(_MSC_VER)
  {
    static char buf[256];
    if (strerror_s(buf, sizeof(buf), errnum) != 0) {
      return NULL;
    }
    return buf;
  }
#else
  return strerror(errnum);
#endif
}

#if defined(C89STRINGUTILS_HAVE_STRERROR_R)
#if defined(C89STRINGUTILS_STRERROR_R_CHAR_P)
char *mock_strerror_r(int errnum, char *buf, size_t buflen) {
  if (g_mock_strerror_null)
    return NULL;
  return strerror_r(errnum, buf, buflen);
}
#else
int mock_strerror_r(int errnum, char *buf, size_t buflen) {
  if (g_mock_strerror_null)
    return -1;
  return strerror_r(errnum, buf, buflen);
}
#endif
#endif

int g_mock_fopen_fail = 0;
FILE *mock_fopen(const char *filename, const char *mode) {
  if (g_mock_fopen_fail) {
    errno = 12;
    return NULL;
  }
#if defined(_MSC_VER)
  {
    FILE *f = NULL;
    if (fopen_s(&f, filename, mode) != 0)
      return NULL;
    return f;
  }
#else
  return fopen(filename, mode);
#endif
}

FILE *mock_freopen(const char *filename, const char *mode, FILE *stream) {
  if (g_mock_fopen_fail) {
    errno = 12;
    return NULL;
  }
#if defined(_MSC_VER)
  {
    FILE *f = NULL;
    if (freopen_s(&f, filename, mode, stream) != 0)
      return NULL;
    return f;
  }
#else
  return freopen(filename, mode, stream);
#endif
}

FILE *mock_tmpfile(void) {

  if (g_mock_fopen_fail) {
    errno = 12;
    return NULL;
  }
#if defined(_MSC_VER)
  {
    FILE *f = NULL;
    if (tmpfile_s(&f) != 0) {
      return NULL;
    }
    return f;
  }
#else
  return tmpfile();
#endif
}

#if defined(_MSC_VER)
#if defined(C89STRINGUTILS_HAVE_WCHAR_H) || defined(_MSC_VER)
/**
 * @brief Invalid parameter handler that does nothing.
 * @param expression the expression
 * @param function the function
 * @param file the file
 * @param line the line
 * @param pReserved the reserved pointer
 */
void myInvalidParameterHandler(const wchar_t *expression,
                               const wchar_t *function, const wchar_t *file,
                               unsigned int line, uintptr_t pReserved) {
  /* Do nothing, let the safe CRT function return the error code */
  if (expression != NULL && function != NULL && file != NULL && line != 0 &&
      pReserved != 0) {
    return;
  }
}
#endif
#endif

#if defined(C89STRINGUTILS_HAVE_STRNCPY_S)
int mock_strncpy_s(char *dest, size_t destsz, const char *src, size_t count) {
  if (g_mock_strncpy_s_countdown >= 0) {
    if (g_mock_strncpy_s_countdown == 0)
      return 34; /* ERANGE */
    g_mock_strncpy_s_countdown--;
  }
  return strncpy_s(dest, destsz, src, count);
}
#endif

#if defined(C89STRINGUTILS_HAVE_MEMCPY_S)
int mock_memcpy_s(void *dest, size_t destsz, const void *src, size_t count) {
  if (g_mock_memcpy_s_countdown >= 0) {
    if (g_mock_memcpy_s_countdown == 0)
      return 34; /* ERANGE */
    g_mock_memcpy_s_countdown--;
  }
  return memcpy_s(dest, destsz, src, count);
}
#endif

#if defined(C89STRINGUTILS_HAVE_STRCPY_S)
int mock_strcpy_s(char *dest, size_t destsz, const char *src) {
  if (g_mock_strcpy_s_countdown >= 0) {
    if (g_mock_strcpy_s_countdown == 0)
      return 34; /* ERANGE */
    g_mock_strcpy_s_countdown--;
  }
  return strcpy_s(dest, destsz, src);
}
#endif

#if defined(C89STRINGUTILS_HAVE_STRCAT_S)
int mock_strcat_s(char *dest, size_t destsz, const char *src) {
  if (g_mock_strcat_s_countdown >= 0) {
    if (g_mock_strcat_s_countdown == 0)
      return 34; /* ERANGE */
    g_mock_strcat_s_countdown--;
  }
  return strcat_s(dest, destsz, src);
}
#endif

int mock_ungetc(int c, FILE *stream) {
  if (g_mock_ungetc_countdown >= 0) {
    if (g_mock_ungetc_countdown == 0)
      return EOF;
    g_mock_ungetc_countdown--;
  }
  return ungetc(c, stream);
}

/* Add definitions that need to be in the test runner's main file. */
GREATEST_MAIN_DEFS();

/**
 * @brief Main function for tests.
 * @param argc Number of arguments.
 * @param argv Argument values.
 * @return Exit status.
 */

#if defined(_MSC_VER)
#if defined(_DEBUG)
#if defined(_WIN32) || defined(_WIN64)
extern __declspec(dllimport) void *__stdcall GetModuleHandleA(const char *);
extern
    __declspec(dllimport) void *__stdcall GetProcAddress(void *, const char *);
#endif
static int is_running_on_wine(void) {
#if defined(_WIN32) || defined(_WIN64)
  return GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") !=
         NULL;
#else
  return 0;
#endif
}
#endif /* defined(_DEBUG) */

int g_mock_CrtSetReportMode_fail = 0;
int mock_CrtSetReportMode(int reportType, int reportMode) {
  if (g_mock_CrtSetReportMode_fail)
    return -1;
#if defined(_DEBUG)
  {
    int rc;
#if defined(_DLL)
    if (is_running_on_wine())
      return 0;
#endif
    rc = _CrtSetReportMode(reportType, reportMode);
    if (rc == -1 && is_running_on_wine())
      return 0;
    return rc;
  }
#else
  if ((reportType | reportMode) != 0) {
    return 0;
  }
  return 0;
#endif
}
#ifdef _CrtSetReportMode
#undef _CrtSetReportMode
#endif
#define _CrtSetReportMode mock_CrtSetReportMode
#endif

/**
 * @brief Execute registered greatest test suites.
 * @param argc Number of arguments.
 * @param argv Argument values.
 * @return Runner exit status.
 */
static int run_greatest_suites(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(strnstr_suite);
  RUN_SUITE(safecrt_suite);
  RUN_SUITE(greatest_oom_suite);
  GREATEST_MAIN_END();
}

int real_main(int argc, char **argv) {
  int exit_code = 1;
  c89stringutils_constraint_handler_t old_constraint_handler = NULL;
  c89stringutils_constraint_handler_t restored_handler = NULL;
  int constraint_handler_set = 0;
#if defined(_MSC_VER)
  _invalid_parameter_handler old_param_handler =
      _set_invalid_parameter_handler(myInvalidParameterHandler);
  _invalid_parameter_handler restored_param_handler = NULL;
  int old_assert_mode = -1;
  int old_error_mode = -1;
  int old_warn_mode = -1;
  int restored_mode = 0;
  old_assert_mode = _CrtSetReportMode(_CRT_ASSERT, 0);
  if (old_assert_mode == -1) {
    goto cleanup;
  }
  old_error_mode = _CrtSetReportMode(_CRT_ERROR, 0);
  if (old_error_mode == -1) {
    goto cleanup;
  }
  old_warn_mode = _CrtSetReportMode(_CRT_WARN, 0);
  if (old_warn_mode == -1) {
    goto cleanup;
  }
#endif
  old_constraint_handler =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);
  constraint_handler_set = 1;

  exit_code = run_greatest_suites(argc, argv);
  goto cleanup;

cleanup:
  if (constraint_handler_set) {
    restored_handler =
        c89stringutils_set_constraint_handler_s(old_constraint_handler);
    if (restored_handler == NULL) {
      exit_code = 1;
    }
  }
#if defined(_MSC_VER)
  if (old_warn_mode != -1) {
    restored_mode = _CrtSetReportMode(_CRT_WARN, old_warn_mode);
  }
  if (old_error_mode != -1) {
    restored_mode = _CrtSetReportMode(_CRT_ERROR, old_error_mode);
  }
  if (old_assert_mode != -1) {
    restored_mode = _CrtSetReportMode(_CRT_ASSERT, old_assert_mode);
  }
  restored_param_handler = _set_invalid_parameter_handler(old_param_handler);
  if (restored_mode == -2 && restored_param_handler == NULL) {
    exit_code = 1;
  }
#endif
  return exit_code;
}

#undef _CrtSetReportMode

int main(int argc, char **argv) {
#if defined(_MSC_VER)
  int rc;
  g_mock_CrtSetReportMode_fail = 1;
  rc = real_main(argc, argv);
  g_mock_CrtSetReportMode_fail = 0;
  if (rc != 1)
    return 1;
#endif
  return real_main(argc, argv);
}
