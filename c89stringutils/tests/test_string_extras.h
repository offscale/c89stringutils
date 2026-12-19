/**
 * @file test_string_extras.h
 * @brief Tests for string extra functions.
 */
#ifndef TEST_STRING_EXTRAS_H
#define TEST_STRING_EXTRAS_H

/* clang-format off */
#include <greatest.h>

#include <c89stringutils_string_extras.h>
#include <c89stringutils_safecrt.h>
#include <c89stringutils_log.h>
#include <stdlib.h>
#include <errno.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifndef C89SU_TEST_CLEANUP_MACROS
/** @brief Guard macro for shared cleanup-aware greatest assertion helpers */
#define C89SU_TEST_CLEANUP_MACROS 1

#if defined(_MSC_VER)
/** @brief Constant loop condition avoiding MSVC C4127 and C4702 under /W4 /WX
 */
#define C89SU_TEST_WHILE_0 (0, 0)
#else
/** @brief Constant loop condition for standard C89 do-while macro wrappers */
#define C89SU_TEST_WHILE_0 0
#endif

/**
 * @brief Record a test failure in greatest_info and jump to local cleanup.
 * @param MSG Failure message string.
 */
#define C89SU_FAIL_CLEANUP(MSG)                                                \
  do {                                                                         \
    greatest_info.fail_file = __FILE__;                                        \
    greatest_info.fail_line = (unsigned int)__LINE__;                          \
    greatest_info.msg = (MSG);                                                 \
    res = GREATEST_TEST_RES_FAIL;                                              \
    goto cleanup;                                                              \
  } while (C89SU_TEST_WHILE_0)

/**
 * @brief Assert condition or jump to local cleanup label on failure.
 * @param COND Boolean condition expression.
 */
#define ASSERT_CLEANUP(COND)                                                   \
  do {                                                                         \
    greatest_info.assertions++;                                                \
    if (!(COND)) {                                                             \
      C89SU_FAIL_CLEANUP(#COND);                                               \
    }                                                                          \
  } while (C89SU_TEST_WHILE_0)

/**
 * @brief Assert equality or jump to local cleanup label on failure.
 * @param EXP Expected value expression.
 * @param GOT Actual value expression.
 */
#define ASSERT_EQ_CLEANUP(EXP, GOT)                                            \
  do {                                                                         \
    greatest_info.assertions++;                                                \
    if (!((EXP) == (GOT))) {                                                   \
      C89SU_FAIL_CLEANUP(#EXP " != " #GOT);                                    \
    }                                                                          \
  } while (C89SU_TEST_WHILE_0)

/**
 * @brief Assert string equality or jump to local cleanup label on failure.
 * @param EXP Expected NUL-terminated string.
 * @param GOT Actual NUL-terminated string.
 */
#define ASSERT_STR_EQ_CLEANUP(EXP, GOT)                                        \
  do {                                                                         \
    const char *c89su_exp_ = (EXP);                                            \
    const char *c89su_got_ = (GOT);                                            \
    greatest_info.assertions++;                                                \
    if (c89su_exp_ == NULL || c89su_got_ == NULL ||                            \
        strcmp(c89su_exp_, c89su_got_) != 0) {                                 \
      C89SU_FAIL_CLEANUP(#EXP " != " #GOT);                                    \
    }                                                                          \
  } while (C89SU_TEST_WHILE_0)
#endif /* !C89SU_TEST_CLEANUP_MACROS */

/** @brief Test buffer */
static const char *test_buffer = "hello world";
/** @brief Test target */
static const char *test_target = "hello\0\0\0";

/**
 * @brief Restore a saved constraint handler without discarding return values.
 * @param handler Handler to restore.
 */
static void
c89su_restore_handler_extras(c89stringutils_constraint_handler_t handler) {
  c89stringutils_constraint_handler_t prev =
      c89stringutils_set_constraint_handler_s(handler);
  if (prev == NULL) {
    return;
  }
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strnstr_should_succeed(void) {
  char *out;
  out = c89stringutils_strnstr(test_buffer, test_target, strlen(test_buffer));
  ASSERT_EQ_FMT(test_buffer, out, "%s");
  PASS();
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strnstr_should_fail(void) {
  char *out;
  out = c89stringutils_strnstr(test_buffer, "world", 5);
  ASSERT_EQ(NULL, out);
  out = c89stringutils_strnstr(test_buffer, "", 5);
  ASSERT_EQ(test_buffer, out);
  /* Many native strnstr implementations crash on NULL arguments */
  out = c89stringutils_strnstr(NULL, test_buffer, 5);
  ASSERT_EQ(NULL, out);
  out = c89stringutils_strnstr(test_buffer, NULL, 5);
  ASSERT_EQ(NULL, out);

  out = c89stringutils_strnstr("abcde", "abX", 5);
  ASSERT_EQ(NULL, out);
  out = c89stringutils_strnstr("abc", "abcd", 4);
  ASSERT_EQ(NULL, out);
  out = c89stringutils_strnstr("a", "abc", 10);
  ASSERT_EQ(NULL, out);
  PASS();
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_asprintf_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  int rc;
  rc = c89stringutils_asprintf(&s, "foo%s", "bar");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("foobar", s);

cleanup:
  free(s);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_asprintf_should_fail(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char sentinel = 'x';
  char *s = &sentinel;
  int rc;
  rc = c89stringutils_asprintf(NULL, "foo");
  ASSERT_EQ_CLEANUP(-1, rc);
  rc = c89stringutils_asprintf(&s, NULL);
  ASSERT_EQ_CLEANUP(-1, rc);
  ASSERT_EQ_CLEANUP(NULL, s);

cleanup:
  if (s != &sentinel) {
    c89stringutils_free(s);
  }
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_jasprintf_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  int rc1;
  int rc2;
  rc1 = c89stringutils_jasprintf(&s, "foo%s", "bar");
  ASSERT_EQ_CLEANUP(0, rc1);
  rc2 = c89stringutils_jasprintf(&s, "can%s", "haz");
  ASSERT_EQ_CLEANUP(0, rc2);
  ASSERT_STR_EQ_CLEANUP("foobarcanhaz", s);

cleanup:
  free(s);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strcasecmp_should_succeed(void) {
  int out;
  const char *same = "same";
  out = c89stringutils_strcasecmp(same, same);
  ASSERT_EQ(0, out);
  out = c89stringutils_strcasecmp("HeLlO", "hElLo");
  ASSERT_EQ(0, out);
  out = c89stringutils_strcasecmp("HeLlO", "hElLo2");
  ASSERT(out < 0);
  out = c89stringutils_strcasecmp("HeLlO2", "hElLo");
  ASSERT(out > 0);
  out = c89stringutils_strcasecmp("apple", "banana");
  ASSERT(out < 0);
  out = c89stringutils_strcasecmp("banana", "apple");
  ASSERT(out > 0);
#if !defined(C89STRINGUTILS_HAVE__STRICMP) &&                                  \
    !defined(C89STRINGUTILS_HAVE_STRCASECMP)
  ASSERT_EQ(0, c89stringutils_strcasecmp(NULL, NULL));
  ASSERT_EQ(-1, c89stringutils_strcasecmp(NULL, "test"));
  ASSERT_EQ(1, c89stringutils_strcasecmp("test", NULL));
#endif
  PASS();
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strncasecmp_should_succeed(void) {
  int out;
  out = c89stringutils_strncasecmp("HeLlO World", "hElLo Earth", 5);
  ASSERT_EQ(0, out);
  out = c89stringutils_strncasecmp("apple pie", "apple tart", 9);
  ASSERT(out < 0);
#if !defined(C89STRINGUTILS_HAVE__STRNICMP) &&                                 \
    !defined(C89STRINGUTILS_HAVE_STRNCASECMP)
  ASSERT_EQ(0, c89stringutils_strncasecmp(NULL, NULL, 5));
  ASSERT_EQ(-1, c89stringutils_strncasecmp(NULL, "test", 5));
  ASSERT_EQ(1, c89stringutils_strncasecmp("test", NULL, 5));
#endif
  PASS();
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strcasestr_should_succeed(void) {
  const char *haystack = "The Quick Brown Fox";
  char *out;
  out = c89stringutils_strcasestr(haystack, "bRoWn");
  ASSERT(out != NULL);
  ASSERT(strcmp("Brown Fox", out) == 0);
  out = c89stringutils_strcasestr(haystack, "red");
  ASSERT(out == NULL);
  out = c89stringutils_strcasestr(haystack, "");
  ASSERT(out == haystack);
  out = c89stringutils_strcasestr("", "");
  ASSERT(out != NULL);
#if !defined(C89STRINGUTILS_HAVE_STRCASESTR) ||                                \
    defined(C89STRINGUTILS_FORCE_FALLBACKS)
  out = c89stringutils_strcasestr(NULL, haystack);
  ASSERT(out == NULL);
  out = c89stringutils_strcasestr(haystack, NULL);
  ASSERT(out == NULL);
#endif

  out = c89stringutils_strcasestr("abcde", "abX");
  ASSERT_EQ(NULL, out);
  PASS();
}

/**
 * @brief Test case for strerror_s
 * @return enum test result
 */
TEST x_strerror_s_should_succeed(void) {
  char buf[256];
  errno_t rc;
  rc = c89stringutils_strerror_s(buf, sizeof(buf), ENOMEM);
  ASSERT_EQ(0, rc);
  ASSERT(strlen(buf) > 0);

  rc = c89stringutils_strerror_s(NULL, 100, ENOMEM);
  ASSERT(rc != 0);

  rc = c89stringutils_strerror_s(buf, 0, ENOMEM);
  ASSERT(rc != 0);

  buf[0] = '\0';
  rc = c89stringutils_strerror_s(buf, sizeof(buf), 9999);
  if (rc == 0) {
    ASSERT(strlen(buf) > 0);
  } else {
    ASSERT_EQ(22, rc);
  }
  PASS();
}

/**
 * @brief Wrapper for vsnprintf_s for testing.
 */
static int test_vsnprintf_s_wrapper(char *s, size_t n, const char *format, ...)
    C89STRINGUTILS_FORMAT_PRINTF(3, 4);
static int test_vsnprintf_s_wrapper(char *s, size_t n, const char *format,
                                    ...) {
  int rc;
  va_list args;
  va_start(args, format);
  rc = c89stringutils_vsnprintf_s(s, n, format, args);
  va_end(args);
  return rc;
}

/**
 * @brief Wrapper for vsnprintf for testing.
 */
static int test_vsnprintf_wrapper(char *s, size_t n, const char *format, ...)
    C89STRINGUTILS_FORMAT_PRINTF(3, 4);
static int test_vsnprintf_wrapper(char *s, size_t n, const char *format, ...) {
  int rc;
  va_list args;
  va_start(args, format);
  rc = c89stringutils_vsnprintf(s, n, format, args);
  va_end(args);
  return rc;
}

/**
 * @brief Test case for snprintf_s
 * @return enum test result
 */
TEST x_snprintf_s_should_succeed(void) {
  char buf[20];
  int rc;
  rc = c89stringutils_snprintf_s(buf, sizeof(buf), "test %d", 123);
  ASSERT(rc == 8);
  ASSERT_STR_EQ("test 123", buf);

  rc = c89stringutils_snprintf_s(NULL, 0, "test");
  ASSERT(rc < 0);

  rc = c89stringutils_snprintf_s(buf, 0, "test");
  ASSERT(rc < 0);

  rc = test_vsnprintf_s_wrapper(buf, sizeof(buf), "test %d", 123);
  ASSERT(rc == 8);
  ASSERT_STR_EQ("test 123", buf);

  rc = test_vsnprintf_s_wrapper(NULL, 0, "test");
  ASSERT(rc < 0);

  rc = test_vsnprintf_s_wrapper(buf, 0, "test");
  ASSERT(rc < 0);
  PASS();
}

/**
 * @brief Test case for snprintf
 * @return enum test result
 */
TEST x_snprintf_should_succeed(void) {
  char buf[20];
  int rc;
  rc = c89stringutils_snprintf(buf, sizeof(buf), "test %d", 123);
  ASSERT_EQ(8, rc);
  ASSERT_STR_EQ("test 123", buf);

  rc = c89stringutils_snprintf(NULL, 0, "test");
  ASSERT(rc >= 0); /* standard snprintf behavior */

  rc = test_vsnprintf_wrapper(buf, sizeof(buf), "test %d", 123);
  ASSERT_EQ(8, rc);
  ASSERT_STR_EQ("test 123", buf);

  rc = test_vsnprintf_wrapper(NULL, 0, "test");
  ASSERT(rc >= 0); /* standard snprintf behavior */
  PASS();
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strerrorlen_s_should_succeed(void) {
  size_t out;
  out = c89stringutils_strerrorlen_s(ENOMEM);
  ASSERT(out > 0);
  out = c89stringutils_strerrorlen_s(400);
  ASSERT_EQ(8u, out); /* 400: "null ptr" */
  out = c89stringutils_strerrorlen_s(410);
  ASSERT_EQ(10u, out); /* 410: "wrong size" */
  out = c89stringutils_strerrorlen_s(9999);
  ASSERT(out <= 256u);
  PASS();
}

/* vasprintf can be tested implicitly via asprintf, but let's test it directly
 * just in case */
/**
 * @brief Wrapper for vasprintf for testing.
 * @param str A pointer to a string pointer where the allocated string will be
 * stored.
 * @param fmt The format string.
 * @param ... The arguments.
 * @return exit code
 */
static int test_vasprintf_wrapper(char **str, const char *fmt, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);
static int test_vasprintf_wrapper(char **str, const char *fmt, ...) {
  int rc;
  va_list ap;
  va_start(ap, fmt);
  rc = c89stringutils_vasprintf(str, fmt, ap);
  va_end(ap);
  return rc;
}

#if !defined(C89STRINGUTILS_HAVE_ASPRINTF) ||                                  \
    defined(C89STRINGUTILS_FORCE_FALLBACKS)
/**
 * @brief Wrapper for alias vasprintf for testing.
 * @param str A pointer to a string pointer where the allocated string will be
 * stored.
 * @param fmt The format string.
 * @param ... The arguments.
 * @return exit code
 */
static int test_alias_vasprintf_wrapper(char **str, const char *fmt, ...)
    C89STRINGUTILS_FORMAT_PRINTF(2, 3);
static int test_alias_vasprintf_wrapper(char **str, const char *fmt, ...) {
  int rc;
  va_list ap;
  va_start(ap, fmt);
  rc = vasprintf(str, fmt, ap);
  va_end(ap);
  return rc;
}
#endif

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_vasprintf_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  int rc;
  rc = test_vasprintf_wrapper(&s, "test %d", 123);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("test 123", s);
  free(s);
  s = NULL;
#if !defined(C89STRINGUTILS_HAVE_ASPRINTF) ||                                  \
    defined(C89STRINGUTILS_FORCE_FALLBACKS)
  /* Test aliases if they are compiled in this environment */
  rc = asprintf(&s, "alias %d", 456);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("alias 456", s);
  free(s);
  s = NULL;

  rc = test_alias_vasprintf_wrapper(&s, "valias %d", 789);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("valias 789", s);
  free(s);
  s = NULL;
#endif

cleanup:
  free(s);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_vasprintf_should_fail(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char sentinel = 'x';
  char *s = &sentinel;
  int rc;
  rc = test_vasprintf_wrapper(NULL, "test %d", 123);
  ASSERT_EQ_CLEANUP(-1, rc);
  rc = test_vasprintf_wrapper(&s, NULL);
  ASSERT_EQ_CLEANUP(-1, rc);
  ASSERT_EQ_CLEANUP(NULL, s);

cleanup:
  if (s != &sentinel) {
    c89stringutils_free(s);
  }
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_log_debug_should_succeed(void) {
  int rc;
  rc = LOG_DEBUG("test log debug: %d", 1);
  ASSERT(rc >= 0);
  rc = c89stringutils_log_debug("direct call %s", "test");
  ASSERT(rc >= 0);
  PASS();
}

/** @brief Mock state for log_debug failure */
extern int g_mock_log_debug_fail;
extern int g_mock_fprintf_countdown;

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_log_debug_should_fail(void) {
#ifdef C89STRINGUTILS_TEST_MOCKS
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  int rc;
  g_mock_log_debug_fail = 1;
  rc = LOG_DEBUG("this should fail gracefully: %d", 1);
  ASSERT_EQ_CLEANUP(-1, rc);
  rc = c89stringutils_log_debug("this should also fail gracefully");
  ASSERT_EQ_CLEANUP(-1, rc);
  g_mock_log_debug_fail = 0;

  g_mock_fprintf_countdown = 0;
  rc = c89stringutils_log_debug("vfprintf succeeds, fprintf newline fails");
  ASSERT_EQ_CLEANUP(-1, rc);

cleanup:
  g_mock_log_debug_fail = 0;
  g_mock_fprintf_countdown = -1;
  return res;
#else
  PASS();
#endif
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strcpy_s_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char buf[20];
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_strcpy_s(buf, sizeof(buf), "hello");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello", buf);

  rc = c89stringutils_strcpy_s(NULL, sizeof(buf), "hello");
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strcpy_s(buf, 0, "hello");
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strcpy_s(buf, sizeof(buf), NULL);
  ASSERT_EQ_CLEANUP(22, rc);
  ASSERT_EQ_CLEANUP('\0', buf[0]);

  rc = c89stringutils_strcpy_s(buf, 5, "hello");
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */
  ASSERT_EQ_CLEANUP('\0', buf[0]);

cleanup:
  c89su_restore_handler_extras(old);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strncpy_s_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char buf[20];
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_strncpy_s(buf, sizeof(buf), "hello", 10);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello", buf);

  rc = c89stringutils_strncpy_s(buf, sizeof(buf), "hello world", 5);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello", buf);

  rc = c89stringutils_strncpy_s(buf, sizeof(buf), "hello",
                                (rsize_t)-1); /* _TRUNCATE */
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello", buf);

  rc = c89stringutils_strncpy_s(buf, 6, "hello world", (rsize_t)-1);
  ASSERT_EQ_CLEANUP(80, rc); /* STRUNCATE / ERANGE depending on platform,
                                Windows says STRUNCATE which is 80 */
  ASSERT_STR_EQ_CLEANUP("hello", buf);

  rc = c89stringutils_strncpy_s(NULL, sizeof(buf), "hello", 10);
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strncpy_s(buf, 0, "hello", 10);
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strncpy_s(buf, sizeof(buf), NULL, 10);
  ASSERT_EQ_CLEANUP(22, rc);
  ASSERT_EQ_CLEANUP('\0', buf[0]);

  rc = c89stringutils_strncpy_s(buf, 5, "hello world", 10);
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */
  ASSERT_EQ_CLEANUP('\0', buf[0]);

cleanup:
  c89su_restore_handler_extras(old);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strcat_s_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char buf[20] = "hello";
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_strcat_s(buf, sizeof(buf), " world");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello world", buf);

  rc = c89stringutils_strcat_s(NULL, sizeof(buf), "!");
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strcat_s(buf, 0, "!");
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strcat_s(buf, sizeof(buf), NULL);
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strcpy_s(buf, sizeof(buf), "1234567890123456789");
  ASSERT_EQ_CLEANUP(0, rc);
  rc = c89stringutils_strcat_s(buf, sizeof(buf), "!");
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */
  ASSERT_EQ_CLEANUP('\0', buf[0]);

  rc = c89stringutils_strcpy_s(buf, sizeof(buf), "");
  ASSERT_EQ_CLEANUP(0, rc);
  rc = c89stringutils_strcat_s(buf, 5, "123456");
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE when strlen(src) >= destsz */

  /* buffer not null terminated */
  memset(buf, 'A', sizeof(buf));
  rc = c89stringutils_strcat_s(buf, sizeof(buf), "!");
  ASSERT_CLEANUP(rc == 22 || rc == 34); /* EINVAL or ERANGE */

cleanup:
  c89su_restore_handler_extras(old);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_strncat_s_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char buf[20] = "hello";
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_strncat_s(buf, sizeof(buf), " world", 6);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello world", buf);

  {
    errno_t cpy_rc = c89stringutils_strcpy_s(buf, sizeof(buf), "hello");
    ASSERT_EQ_CLEANUP(0, cpy_rc);
  }
  rc = c89stringutils_strncat_s(buf, sizeof(buf), " world!", 6);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello world", buf);

  rc = c89stringutils_strncat_s(buf, sizeof(buf), "!", 5);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello world!", buf);

  {
    errno_t cpy_rc = c89stringutils_strcpy_s(buf, sizeof(buf), "hello");
    ASSERT_EQ_CLEANUP(0, cpy_rc);
  }
  rc = c89stringutils_strncat_s(buf, sizeof(buf), " world",
                                (rsize_t)-1); /* _TRUNCATE */
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello world", buf);

  {
    errno_t cpy_rc =
        c89stringutils_strcpy_s(buf, sizeof(buf), "12345678901234");
    ASSERT_EQ_CLEANUP(0, cpy_rc);
  }
  rc = c89stringutils_strncat_s(buf, sizeof(buf), "567890",
                                (rsize_t)-1); /* _TRUNCATE */
  ASSERT_EQ_CLEANUP(80, rc);                  /* STRUNCATE */
  ASSERT_STR_EQ_CLEANUP("1234567890123456789", buf);

  {
    errno_t cpy_rc = c89stringutils_strcpy_s(buf, sizeof(buf), "");
    ASSERT_EQ_CLEANUP(0, cpy_rc);
  }
  rc = c89stringutils_strncat_s(buf, 5, "123456", (rsize_t)-1);
  ASSERT_EQ_CLEANUP(80, rc); /* STRUNCATE when strlen(src) >= destsz */
  ASSERT_STR_EQ_CLEANUP("1234", buf);

  rc = c89stringutils_strncat_s(NULL, sizeof(buf), "!", 1);
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strncat_s(buf, 0, "!", 1);
  ASSERT_EQ_CLEANUP(22, rc);

  rc = c89stringutils_strncat_s(buf, sizeof(buf), NULL, 1);
  ASSERT_EQ_CLEANUP(22, rc);

  {
    errno_t cpy_rc =
        c89stringutils_strcpy_s(buf, sizeof(buf), "1234567890123456789");
    ASSERT_EQ_CLEANUP(0, cpy_rc);
  }
  rc = c89stringutils_strncat_s(buf, sizeof(buf), "!", 1);
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */
  ASSERT_EQ_CLEANUP('\0', buf[0]);

  /* buffer not null terminated */
  memset(buf, 'A', sizeof(buf));
  rc = c89stringutils_strncat_s(buf, sizeof(buf), "!", 1);
  ASSERT_EQ_CLEANUP(22, rc); /* EINVAL */

cleanup:
  c89su_restore_handler_extras(old);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_asprintf_realloc_path(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  int rc;
  /* generate a string longer than INIT_SZ (128) to trigger realloc */
  char big[200];
  memset(big, 'A', 199);
  big[199] = '\0';
  rc = c89stringutils_asprintf(&s, "%s", big);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP(big, s);

cleanup:
  free(s);
  return res;
}

/** @brief Mock state for malloc failure */
extern int g_mock_malloc_fail;
/** @brief Mock state for realloc failure */
extern int g_mock_realloc_fail;
/** @brief Mock state for vsnprintf failure */
extern int g_mock_vsnprintf_fail;
/** @brief Mock state for vsnprintf return */
extern int g_mock_vsnprintf_ret;
/** @brief Mock state for strerror returning null */
extern int g_mock_strerror_null;

/** @brief Mock state for vsnprintf call count trigger */
extern int g_mock_vsnprintf_fail_call;
/** @brief Mock state for vsnprintf call count */
extern int g_mock_vsnprintf_call_count;
/** @brief Mock state for vsnprintf second return */
extern int g_mock_vsnprintf_ret2;
/** @brief Mock state for vsnprintf failing on large sizes */
extern int g_mock_vsnprintf_fail_on_large_size;

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_mock_failures(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  char sentinel = 'x';
  char *sptr = &sentinel;
  int rc;
#if !defined(C89STRINGUTILS_HAVE_STRERROR_S)
  size_t len;
#endif

  printf("Testing malloc fail\n");
  g_mock_malloc_fail = 1;
  ASSERT_EQ_CLEANUP(-1, c89stringutils_asprintf(&s, "test"));
  ASSERT_EQ_CLEANUP(-1, c89stringutils_jasprintf(&s, "test"));
  ASSERT_EQ_CLEANUP(-1, jasprintf(&s, "test"));
  g_mock_malloc_fail = 0;

  printf("Testing realloc fail\n");
  g_mock_vsnprintf_fail = 1;
  g_mock_vsnprintf_ret = 200; /* force realloc path */
  g_mock_realloc_fail = 1;
  ASSERT_EQ_CLEANUP(-1, c89stringutils_asprintf(&s, "test"));
  g_mock_vsnprintf_fail = 0;
  g_mock_realloc_fail = 0;

  printf("Testing realloc fail in exponential loop\n");
  g_mock_vsnprintf_call_count = 0;
  g_mock_vsnprintf_fail = 1;
  g_mock_vsnprintf_ret = -1;
  g_mock_realloc_fail = 1;
  ASSERT_EQ_CLEANUP(-1, c89stringutils_asprintf(&s, "test"));
  g_mock_vsnprintf_fail = 0;
  g_mock_realloc_fail = 0;

  printf("Testing success after exponential loop\n");
  g_mock_vsnprintf_call_count = 0;
  g_mock_vsnprintf_fail_call = 2;
  g_mock_vsnprintf_fail = 1;
  g_mock_vsnprintf_ret = -1;
  g_mock_vsnprintf_ret2 = 5;
  rc = c89stringutils_asprintf(&s, "test");
  g_mock_vsnprintf_fail = 0;
  g_mock_vsnprintf_fail_call = 0;
  ASSERT_EQ_CLEANUP(0, rc);
  free(s);
  s = NULL;

  /* Test rc >= current_sz after exponential loop */
  g_mock_vsnprintf_call_count = 0;
  g_mock_vsnprintf_fail_call = 2;
  g_mock_vsnprintf_fail = 1;
  g_mock_vsnprintf_ret = -1;
  g_mock_vsnprintf_ret2 = 300;
  rc = c89stringutils_asprintf(&s, "test");
  g_mock_vsnprintf_fail = 0;
  g_mock_vsnprintf_fail_call = 0;
  ASSERT_EQ_CLEANUP(-1, rc);

  g_mock_vsnprintf_call_count = 0;
  g_mock_vsnprintf_fail_call = 0;
  g_mock_vsnprintf_fail = 1;
  g_mock_vsnprintf_ret = INT_MAX;
  rc = c89stringutils_asprintf(&s, "test");
  g_mock_vsnprintf_fail = 0;
  ASSERT_EQ_CLEANUP(-1, rc);

  g_mock_vsnprintf_fail = 1;
  g_mock_vsnprintf_ret = -1;
  ASSERT_EQ_CLEANUP(-1, c89stringutils_asprintf(&s, "test"));
  ASSERT_EQ_CLEANUP(-1, c89stringutils_jasprintf(&s, "test"));
  ASSERT_EQ_CLEANUP(-1, jasprintf(&s, "test"));
  g_mock_vsnprintf_fail = 0;

  /* To trigger realloc failure dynamically without brittle call counts */
  {
    char big[200];
    memset(big, 'A', 199);
    big[199] = '\0';
    g_mock_vsnprintf_fail_on_large_size = 1;
    g_mock_vsnprintf_call_count = 0;
    {
      int ret_code = c89stringutils_asprintf(&s, "%s", big);
      ASSERT_EQ_CLEANUP(-1, ret_code);
    }

    g_mock_vsnprintf_fail_on_large_size = 2;
    g_mock_vsnprintf_call_count = 0;
    {
      int ret_code = c89stringutils_asprintf(&s, "%s", big);
      ASSERT_EQ_CLEANUP(-1, ret_code);
    }

    g_mock_vsnprintf_fail_on_large_size = 0;
  }

  s = (char *)malloc(10);
  ASSERT_CLEANUP(s != NULL);
#if defined(_MSC_VER)
  {
    errno_t cpy_rc = strcpy_s(s, 10, "123");
    ASSERT_EQ_CLEANUP(0, cpy_rc);
  }
#else
  strcpy(s, "123");
#endif
  g_mock_realloc_fail = 1;
  ASSERT_EQ_CLEANUP(-1, c89stringutils_jasprintf(&s, "test"));
  ASSERT_STR_EQ_CLEANUP("123", s);
  ASSERT_EQ_CLEANUP(-1, jasprintf(&s, "test"));
  ASSERT_STR_EQ_CLEANUP("123", s);
  g_mock_realloc_fail = 0;
  free(s);
  s = NULL;

  /* Cover missing paths */
  {
    char dummy[10];
    {
      int sn_rc = c89stringutils_snprintf(dummy, 10, "test");
      ASSERT_CLEANUP(sn_rc >= 0);
      sn_rc = c89stringutils_snprintf(NULL, 10, "test");
      ASSERT_CLEANUP(sn_rc >= 0);
      sn_rc = c89stringutils_snprintf(dummy, 0, "test");
      ASSERT_CLEANUP(sn_rc >= 0);

      g_mock_vsnprintf_fail = 1;
      g_mock_vsnprintf_ret = -1;
      sn_rc = c89stringutils_snprintf(NULL, 0, "test");
      ASSERT_EQ_CLEANUP(-1, sn_rc);
      sn_rc = c89stringutils_snprintf(dummy, sizeof(dummy), "test");
      ASSERT_EQ_CLEANUP(-1, sn_rc);
      g_mock_vsnprintf_fail = 0;
    }
#if !defined(C89STRINGUTILS_HAVE_STRCASESTR) ||                                \
    defined(C89STRINGUTILS_FORCE_FALLBACKS)
    ASSERT_EQ_CLEANUP(NULL, c89stringutils_strcasestr(NULL, "a"));
    ASSERT_EQ_CLEANUP(NULL, c89stringutils_strcasestr("a", NULL));
#endif
#if !defined(C89STRINGUTILS_HAVE_STRNSTR) ||                                   \
    defined(C89STRINGUTILS_FORCE_FALLBACKS)
    ASSERT_EQ_CLEANUP(NULL, c89stringutils_strnstr(NULL, "a", 1));
    ASSERT_EQ_CLEANUP(NULL, c89stringutils_strnstr("a", NULL, 1));
#endif
    {
      int (*vasprintf_fn)(char **, const char *, va_list) =
          c89stringutils_vasprintf;
      va_list empty_va;
      int vrc;
      memset(&empty_va, 0, sizeof(empty_va));
      vrc = vasprintf_fn(NULL, "a", empty_va);
      ASSERT_EQ_CLEANUP(-1, vrc);
      vrc = vasprintf_fn(&sptr, NULL, empty_va);
      ASSERT_EQ_CLEANUP(-1, vrc);
      ASSERT_EQ_CLEANUP(NULL, sptr);
    }
  }

#if !defined(C89STRINGUTILS_HAVE_STRERROR_S)
  g_mock_strerror_null = 1;
  len = c89stringutils_strerrorlen_s(9999);
  ASSERT_EQ_CLEANUP(0u, len);
  {
    char err_s_buf[10];
    err_s_buf[0] = 'X';
    ASSERT_EQ_CLEANUP(22, c89stringutils_strerror_s(err_s_buf, 10, 9999));
    ASSERT_EQ_CLEANUP('\0', err_s_buf[0]);
  }
  g_mock_malloc_fail = 1;
  ASSERT_EQ_CLEANUP(-1, c89stringutils_asprintf(&s, "test"));
  g_mock_malloc_fail = 0;
  g_mock_strerror_null = 0;
#endif

  ASSERT_EQ_CLEANUP(0, c89stringutils_strncasecmp("test", "TEST", 10));

cleanup:
  g_mock_malloc_fail = 0;
  g_mock_realloc_fail = 0;
  g_mock_vsnprintf_fail = 0;
  g_mock_vsnprintf_ret = 0;
  g_mock_vsnprintf_fail_call = 0;
  g_mock_vsnprintf_call_count = 0;
  g_mock_vsnprintf_ret2 = 0;
  g_mock_vsnprintf_fail_on_large_size = 0;
  g_mock_strerror_null = 0;
  if (sptr != &sentinel) {
    c89stringutils_free(sptr);
  }
  free(s);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_jasprintf_realloc_path(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  char big[200];
  int jas_rc1;
  int jas_rc2;
  memset(big, 'A', 199);
  big[199] = '\0';
  jas_rc1 = c89stringutils_jasprintf(&s, "%s", big);
  ASSERT_CLEANUP(jas_rc1 >= 0);
  jas_rc2 = c89stringutils_jasprintf(&s, "%s", big);
  ASSERT_CLEANUP(jas_rc2 >= 0);
  ASSERT_EQ_CLEANUP((size_t)398, strlen(s));

cleanup:
  free(s);
  return res;
}

/**
 * @brief Test case
 * @return enum test result
 */
TEST x_jasprintf_alias_should_succeed(void) {
#if defined(_MSC_VER) && _MSC_VER < 1900
  PASS();
#else
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  int rc1;
  int rc2;
  rc1 = jasprintf(&s, "foo%s", "bar");
  ASSERT_EQ_CLEANUP(0, rc1);
  rc2 = jasprintf(&s, "can%s", "haz");
  ASSERT_EQ_CLEANUP(0, rc2);
  ASSERT_STR_EQ_CLEANUP("foobarcanhaz", s);
  free(s);
  s = NULL;

  rc1 = jasprintf(NULL, "foo");
  ASSERT_EQ_CLEANUP(-1, rc1);
  rc1 = jasprintf(&s, NULL);
  ASSERT_EQ_CLEANUP(-1, rc1);

  rc1 = c89stringutils_jasprintf(NULL, "foo");
  ASSERT_EQ_CLEANUP(-1, rc1);
  rc1 = c89stringutils_jasprintf(&s, NULL);
  ASSERT_EQ_CLEANUP(-1, rc1);

cleanup:
  free(s);
  return res;
#endif
}

/* Suites can group multiple tests with common setup. */
/**
 * @brief Test suite
 */

extern int g_mock_calloc_fail;
extern int g_mock_use_greatest_oom;
extern int g_mock_strncpy_s_countdown;
extern int g_mock_memcpy_s_countdown;
extern int g_mock_strcpy_s_countdown;
extern int g_mock_strcat_s_countdown;
extern int g_mock_ungetc_countdown;
extern int g_mock_fprintf_countdown;
extern int g_mock_fopen_fail;

static greatest_err_t reset_string_extras_mock_state(void) {
  c89stringutils_error_t rst_rc = C89STRINGUTILS_SUCCESS;
  g_mock_malloc_fail = 0;
  g_mock_calloc_fail = 0;
  g_mock_realloc_fail = 0;
  g_mock_use_greatest_oom = 0;
  g_mock_vsnprintf_fail = 0;
  g_mock_vsnprintf_ret = 0;
  g_mock_strerror_null = 0;
  g_mock_log_debug_fail = 0;
  g_mock_fopen_fail = 0;
  g_mock_vsnprintf_fail_call = 0;
  g_mock_vsnprintf_call_count = 0;
  g_mock_vsnprintf_ret2 = 0;
  g_mock_vsnprintf_fail_on_large_size = 0;
  g_mock_strncpy_s_countdown = -1;
  g_mock_memcpy_s_countdown = -1;
  g_mock_strcpy_s_countdown = -1;
  g_mock_strcat_s_countdown = -1;
  g_mock_ungetc_countdown = -1;
  g_mock_fprintf_countdown = -1;
  rst_rc = c89stringutils_set_allocator(NULL);
  if (rst_rc != C89STRINGUTILS_SUCCESS) {
    return GREATEST_ERR_FAILURE;
  }
  return greatest_oom_reset();
}

SETUP_CB(mock_setup_extras_cb) { CB_TRY(reset_string_extras_mock_state()); }

TEARDOWN_CB(mock_teardown_extras_cb) {
  CB_TRY(reset_string_extras_mock_state());
}

#if defined(C89STRINGUTILS_FORCE_FALLBACKS)
TEST x_mock_strncpy_s_failure(void) {
#if defined(C89STRINGUTILS_HAVE_STRNCPY_S)
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char buf[256];
  int rc;
  g_mock_strncpy_s_countdown = 0;
  rc = c89stringutils_strerror_s(buf, sizeof(buf), 9999);
  g_mock_strncpy_s_countdown = -1;
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */

  g_mock_strncpy_s_countdown = 0;
  rc = c89stringutils_strerror_s(buf, sizeof(buf), 400);
  g_mock_strncpy_s_countdown = -1;
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */

cleanup:
  g_mock_strncpy_s_countdown = -1;
  return res;
#else
  PASS();
#endif
}

TEST x_mock_memcpy_s_failure(void) {
#if defined(C89STRINGUTILS_HAVE_MEMCPY_S)
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char buf[256];
  int rc;
  errno_t cpy_rc;

  cpy_rc = c89stringutils_strcpy_s(buf, sizeof(buf), "hello");
  ASSERT_EQ_CLEANUP(0, cpy_rc);
  g_mock_memcpy_s_countdown = 0;
  rc = c89stringutils_strncat_s(buf, sizeof(buf), " world!", 6);
  g_mock_memcpy_s_countdown = -1;
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */

  g_mock_memcpy_s_countdown = 0;
  rc = c89stringutils_strncat_s(buf, sizeof(buf), " world!", (rsize_t)-1);
  g_mock_memcpy_s_countdown = -1;
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */

  g_mock_memcpy_s_countdown = 1;
  rc = c89stringutils_strncat_s(buf, 15, "01234567890", (rsize_t)-1);
  g_mock_memcpy_s_countdown = -1;
  ASSERT_CLEANUP(rc == 34 || rc == 80);

  cpy_rc = c89stringutils_strcpy_s(buf, sizeof(buf), "hello");
  ASSERT_EQ_CLEANUP(0, cpy_rc);
  g_mock_memcpy_s_countdown = 0;
  rc = c89stringutils_strcat_s(buf, sizeof(buf), " world!");
  g_mock_memcpy_s_countdown = -1;
  ASSERT_EQ_CLEANUP(34, rc);

cleanup:
  g_mock_memcpy_s_countdown = -1;
  return res;
#else
  PASS();
#endif
}

TEST x_mock_strcpy_s_failure(void) {
#if defined(C89STRINGUTILS_HAVE_STRCPY_S)
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char buf[256];
  int rc;

  g_mock_strcpy_s_countdown = 0;
  rc = c89stringutils_strcpy_s(buf, sizeof(buf), "hello");
  g_mock_strcpy_s_countdown = -1;
  ASSERT_EQ_CLEANUP(34, rc); /* ERANGE */

cleanup:
  g_mock_strcpy_s_countdown = -1;
  return res;
#else
  PASS();
#endif
}
#endif

#if defined(C89STRINGUTILS_HAVE_MEMCPY_S)
/**
 * @brief Test jasprintf buffer preservation and cleanup when memcpy_s fails.
 * @return enum test result
 */
TEST x_mock_jasprintf_memcpy_failure(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  int rc;
  rc = c89stringutils_jasprintf(&s, "hello");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("hello", s);

  g_mock_memcpy_s_countdown = 0;
  rc = c89stringutils_jasprintf(&s, " world");
  g_mock_memcpy_s_countdown = -1;
  ASSERT_EQ_CLEANUP(-1, rc);
  ASSERT_STR_EQ_CLEANUP("hello", s);

cleanup:
  g_mock_memcpy_s_countdown = -1;
  c89stringutils_free(s);
  return res;
}
#endif

/**
 * @brief Test case for c89stringutils_free
 * @return enum test result
 */
TEST x_free_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *s = NULL;
  int rc;
  rc = c89stringutils_asprintf(&s, "free_%d", 1);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("free_1", s);
  c89stringutils_free(s);
  s = NULL;
  c89stringutils_free(NULL);

cleanup:
  c89stringutils_free(s);
  return res;
}

/**
 * @brief Test portable printf format specifier and 64-bit literal macros.
 * @return enum test result
 */
TEST x_format_specifiers_should_succeed(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  char *dyn = NULL;
  char buf[128];
  int rc;
  c89stringutils_int64_t i64_val = C89STRINGUTILS_INT64_C(-123456789);
  c89stringutils_uint64_t u64_val = C89STRINGUTILS_UINT64_C(987654321);
  size_t sz_val = (size_t)255;
  ptrdiff_t pd_val = (ptrdiff_t)-42;
#if defined(__I86__) || defined(_M_I86) ||                                     \
    (defined(INT_MAX) && INT_MAX <= 32767)
  long i32_val = -32000L;
  unsigned long u32_val = 64000UL;
#else
  int i32_val = -32000;
  unsigned int u32_val = 64000U;
#endif

  rc = C89STRINGUTILS_EXTENSION c89stringutils_snprintf(
      buf, sizeof(buf),
      NUM_FORMAT " " UNUM_FORMAT " %" C89STRINGUTILS_PRId64
                 " %" C89STRINGUTILS_PRIu64 " %" C89STRINGUTILS_PRIx64,
      i64_val, u64_val, i64_val, u64_val,
      (c89stringutils_uint64_t)C89STRINGUTILS_UINT64_C(0xbeef));
  ASSERT_CLEANUP(rc > 0);
  ASSERT_STR_EQ_CLEANUP("-123456789 987654321 -123456789 987654321 beef", buf);

  rc = C89STRINGUTILS_EXTENSION c89stringutils_snprintf(
      buf, sizeof(buf),
      SIZE_T_FORMAT " " SIZE_T_HEX_FORMAT " " PTRDIFF_T_FORMAT, sz_val, sz_val,
      pd_val);
  ASSERT_CLEANUP(rc > 0);
  ASSERT_STR_EQ_CLEANUP("255 ff -42", buf);

  rc = c89stringutils_snprintf(buf, sizeof(buf),
                               "%" C89STRINGUTILS_PRId32
                               " %" C89STRINGUTILS_PRIu32
                               " %" C89STRINGUTILS_PRIx32,
                               i32_val, u32_val, u32_val);
  ASSERT_CLEANUP(rc > 0);
  ASSERT_STR_EQ_CLEANUP("-32000 64000 fa00", buf);

  rc = C89STRINGUTILS_EXTENSION c89stringutils_asprintf(
      &dyn, SIZE_T_FORMAT ":" NUM_FORMAT, sz_val, i64_val);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_STR_EQ_CLEANUP("255:-123456789", dyn);

cleanup:
  c89stringutils_free(dyn);
  return res;
}

SUITE(strnstr_suite) {
  SET_SETUP(mock_setup_extras_cb, NULL);
  SET_TEARDOWN(mock_teardown_extras_cb, NULL);
  RUN_TEST(x_strnstr_should_succeed);
  RUN_TEST(x_strnstr_should_fail);
  RUN_TEST(x_format_specifiers_should_succeed);
  RUN_TEST(x_asprintf_should_succeed);
  RUN_TEST(x_asprintf_should_fail);
  RUN_TEST(x_asprintf_realloc_path);
  RUN_TEST(x_jasprintf_should_succeed);
  RUN_TEST(x_jasprintf_realloc_path);
  RUN_TEST(x_mock_failures);
  RUN_TEST(x_jasprintf_alias_should_succeed);
  RUN_TEST(x_free_should_succeed);
  RUN_TEST(x_strcasecmp_should_succeed);
  RUN_TEST(x_strncasecmp_should_succeed);
  RUN_TEST(x_strcasestr_should_succeed);
  RUN_TEST(x_strerror_s_should_succeed);
  RUN_TEST(x_snprintf_s_should_succeed);
  RUN_TEST(x_snprintf_should_succeed);
  RUN_TEST(x_strerrorlen_s_should_succeed);
  RUN_TEST(x_vasprintf_should_succeed);
  RUN_TEST(x_vasprintf_should_fail);
  RUN_TEST(x_log_debug_should_succeed);
  RUN_TEST(x_log_debug_should_fail);
  RUN_TEST(x_strcpy_s_should_succeed);
  RUN_TEST(x_strncpy_s_should_succeed);
  RUN_TEST(x_strcat_s_should_succeed);
  RUN_TEST(x_strncat_s_should_succeed);
#if defined(C89STRINGUTILS_FORCE_FALLBACKS)
  RUN_TEST(x_mock_strncpy_s_failure);
#endif
#if defined(C89STRINGUTILS_FORCE_FALLBACKS)
  RUN_TEST(x_mock_memcpy_s_failure);
#endif
#if defined(C89STRINGUTILS_FORCE_FALLBACKS)
  RUN_TEST(x_mock_strcpy_s_failure);
#endif
#if defined(C89STRINGUTILS_HAVE_MEMCPY_S)
  RUN_TEST(x_mock_jasprintf_memcpy_failure);
#endif
}

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* !TEST_STRING_EXTRAS_H */
