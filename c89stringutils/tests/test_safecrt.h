#ifndef TEST_SAFECRT_H
#define TEST_SAFECRT_H

/* clang-format off */
#include <c89stringutils_safecrt.h>
#include <errno.h>
#include <greatest.h>
#if defined(C89STRINGUTILS_HAVE_WCHAR_H)
#include <wchar.h>
#endif
#include <setjmp.h>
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

static int g_constraint_hit = 0;
jmp_buf g_abort_env;
int g_aborted = 0;

/**
 * @brief Restore a saved constraint handler without discarding return values.
 * @param handler Handler to restore.
 */
static void
c89su_restore_handler_safecrt(c89stringutils_constraint_handler_t handler) {
  c89stringutils_constraint_handler_t prev =
      c89stringutils_set_constraint_handler_s(handler);
  if (prev == NULL) {
    g_constraint_hit = 0;
  }
}

/**
 * @brief Best-effort unlink of temporary test file clearing any stale errno.
 * @param path File path to remove.
 */
static void c89su_unlink_temp_safecrt(const char *path) {
  int rm_rc = remove(path);
  if (rm_rc != 0) {
    errno = 0;
  }
}

extern void mock_abort(void);
void mock_abort(void) {
  g_aborted = 1;
  longjmp(g_abort_env, 1);
}

static void test_handler(const char *msg, void *ptr, errno_t error) {
  if (msg != NULL || ptr != NULL || error != 0) {
    g_constraint_hit++;
    return;
  }
  g_constraint_hit++;
}

TEST test_set_constraint_handler(void) {
  volatile enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  c89stringutils_constraint_handler_t volatile orig =
      c89stringutils_set_constraint_handler_s(test_handler);

  g_constraint_hit = 0;
  c89stringutils_invoke_constraint_handler_s("test", NULL, 1);
  ASSERT_EQ_CLEANUP(1, g_constraint_hit);
  c89su_restore_handler_safecrt(orig);

  c89su_restore_handler_safecrt(NULL);
  g_aborted = 0;
  if (setjmp(g_abort_env) == 0) {
    c89stringutils_invoke_constraint_handler_s("abort handler", NULL, 1);
    C89SU_FAIL_CLEANUP("expected abort_handler_s to longjmp");
  } else {
    ASSERT_EQ_CLEANUP(1, g_aborted);
  }

  g_aborted = 0;
  if (setjmp(g_abort_env) == 0) {
    c89stringutils_invoke_constraint_handler_s(NULL, NULL, 1);
    C89SU_FAIL_CLEANUP("expected abort_handler_s with NULL msg to longjmp");
  } else {
    ASSERT_EQ_CLEANUP(1, g_aborted);
  }

cleanup:
  g_aborted = 0;
  g_constraint_hit = 0;
  c89su_restore_handler_safecrt(orig);
  return res;
}

TEST test_ignore_handler(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);
  ASSERT_CLEANUP(old != NULL);
  c89stringutils_invoke_constraint_handler_s("test ignore", NULL, 1);
  c89stringutils_ignore_handler_s(NULL, NULL, 0);

cleanup:
  c89su_restore_handler_safecrt(old);
  return res;
}

TEST test_sscanf_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  int val = 0;
  int val2 = 0;
  int rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_sscanf_s("123", "%d", &val);
  ASSERT_EQ_CLEANUP(1, rc);
  ASSERT_EQ_CLEANUP(123, val);

  rc = c89stringutils_sscanf_s("123", "%d %d", &val, &val2);
  ASSERT_EQ_CLEANUP(1, rc);
  ASSERT_EQ_CLEANUP(123, val);

  rc = c89stringutils_sscanf_s(NULL, "%d", &val);
  ASSERT_EQ_CLEANUP(-1, rc);

  rc = c89stringutils_sscanf_s("123", NULL);
  ASSERT_EQ_CLEANUP(-1, rc);

cleanup:
  c89su_restore_handler_safecrt(old);
  return res;
}

TEST test_fscanf_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  int val = 0;
  int rc;
  FILE *f = NULL;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  {
    errno_t open_rc = c89stringutils_fopen_s(&f, "tfscanf.txt", "w+");
    int fprintf_rc;
    ASSERT_EQ_CLEANUP(0, open_rc);
    ASSERT_CLEANUP(f != NULL);
    fprintf_rc = fprintf(f, "456");
    ASSERT_CLEANUP(fprintf_rc >= 0);
    rewind(f);
  }

  rc = c89stringutils_fscanf_s(f, "%d", &val);
  ASSERT_EQ_CLEANUP(1, rc);
  ASSERT_EQ_CLEANUP(456, val);

  rc = c89stringutils_fscanf_s(NULL, "%d", &val);
  ASSERT_EQ_CLEANUP(-1, rc);

  rc = c89stringutils_fscanf_s(f, NULL);
  ASSERT_EQ_CLEANUP(-1, rc);

  {
    int close_rc = fclose(f);
    int remove_rc;
    f = NULL;
    ASSERT_EQ_CLEANUP(0, close_rc);
    remove_rc = remove("tfscanf.txt");
    ASSERT_EQ_CLEANUP(0, remove_rc);
  }

cleanup:
  if (f != NULL) {
    fclose(f);
  }
  c89su_unlink_temp_safecrt("tfscanf.txt");
  c89su_restore_handler_safecrt(old);
  return res;
}

extern int g_mock_fopen_fail;

TEST test_fopen_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  FILE *f = NULL;
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_fopen_s(&f, "tfopen.txt", "w");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_CLEANUP(f != NULL);
  {
    int close_rc = fclose(f);
    int remove_rc;
    f = NULL;
    ASSERT_EQ_CLEANUP(0, close_rc);
    remove_rc = remove("tfopen.txt");
    ASSERT_EQ_CLEANUP(0, remove_rc);
  }

  rc = c89stringutils_fopen_s(NULL, "test.txt", "w");
  ASSERT_CLEANUP(rc != 0);
  rc = c89stringutils_fopen_s(&f, NULL, "w");
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f);
  rc = c89stringutils_fopen_s(&f, "test.txt", NULL);
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f);

  /* force fopen failure using flat 8.3 filename for MS-DOS 1.25+ */
  c89su_unlink_temp_safecrt("noexist.txt");
  rc = c89stringutils_fopen_s(&f, "noexist.txt", "r");
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f);

#if !defined(C89STRINGUTILS_HAVE_FOPEN_S)
  g_mock_fopen_fail = 1;
  rc = c89stringutils_fopen_s(&f, "test.txt", "w");
  g_mock_fopen_fail = 0;
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f);
#endif

cleanup:
  g_mock_fopen_fail = 0;
  if (f != NULL) {
    fclose(f);
  }
  c89su_unlink_temp_safecrt("tfopen.txt");
  c89su_unlink_temp_safecrt("test.txt");
  c89su_restore_handler_safecrt(old);
  return res;
}

TEST test_freopen_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  FILE *f = NULL;
  FILE *f2 = NULL;
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_fopen_s(&f, "tfreop1.txt", "w");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_CLEANUP(f != NULL);

  rc = c89stringutils_freopen_s(NULL, "t.txt", "w", NULL);
  ASSERT_CLEANUP(rc != 0);
  rc = c89stringutils_freopen_s(&f2, NULL, "w", f);
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f2);
  rc = c89stringutils_freopen_s(&f2, "t.txt", NULL, f);
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f2);
  rc = c89stringutils_freopen_s(&f2, "t.txt", "w", NULL);
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f2);

  rc = c89stringutils_freopen_s(&f2, "tfreop2.txt", "w", f);
  f = NULL;
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_CLEANUP(f2 != NULL);
  {
    int close_rc = fclose(f2);
    int remove_rc1;
    int remove_rc2;
    f2 = NULL;
    ASSERT_EQ_CLEANUP(0, close_rc);
    remove_rc1 = remove("tfreop1.txt");
    remove_rc2 = remove("tfreop2.txt");
    ASSERT_EQ_CLEANUP(0, remove_rc1);
    ASSERT_EQ_CLEANUP(0, remove_rc2);
  }

#if !defined(C89STRINGUTILS_HAVE_FREOPEN_S)
  rc = c89stringutils_fopen_s(&f, "tfreop1.txt", "w");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_CLEANUP(f != NULL);
  g_mock_fopen_fail = 1;
  rc = c89stringutils_freopen_s(&f2, "tfreop2.txt", "w", f);
  g_mock_fopen_fail = 0;
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f2);
  {
    int close_rc = fclose(f);
    int remove_rc1;
    f = NULL;
    ASSERT_EQ_CLEANUP(0, close_rc);
    remove_rc1 = remove("tfreop1.txt");
    ASSERT_EQ_CLEANUP(0, remove_rc1);
  }
#endif

cleanup:
  g_mock_fopen_fail = 0;
  if (f2 != NULL) {
    fclose(f2);
  }
  if (f != NULL && f != f2) {
    fclose(f);
  }
  c89su_unlink_temp_safecrt("tfreop1.txt");
  c89su_unlink_temp_safecrt("tfreop2.txt");
  c89su_unlink_temp_safecrt("t.txt");
  c89su_restore_handler_safecrt(old);
  return res;
}

TEST test_tmpfile_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  FILE *f = NULL;
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_tmpfile_s(&f);
  if (rc != 0 || f == NULL) {
    greatest_info.msg = NULL;
    res = GREATEST_TEST_RES_SKIP;
    goto cleanup;
  }
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_CLEANUP(f != NULL);
  {
    int close_rc = fclose(f);
    f = NULL;
    ASSERT_EQ_CLEANUP(0, close_rc);
  }

  rc = c89stringutils_tmpfile_s(NULL);
  ASSERT_CLEANUP(rc != 0);

#if !defined(C89STRINGUTILS_HAVE_TMPFILE_S)
  g_mock_fopen_fail = 1;
  rc = c89stringutils_tmpfile_s(&f);
  g_mock_fopen_fail = 0;
  ASSERT_CLEANUP(rc != 0);
  ASSERT_EQ_CLEANUP(NULL, f);
#endif

cleanup:
  g_mock_fopen_fail = 0;
  if (f != NULL) {
    fclose(f);
  }
  c89su_restore_handler_safecrt(old);
  return res;
}

#if defined(C89STRINGUTILS_HAVE_WCHAR_H)
TEST test_wcscpy_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  wchar_t dest[10];
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_wcscpy_s(dest, 10, L"test");
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_CLEANUP(wcscmp(dest, L"test") == 0);

  rc = c89stringutils_wcscpy_s(NULL, 10, L"test");
  ASSERT_CLEANUP(rc != 0);

  rc = c89stringutils_wcscpy_s(dest, 0, L"test");
  ASSERT_CLEANUP(rc != 0);

  rc = c89stringutils_wcscpy_s(dest, 10, NULL);
  ASSERT_CLEANUP(rc != 0);

  rc = c89stringutils_wcscpy_s(dest, 2, L"test");
  ASSERT_CLEANUP(rc != 0);

cleanup:
  c89su_restore_handler_safecrt(old);
  return res;
}

TEST test_wcsncpy_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  wchar_t dest[10];
  errno_t rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_wcsncpy_s(dest, 10, L"test", 8);
  ASSERT_EQ_CLEANUP(0, rc);

  rc = c89stringutils_wcsncpy_s(dest, 10, L"test", 2);
  ASSERT_EQ_CLEANUP(0, rc);
  ASSERT_CLEANUP(wcscmp(dest, L"te") == 0);

  rc = c89stringutils_wcsncpy_s(dest, 10, L"test", (size_t)-1);
  ASSERT_EQ_CLEANUP(0, rc);

  rc = c89stringutils_wcsncpy_s(dest, 3, L"test", (size_t)-1);
  ASSERT_EQ_CLEANUP(80, rc);

  rc = c89stringutils_wcsncpy_s(NULL, 10, L"test", 4);
  ASSERT_CLEANUP(rc != 0);

  rc = c89stringutils_wcsncpy_s(dest, 0, L"test", 4);
  ASSERT_CLEANUP(rc != 0);

  rc = c89stringutils_wcsncpy_s(dest, 10, NULL, 4);
  ASSERT_CLEANUP(rc != 0);

  rc = c89stringutils_wcsncpy_s(dest, 2, L"test", 4);
  ASSERT_CLEANUP(rc != 0);

  rc = c89stringutils_wcsncpy_s(dest, 2, L"test", (size_t)-1);
  ASSERT_CLEANUP(rc != 0);

cleanup:
  c89su_restore_handler_safecrt(old);
  return res;
}

static int test_vswprintf_wrapper(wchar_t *buffer, size_t sizeOfBuffer,
                                  const wchar_t *format, ...) {
  int rc;
  va_list args;
  va_start(args, format);
  rc = c89stringutils_vswprintf_s(buffer, sizeOfBuffer, format, args);
  va_end(args);
  return rc;
}

TEST test_swprintf_s(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  wchar_t dest[20];
  int rc;
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  rc = c89stringutils_swprintf_s(dest, 20, L"test %d", 123);
  if (rc < 0) {
    greatest_info.msg = NULL;
    res = GREATEST_TEST_RES_SKIP;
    goto cleanup;
  }
  ASSERT_CLEANUP(rc > 0);
  ASSERT_CLEANUP(wcscmp(dest, L"test 123") == 0);

  rc = test_vswprintf_wrapper(dest, 20, L"test %d", 123);
  ASSERT_CLEANUP(rc > 0);

  rc = c89stringutils_swprintf_s(NULL, 20, L"test %d", 123);
#if defined(_MSC_VER)
  ASSERT_CLEANUP(rc < 0 || rc == 8);
#else
  ASSERT_CLEANUP(rc < 0);
#endif

  rc = c89stringutils_swprintf_s(dest, 0, L"test %d", 123);
  ASSERT_CLEANUP(rc < 0);

  dest[0] = L'X';
  rc = c89stringutils_swprintf_s(dest, 20, NULL, 123);
  ASSERT_CLEANUP(rc < 0);
  ASSERT_EQ_CLEANUP(L'\0', dest[0]);

  rc = c89stringutils_swprintf_s(dest, 2, L"test %d", 123);
  ASSERT_CLEANUP(rc < 0);

  rc = c89stringutils_swprintf_s(dest, 20, L"%ls", L"");
  ASSERT_EQ_CLEANUP(0, rc);

cleanup:
  c89su_restore_handler_safecrt(old);
  return res;
}
#endif /* C89STRINGUTILS_HAVE_WCHAR_H */

extern int g_mock_ungetc_countdown;
extern int g_mock_strncpy_s_countdown;
extern int g_mock_strcat_s_countdown;
extern int g_mock_log_debug_fail;
extern int g_mock_fprintf_countdown;

static void reset_safecrt_mock_state(void) {
  g_mock_fopen_fail = 0;
  g_aborted = 0;
  g_constraint_hit = 0;
  g_mock_log_debug_fail = 0;
  g_mock_ungetc_countdown = -1;
  g_mock_strncpy_s_countdown = -1;
  g_mock_strcat_s_countdown = -1;
  g_mock_fprintf_countdown = -1;
}

SETUP_CB(mock_setup_safecrt_cb) {
  reset_safecrt_mock_state();
  CB_TRY(greatest_oom_reset());
}

TEARDOWN_CB(mock_teardown_safecrt_cb) {
  reset_safecrt_mock_state();
  CB_TRY(greatest_oom_reset());
}

#if defined(C89STRINGUTILS_FORCE_FALLBACKS)
TEST test_mock_sscanf_s_failures(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  int (*sscanf_s_fn)(const char *, const char *, ...) = c89stringutils_sscanf_s;
  int val = 0;
  int rc;
  char sbuf[16];
  const char *long_fmt =
      "%0000000000000000000000000000000000000000000000000000000000000d";
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  /* Whitespace in format & buffer, literal match/mismatch, %% match/mismatch */
  rc = c89stringutils_sscanf_s(" \t\n 42", " %d", &val);
  ASSERT_EQ_CLEANUP(1, rc);
  ASSERT_EQ_CLEANUP(42, val);

  rc = c89stringutils_sscanf_s("abc", "abd");
  ASSERT_EQ_CLEANUP(0, rc);

  rc = c89stringutils_sscanf_s("%42", "%%%d", &val);
  ASSERT_EQ_CLEANUP(1, rc);

  rc = c89stringutils_sscanf_s("x42", "%%%d", &val);
  ASSERT_EQ_CLEANUP(0, rc);

  /* Suppressing assignment %*d success and failure */
  rc = c89stringutils_sscanf_s("10 20", "%*d %d", &val);
  ASSERT_EQ_CLEANUP(1, rc);
  ASSERT_EQ_CLEANUP(20, val);

  rc = c89stringutils_sscanf_s("abc", "%*d %d", &val);
  ASSERT_EQ_CLEANUP(0, rc);

  /* Long format specifier > 60 chars */
  rc = sscanf_s_fn("123", long_fmt, &val);
  ASSERT_EQ_CLEANUP(-1, rc);

  /* Scanf brackets: %[^]a], %[]a], unclosed %[abc, unclosed %l */
  memset(sbuf, 0, sizeof(sbuf));
  rc = sscanf_s_fn("xyz]a", "%3[^]a]", sbuf, (unsigned)sizeof(sbuf));
  ASSERT_EQ_CLEANUP(1, rc);

  rc = sscanf_s_fn("]a", "%2[]a]", sbuf, (unsigned)sizeof(sbuf));
  ASSERT_EQ_CLEANUP(1, rc);

  rc = sscanf_s_fn("abc", "%[abc", sbuf, (unsigned)sizeof(sbuf));
  ASSERT_EQ_CLEANUP(0, rc);

  rc = sscanf_s_fn("123", "%l", &val);
  ASSERT_EQ_CLEANUP(0, rc);

  /* Regular %d failure (mismatch / EOF) */
  rc = c89stringutils_sscanf_s("xyz", "%d", &val);
  ASSERT_EQ_CLEANUP(0, rc);

#if defined(C89STRINGUTILS_HAVE_STRNCPY_S)
  {
    g_mock_strncpy_s_countdown = 0;
    rc = c89stringutils_sscanf_s("123", "%d", &val);
    g_mock_strncpy_s_countdown = -1;
    ASSERT_EQ_CLEANUP(-1, rc);
  }
#endif

#if defined(C89STRINGUTILS_HAVE_STRCAT_S)
  {
    g_mock_strcat_s_countdown = 0;
    rc = c89stringutils_sscanf_s("123", "%*d %d", &val);
    g_mock_strcat_s_countdown = -1;
    ASSERT_EQ_CLEANUP(-1, rc);
  }
#endif

cleanup:
  g_mock_strncpy_s_countdown = -1;
  g_mock_strcat_s_countdown = -1;
  c89su_restore_handler_safecrt(old);
  return res;
}

TEST test_mock_fscanf_s_failures(void) {
  enum greatest_test_res res = GREATEST_TEST_RES_PASS;
  int (*fscanf_s_fn)(FILE *, const char *, ...) = c89stringutils_fscanf_s;
  int rc;
  int close_rc;
  errno_t open_rc;
  int val = 0;
  char sbuf[16];
  FILE *f = NULL;
  const char *long_fmt =
      "%0000000000000000000000000000000000000000000000000000000000000d";
  c89stringutils_constraint_handler_t old =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);

  open_rc = c89stringutils_fopen_s(&f, "tfscmock.txt", "w+");
  ASSERT_EQ_CLEANUP(0, open_rc);
  ASSERT_CLEANUP(f != NULL);
  ASSERT_CLEANUP(fprintf(f, " 123") >= 0);
  rewind(f);

  g_mock_ungetc_countdown = 0;
  rc = c89stringutils_fscanf_s(f, " %d", &val);
  ASSERT_EQ_CLEANUP(-1, rc);

  rewind(f);
  g_mock_ungetc_countdown = 0;
  rc = c89stringutils_fscanf_s(f, "x%d", &val);
  ASSERT_EQ_CLEANUP(-1, rc);

  rewind(f);
  g_mock_ungetc_countdown = 0;
  rc = c89stringutils_fscanf_s(f, "%%%d", &val);
  ASSERT_EQ_CLEANUP(-1, rc);

  g_mock_ungetc_countdown = -1;

  /* Test whitespace reaching EOF, literal reaching EOF, %% reaching EOF */
  close_rc = fclose(f);
  f = NULL;
  ASSERT_EQ_CLEANUP(0, close_rc);
  open_rc = c89stringutils_fopen_s(&f, "tfscmock.txt", "w+");
  ASSERT_EQ_CLEANUP(0, open_rc);
  ASSERT_CLEANUP(f != NULL);
  ASSERT_CLEANUP(fprintf(f, "   ") >= 0);
  rewind(f);
  rc = c89stringutils_fscanf_s(f, " %d", &val);
  ASSERT_EQ_CLEANUP(0, rc);

  rewind(f);
  ASSERT_EQ_CLEANUP(0, fseek(f, 0, SEEK_END));
  rc = c89stringutils_fscanf_s(f, "x");
  ASSERT_EQ_CLEANUP(0, rc);

  rewind(f);
  ASSERT_EQ_CLEANUP(0, fseek(f, 0, SEEK_END));
  rc = c89stringutils_fscanf_s(f, "%%");
  ASSERT_EQ_CLEANUP(0, rc);

  /* Test literal match, %% match, %% mismatch non-EOF */
  close_rc = fclose(f);
  f = NULL;
  ASSERT_EQ_CLEANUP(0, close_rc);
  open_rc = c89stringutils_fopen_s(&f, "tfscmock.txt", "w+");
  ASSERT_EQ_CLEANUP(0, open_rc);
  ASSERT_CLEANUP(f != NULL);
  ASSERT_CLEANUP(fprintf(f, "x%% 10 20 xyz") >= 0);
  rewind(f);
  rc = c89stringutils_fscanf_s(f, "x%% %*d %d", &val);
  ASSERT_EQ_CLEANUP(1, rc);
  ASSERT_EQ_CLEANUP(20, val);

  rewind(f);
  rc = c89stringutils_fscanf_s(f, "%%");
  ASSERT_EQ_CLEANUP(0, rc);

  rewind(f);
  rc = c89stringutils_fscanf_s(f, "z");
  ASSERT_EQ_CLEANUP(0, rc);

  /* Test suppress failure at EOF, regular failure, sized %s, long format */
  ASSERT_EQ_CLEANUP(0, fseek(f, 0, SEEK_END));
  rc = c89stringutils_fscanf_s(f, "%*d");
  ASSERT_EQ_CLEANUP(0, rc);

  rewind(f);
  rc = c89stringutils_fscanf_s(f, "%d", &val);
  ASSERT_EQ_CLEANUP(0, rc);

  rewind(f);
  memset(sbuf, 0, sizeof(sbuf));
  rc = fscanf_s_fn(f, "%3s", sbuf, (unsigned)sizeof(sbuf));
  ASSERT_EQ_CLEANUP(1, rc);

  rewind(f);
  rc = fscanf_s_fn(f, long_fmt, &val);
  ASSERT_EQ_CLEANUP(-1, rc);

  close_rc = fclose(f);
  f = NULL;
  ASSERT_EQ_CLEANUP(0, close_rc);
  ASSERT_EQ_CLEANUP(0, remove("tfscmock.txt"));

cleanup:
  g_mock_ungetc_countdown = -1;
  if (f != NULL) {
    fclose(f);
  }
  c89su_unlink_temp_safecrt("tfscmock.txt");
  c89su_restore_handler_safecrt(old);
  return res;
}
#endif

SUITE(safecrt_suite) {
  SET_SETUP(mock_setup_safecrt_cb, NULL);
  SET_TEARDOWN(mock_teardown_safecrt_cb, NULL);
  RUN_TEST(test_set_constraint_handler);
  RUN_TEST(test_ignore_handler);
  RUN_TEST(test_sscanf_s);
  RUN_TEST(test_fscanf_s);
  RUN_TEST(test_fopen_s);
  RUN_TEST(test_freopen_s);
  RUN_TEST(test_tmpfile_s);
#if defined(C89STRINGUTILS_HAVE_WCHAR_H)
  RUN_TEST(test_wcscpy_s);
  RUN_TEST(test_wcsncpy_s);
  RUN_TEST(test_swprintf_s);
#endif
#if defined(C89STRINGUTILS_FORCE_FALLBACKS)
  RUN_TEST(test_mock_sscanf_s_failures);
#endif
#if defined(C89STRINGUTILS_FORCE_FALLBACKS)
  RUN_TEST(test_mock_fscanf_s_failures);
#endif
}

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
