/**
 * @file test_greatest_oom.h
 * @brief Exhaustive greatest.h OOM fault-sweep mocking (vtable Pattern A and
 * CRT bridge Pattern B), heap budgets, LIFO DEFER cleanups, spies, chunked
 * mock streams, rich text/span diffs, and parametric RUN_TABLE tests.
 */
#ifndef TEST_GREATEST_OOM_H
#define TEST_GREATEST_OOM_H

/* clang-format off */
#include <greatest.h>
#include <c89stringutils_string_extras.h>
#include <c89stringutils_safecrt.h>
#include <c89stringutils_log.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

extern int g_mock_malloc_fail;
extern int g_mock_calloc_fail;
extern int g_mock_realloc_fail;
extern int g_mock_use_greatest_oom;

/** @brief Static string slot drained safely via LIFO DEFER. */
static char *s_defer_str_slot = NULL;
/** @brief Static spy pointer used by constraint-handler spy tests. */
static greatest_spy_t *s_active_constraint_spy = NULL;

/**
 * @brief Parametric table row for Safe CRT string copy/search verification.
 */
typedef struct c89su_table_row {
  /** @brief Case suffix name for RUN_TABLE. */
  const char *name;
  /** @brief Haystack / source string. */
  const char *haystack;
  /** @brief Case-insensitive needle string. */
  const char *needle;
  /** @brief Expected substring match offset (-1 if not found). */
  int expected_offset;
} c89su_table_row_t;

/**
 * @brief greatest_enum_str_fun adapter for c89stringutils_error_t defined via
 * zero-boilerplate ENUM_STR_CB.
 */
ENUM_STR_CB(test_c89su_err_str, value) {
  const char *name = NULL;
  c89stringutils_error_t rc =
      c89stringutils_error_string((c89stringutils_error_t)value, &name);
  return rc == C89STRINGUTILS_SUCCESS ? name : NULL;
}

/**
 * @brief Map greatest_err_t from greatest_allocator_t to
 * c89stringutils_error_t.
 * @param grc Result from greatest allocator callback.
 * @return Corresponding c89stringutils_error_t enumerator.
 */
static c89stringutils_error_t map_greatest_alloc_err(greatest_err_t grc) {
  if (grc == GREATEST_ERR_SUCCESS) {
    return C89STRINGUTILS_SUCCESS;
  }
  if (grc == GREATEST_ERR_OUT_OF_MEMORY) {
    return C89STRINGUTILS_ENOMEM;
  }
  if (grc == GREATEST_ERR_BOUNDS) {
    return C89STRINGUTILS_ERANGE;
  }
  return C89STRINGUTILS_EINVAL;
}

/**
 * @brief Pattern A vtable alloc bridge forwarding to greatest_allocator_t.
 * @param size Bytes requested.
 * @param udata Pointer to greatest_allocator_t.
 * @param out_ptr Output pointer receiving allocated block.
 * @return c89stringutils_error_t status.
 */
C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
vtable_bridge_alloc(size_t size, void *udata, void **out_ptr) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  if (gal == NULL) {
    return C89STRINGUTILS_EINVAL;
  }
  grc = gal->alloc_fn(size, gal->udata, out_ptr);
  return map_greatest_alloc_err(grc);
}

/**
 * @brief Pattern A vtable calloc bridge forwarding to greatest_allocator_t.
 * @param count Element count.
 * @param size Element byte size.
 * @param udata Pointer to greatest_allocator_t.
 * @param out_ptr Output pointer receiving zeroed block.
 * @return c89stringutils_error_t status.
 */
C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
vtable_bridge_calloc(size_t count, size_t size, void *udata, void **out_ptr) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  if (gal == NULL) {
    return C89STRINGUTILS_EINVAL;
  }
  grc = gal->calloc_fn(count, size, gal->udata, out_ptr);
  return map_greatest_alloc_err(grc);
}

/**
 * @brief Pattern A vtable realloc bridge forwarding to greatest_allocator_t.
 * @param ptr Existing pointer (or NULL).
 * @param new_size New requested byte capacity.
 * @param udata Pointer to greatest_allocator_t.
 * @param out_ptr Output pointer receiving resized block.
 * @return c89stringutils_error_t status.
 */
C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
vtable_bridge_realloc(void *ptr, size_t new_size, void *udata, void **out_ptr) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  if (gal == NULL) {
    return C89STRINGUTILS_EINVAL;
  }
  grc = gal->realloc_fn(ptr, new_size, gal->udata, out_ptr);
  return map_greatest_alloc_err(grc);
}

/**
 * @brief Pattern A vtable free bridge forwarding to greatest_allocator_t.
 * @param ptr Pointer to free (or NULL).
 * @param udata Pointer to greatest_allocator_t.
 * @return c89stringutils_error_t status.
 */
C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
vtable_bridge_free(void *ptr, void *udata) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  if (gal == NULL) {
    return C89STRINGUTILS_EINVAL;
  }
  grc = gal->free_fn(ptr, gal->udata);
  return map_greatest_alloc_err(grc);
}

/**
 * @brief Install greatest_allocator_t into c89stringutils_set_allocator.
 * @param out_gal Storage for greatest_allocator_t (must outlive usage).
 * @return GREATEST_ERR_SUCCESS on success, or error code.
 */
NO_DISCARD static greatest_err_t
install_vtable_oom_allocator(greatest_allocator_t *out_gal) {
  c89stringutils_allocator_t su_al;
  c89stringutils_error_t su_rc = C89STRINGUTILS_SUCCESS;
  greatest_err_t grc = GREATEST_ERR_SUCCESS;

  if (out_gal == NULL) {
    return GREATEST_ERR_NULL_ARG;
  }
  grc = greatest_oom_get_allocator(out_gal);
  if (grc != GREATEST_ERR_SUCCESS) {
    return grc;
  }
  su_al.alloc_fn = vtable_bridge_alloc;
  su_al.calloc_fn = vtable_bridge_calloc;
  su_al.realloc_fn = vtable_bridge_realloc;
  su_al.free_fn = vtable_bridge_free;
  su_al.udata = out_gal;
  su_rc = c89stringutils_set_allocator(&su_al);
  return su_rc == C89STRINGUTILS_SUCCESS ? GREATEST_ERR_SUCCESS
                                         : GREATEST_ERR_FAILURE;
}

/**
 * @brief LIFO DEFER callback restoring default c89stringutils allocator and
 * disabling Pattern B CRT OOM bridge.
 */
DEFER_CB(defer_reset_c89su_allocator, udata) {
  c89stringutils_error_t rc = C89STRINGUTILS_SUCCESS;
  if (udata != NULL) {
    CB_TRY(GREATEST_ERR_FAILURE);
  }
  g_mock_use_greatest_oom = 0;
  rc = c89stringutils_set_allocator(NULL);
  if (rc != C89STRINGUTILS_SUCCESS) {
    CB_TRY(GREATEST_ERR_FAILURE);
  }
}

/**
 * @brief LIFO DEFER callback freeing a char ** string slot.
 */
DEFER_CB(defer_free_str_slot, udata) {
  char **slot = (char **)udata;
  if (slot != NULL && *slot != NULL) {
    c89stringutils_free(*slot);
    *slot = NULL;
  }
}

/**
 * @brief Shared reset helper for greatest_oom_suite setup and teardown.
 * @return GREATEST_ERR_SUCCESS on success, or error code.
 */
NO_DISCARD static greatest_err_t oom_suite_do_reset(void) {
  c89stringutils_error_t rc = C89STRINGUTILS_SUCCESS;
  c89stringutils_constraint_handler_t prev_h = NULL;
  g_mock_malloc_fail = 0;
  g_mock_calloc_fail = 0;
  g_mock_realloc_fail = 0;
  g_mock_use_greatest_oom = 0;
  s_active_constraint_spy = NULL;
  if (s_defer_str_slot != NULL) {
    c89stringutils_free(s_defer_str_slot);
    s_defer_str_slot = NULL;
  }
  prev_h =
      c89stringutils_set_constraint_handler_s(c89stringutils_ignore_handler_s);
  if (prev_h == NULL) {
    return GREATEST_ERR_FAILURE;
  }
  rc = c89stringutils_set_allocator(NULL);
  if (rc != C89STRINGUTILS_SUCCESS) {
    return GREATEST_ERR_FAILURE;
  }
  return greatest_oom_reset();
}

SETUP_CB(oom_suite_setup_cb) { CB_TRY(oom_suite_do_reset()); }

TEARDOWN_CB(oom_suite_teardown_cb) { CB_TRY(oom_suite_do_reset()); }

/**
 * @brief Multi-step dynamic string & buffer pipeline exercised under both
 * Pattern A (vtable) and Pattern B (CRT bridge) OOM fault sweeps.
 * @param label Tag string embedded into formatted payload.
 * @return GREATEST_ERR_SUCCESS on full run, GREATEST_ERR_OUT_OF_MEMORY on OOM,
 * or GREATEST_ERR_FAILURE on unexpected corruption.
 */
NO_DISCARD static greatest_err_t
run_dynamic_string_pipeline(const char *label) {
  char *doc = NULL;
  char *extra = NULL;
  void *arr = NULL;
  void *grown = NULL;
  char long_chunk[180];
  int rc = 0;
  c89stringutils_error_t arc = C89STRINGUTILS_SUCCESS;
  greatest_err_t ret = GREATEST_ERR_SUCCESS;

  memset(long_chunk, 'Z', sizeof(long_chunk) - 1U);
  long_chunk[sizeof(long_chunk) - 1U] = '\0';

  /* Step 1: initial short asprintf (< INIT_SZ = 128) */
  rc = c89stringutils_asprintf(&doc, "[%s]", label != NULL ? label : "oom");
  if (rc != 0 || doc == NULL) {
    ret = GREATEST_ERR_OUT_OF_MEMORY;
    goto cleanup;
  }

  /* Step 2: jasprintf with >128B payload (triggers vasprintf INIT_SZ + realloc
   * plus jasprintf realloc of doc) */
  rc = c89stringutils_jasprintf(&doc, ":body=%s", long_chunk);
  if (rc != 0) {
    if (strncmp(doc, "[", 1U) != 0) {
      ret = GREATEST_ERR_FAILURE;
      goto cleanup;
    }
    ret = GREATEST_ERR_OUT_OF_MEMORY;
    goto cleanup;
  }

  /* Step 3: second jasprintf append onto existing heap string */
  rc = c89stringutils_jasprintf(&doc, ":end=%d", 42);
  if (rc != 0) {
    ret = GREATEST_ERR_OUT_OF_MEMORY;
    goto cleanup;
  }

  /* Step 4: standalone >128B asprintf */
  rc = c89stringutils_asprintf(&extra, "copy=%s", doc);
  if (rc != 0 || extra == NULL) {
    ret = GREATEST_ERR_OUT_OF_MEMORY;
    goto cleanup;
  }

  /* Step 5: checked calloc + realloc */
  arc = c89stringutils_calloc(4U, sizeof(int), &arr);
  if (arc != C89STRINGUTILS_SUCCESS) {
    ret = (arc == C89STRINGUTILS_ENOMEM) ? GREATEST_ERR_OUT_OF_MEMORY
                                         : GREATEST_ERR_FAILURE;
    goto cleanup;
  }
  arc = c89stringutils_realloc(arr, 16U * sizeof(int), &grown);
  if (arc != C89STRINGUTILS_SUCCESS) {
    ret = (arc == C89STRINGUTILS_ENOMEM) ? GREATEST_ERR_OUT_OF_MEMORY
                                         : GREATEST_ERR_FAILURE;
    goto cleanup;
  }
  arr = grown;

cleanup:
  c89stringutils_free(arr);
  c89stringutils_free(extra);
  c89stringutils_free(doc);
  return ret;
}

/**
 * @brief Pattern A OOM sweep target binding greatest_allocator_t via
 * c89stringutils_set_allocator.
 * @param udata Optional label string pointer.
 * @return GREATEST_ERR_SUCCESS or GREATEST_ERR_OUT_OF_MEMORY.
 */
NO_DISCARD static greatest_err_t sweep_pattern_a_vtable_target(void *udata) {
  greatest_allocator_t gal;
  const char *label = udata != NULL ? (const char *)udata : "vtable";
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  c89stringutils_error_t rst_rc = C89STRINGUTILS_SUCCESS;

  grc = install_vtable_oom_allocator(&gal);
  if (grc != GREATEST_ERR_SUCCESS) {
    return grc;
  }
  grc = run_dynamic_string_pipeline(label);
  rst_rc = c89stringutils_set_allocator(NULL);
  if (rst_rc != C89STRINGUTILS_SUCCESS) {
    return GREATEST_ERR_FAILURE;
  }
  return grc;
}

/**
 * @brief Pattern B OOM sweep target bridging CRT malloc/calloc/realloc/free
 * macros to TRACK_ALLOC..TRACK_FREE.
 * @param udata Optional label string pointer.
 * @return GREATEST_ERR_SUCCESS or GREATEST_ERR_OUT_OF_MEMORY.
 */
NO_DISCARD static greatest_err_t sweep_pattern_b_crt_target(void *udata) {
  const char *label = udata != NULL ? (const char *)udata : "crt_bridge";
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  c89stringutils_error_t rst_rc = C89STRINGUTILS_SUCCESS;

  rst_rc = c89stringutils_set_allocator(NULL);
  if (rst_rc != C89STRINGUTILS_SUCCESS) {
    return GREATEST_ERR_FAILURE;
  }
  g_mock_use_greatest_oom = 1;
  grc = run_dynamic_string_pipeline(label);
  g_mock_use_greatest_oom = 0;
  return grc;
}

/**
 * @brief Verify every branch of c89stringutils_error_string,
 * c89stringutils_set_allocator, c89stringutils_get_allocator, and default CRT
 * allocator callbacks.
 * @return Test result.
 */
TEST test_allocator_validation_and_error_strings(void) {
  c89stringutils_allocator_t def_al;
  c89stringutils_allocator_t bad_al;
  greatest_allocator_t gal;
  const char *err_name = NULL;
  void *raw = NULL;
  void *raw2 = NULL;
  int dummy_ctx = 7;

  /* 1. c89stringutils_error_string validation + every enum value + default */
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL,
                 c89stringutils_error_string(C89STRINGUTILS_SUCCESS, NULL),
                 test_c89su_err_str);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_SUCCESS, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_SUCCESS", err_name);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_ENOENT, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_ENOENT", err_name);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_EIO, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_EIO", err_name);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_ENOMEM, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_ENOMEM", err_name);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_EINVAL, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_EINVAL", err_name);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_ERANGE, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_ERANGE", err_name);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_ENOSYS, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_ENOSYS", err_name);

  ASSERT_ENUM_EQ(
      C89STRINGUTILS_SUCCESS,
      c89stringutils_error_string(C89STRINGUTILS_STRUNCATE, &err_name),
      test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_STRUNCATE", err_name);

  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_error_string(C89STRINGUTILS_ENOTSUP, &err_name),
                 test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_ENOTSUP", err_name);

  ASSERT_ENUM_EQ(
      C89STRINGUTILS_SUCCESS,
      c89stringutils_error_string((c89stringutils_error_t)999, &err_name),
      test_c89su_err_str);
  EXPECT_STR_EQ("C89STRINGUTILS_UNKNOWN_ERROR", err_name);

  /* 2. c89stringutils_get_allocator & c89stringutils_set_allocator checks */
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_get_allocator(NULL),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_set_allocator(NULL),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_get_allocator(&def_al),
                 test_c89su_err_str);

  memset(&bad_al, 0, sizeof(bad_al));
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_set_allocator(&bad_al),
                 test_c89su_err_str);
  bad_al.alloc_fn = def_al.alloc_fn;
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_set_allocator(&bad_al),
                 test_c89su_err_str);
  bad_al.calloc_fn = def_al.calloc_fn;
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_set_allocator(&bad_al),
                 test_c89su_err_str);
  bad_al.realloc_fn = def_al.realloc_fn;
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_set_allocator(&bad_al),
                 test_c89su_err_str);

  /* 3. Top-level wrapper NULL / overflow validation + default_*_cb branches */
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_alloc(8U, NULL),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_calloc(2U, 4U, NULL),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_ERANGE,
                 c89stringutils_calloc(2U, (~(size_t)0U), &raw),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, c89stringutils_realloc(NULL, 8U, NULL),
                 test_c89su_err_str);

  /* Exercise zero-size & non-zero default_*_cb branches and error paths */
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, def_al.alloc_fn(4U, NULL, NULL),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, def_al.alloc_fn(4U, &dummy_ctx, &raw),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_alloc(0U, &raw),
                 test_c89su_err_str);
  ASSERT_NOT_NULL(raw);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_dealloc(raw),
                 test_c89su_err_str);
  raw = NULL;

  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, def_al.calloc_fn(2U, 4U, NULL, NULL),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL,
                 def_al.calloc_fn(2U, 4U, &dummy_ctx, &raw),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_ERANGE,
                 def_al.calloc_fn(2U, (~(size_t)0U), NULL, &raw),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_calloc(0U, 4U, &raw),
                 test_c89su_err_str);
  ASSERT_NOT_NULL(raw);
  c89stringutils_free(raw);
  raw = NULL;
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_calloc(4U, 8U, &raw),
                 test_c89su_err_str);
  ASSERT_NOT_NULL(raw);
  c89stringutils_free(raw);
  raw = NULL;

  g_mock_calloc_fail = 1;
  ASSERT_ENUM_EQ(C89STRINGUTILS_ENOMEM, c89stringutils_calloc(2U, 4U, &raw),
                 test_c89su_err_str);
  g_mock_calloc_fail = 0;
  ASSERT_NULL(raw);

  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, def_al.realloc_fn(NULL, 4U, NULL, NULL),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL,
                 def_al.realloc_fn(NULL, 4U, &dummy_ctx, &raw),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_realloc(NULL, 0U, &raw),
                 test_c89su_err_str);
  ASSERT_NOT_NULL(raw);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS,
                 c89stringutils_realloc(raw, 16U, &raw2), test_c89su_err_str);
  ASSERT_NOT_NULL(raw2);
  c89stringutils_free(raw2);
  raw = NULL;
  raw2 = NULL;

  g_mock_realloc_fail = 1;
  ASSERT_ENUM_EQ(C89STRINGUTILS_ENOMEM, c89stringutils_realloc(NULL, 8U, &raw),
                 test_c89su_err_str);
  g_mock_realloc_fail = 0;
  ASSERT_NULL(raw);

  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, def_al.free_fn(NULL, &dummy_ctx),
                 test_c89su_err_str);

  /* Exercise bridge NULL udata guards & overflow mapping */
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, vtable_bridge_alloc(4U, NULL, &raw),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL,
                 vtable_bridge_calloc(1U, 4U, NULL, &raw), test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL,
                 vtable_bridge_realloc(NULL, 4U, NULL, &raw),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_EINVAL, vtable_bridge_free(NULL, NULL),
                 test_c89su_err_str);

  TRY(install_vtable_oom_allocator(&gal));
  DEFER(defer_reset_c89su_allocator, NULL);
  ASSERT_ENUM_EQ(C89STRINGUTILS_ERANGE,
                 vtable_bridge_calloc(2U, (~(size_t)0U), &gal, &raw),
                 test_c89su_err_str);

  PASS();
}

/**
 * @brief Exhaustive OOM fault sweeps (sticky & single-shot across Pattern A and
 * Pattern B), heap budgets, single-alloc ceilings, periodic OOM, zero-alloc
 * verification, DEFER_FREE, and double/untracked free detection.
 * @return Test result.
 */
TEST test_greatest_oom_sweeps_and_budgets(void) {
  static char tag_a[] = "sweep_vtable";
  static char tag_b[] = "sweep_crt";
  greatest_allocator_t gal;
  char *s = NULL;
  void *blk1 = NULL;
  void *blk2 = NULL;
  void *defer_heap_buf = NULL;
  char stack_buf[32];
  int stack_sentinel = 99;
  int scanned = 0;
  unsigned long stat_allocs = 0UL;
  unsigned long stat_frees = 0UL;
  size_t stat_live = 0U;
  size_t stat_peak = 0U;

  DEFER(defer_reset_c89su_allocator, NULL);
  defer_heap_buf = malloc(24U);
  ASSERT_NOT_NULL(defer_heap_buf);
  DEFER_FREE(defer_heap_buf);

  /* 1. Sticky & single-shot OOM sweeps using Pattern A (vtable injection) */
  ASSERT_OOM_SWEEP(sweep_pattern_a_vtable_target, tag_a, 1);
  ASSERT_OOM_SWEEP(sweep_pattern_a_vtable_target, tag_a, 0);

  /* 2. Sticky & single-shot OOM sweeps using Pattern B (CRT macro bridge) */
  ASSERT_OOM_SWEEP(sweep_pattern_b_crt_target, tag_b, 1);
  ASSERT_OOM_SWEEP(sweep_pattern_b_crt_target, tag_b, 0);

  /* 3. Untracked pointer passed to c89stringutils_free triggers error log path
   * and records GREATEST_ERR_DOUBLE_FREE in greatest_oom_check_leaks() */
  OOM_RESET();
  TRY(install_vtable_oom_allocator(&gal));
  c89stringutils_free(&stack_sentinel);
  ASSERT_EQ_INT((int)GREATEST_ERR_DOUBLE_FREE, (int)greatest_oom_check_leaks());
  OOM_RESET();

  /* 4. ASSERT_ZERO_ALLOCS on stack-only formatting, Safe CRT, & search APIs */
  ASSERT_ZERO_ALLOCS({
    errno_t cpy_rc =
        c89stringutils_strcpy_s(stack_buf, sizeof(stack_buf), "Hi");
    int sn_rc = 0;
    int sc_rc = 0;
    ASSERT_EQ_INT(0, (int)cpy_rc);
    cpy_rc = c89stringutils_strcat_s(stack_buf, sizeof(stack_buf), " C89");
    ASSERT_EQ_INT(0, (int)cpy_rc);
    sn_rc = c89stringutils_snprintf(stack_buf, sizeof(stack_buf), "n=%d", 77);
    ASSERT_EQ_INT(4, sn_rc);
    sc_rc = c89stringutils_sscanf_s("77", "%d", &scanned);
    ASSERT_EQ_INT(1, sc_rc);
    ASSERT_NOT_NULL(c89stringutils_strnstr("alpha beta", "beta", 10U));
    ASSERT_NOT_NULL(c89stringutils_strcasestr("Alpha Beta", "BETA"));
    ASSERT_EQ_INT(0, c89stringutils_strcasecmp("AbC", "aBc"));
    ASSERT_EQ_INT(0, c89stringutils_strncasecmp("AbCdEf", "aBcXyZ", 3U));
  });
  ASSERT_EQ_INT(77, scanned);

  /* 5. ASSERT_MAX_ALLOCS, ASSERT_MAX_PEAK_BYTES, and DEFER cleanup */
  DEFER(defer_free_str_slot, &s_defer_str_slot);
  ASSERT_MAX_ALLOCS(1UL, {
    int arc = c89stringutils_asprintf(&s_defer_str_slot, "defer_%d", 123);
    ASSERT_EQ_INT(0, arc);
  });
  ASSERT_STR_EQ("defer_123", s_defer_str_slot);
  ASSERT_MAX_PEAK_BYTES(512U, {
    c89stringutils_free(s_defer_str_slot);
    s_defer_str_slot = NULL;
  });
  TRY(greatest_oom_get_stats(&stat_allocs, &stat_frees, &stat_live,
                             &stat_peak));
  ASSERT_EQ_SIZE(0U, stat_live);
  ASSERT_GT(stat_peak, 0U);
  ASSERT_NO_LEAKS();

  /* 6. Single-allocation cap (OOM_SET_MAX_SINGLE) */
  OOM_RESET();
  OOM_SET_MAX_SINGLE(160U);
  {
    char large_str[200];
    memset(large_str, 'X', sizeof(large_str) - 1U);
    large_str[sizeof(large_str) - 1U] = '\0';
    /* Initial 128B alloc succeeds, >160B realloc is rejected cleanly */
    ASSERT_EQ_INT(-1, c89stringutils_asprintf(&s, "%s", large_str));
    ASSERT_NULL(s);
  }
  ASSERT_NO_LEAKS();

  /* 7. Total live heap budget ceiling (OOM_SET_BUDGET) */
  OOM_RESET();
  OOM_SET_BUDGET(48U);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_alloc(32U, &blk1),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_ENOMEM, c89stringutils_alloc(32U, &blk2),
                 test_c89su_err_str);
  ASSERT_NULL(blk2);
  c89stringutils_free(blk1);
  blk1 = NULL;
  ASSERT_NO_LEAKS();

  /* 8. Periodic fault injection (OOM_FAIL_EVERY) & OOM_FAIL_AFTER */
  OOM_RESET();
  OOM_FAIL_EVERY(2UL);
  ASSERT_ENUM_EQ(C89STRINGUTILS_SUCCESS, c89stringutils_alloc(16U, &blk1),
                 test_c89su_err_str);
  ASSERT_ENUM_EQ(C89STRINGUTILS_ENOMEM, c89stringutils_alloc(16U, &blk2),
                 test_c89su_err_str);
  c89stringutils_free(blk1);
  blk1 = NULL;
  ASSERT_NO_LEAKS();

  OOM_RESET();
  OOM_FAIL_AFTER(1UL, 0);
  ASSERT_EQ_INT(-1, c89stringutils_asprintf(&s, "fail_step_1"));
  ASSERT_NULL(s);
  ASSERT_EQ_INT(0, c89stringutils_asprintf(&s, "succeed_step_2"));
  ASSERT_STR_EQ("succeed_step_2", s);
  c89stringutils_free(s);
  s = NULL;
  ASSERT_NO_LEAKS();

  PASS();
}

/**
 * @brief Constraint handler callback recording event tags into greatest_spy_t.
 * @param msg Constraint violation message.
 * @param ptr Optional context pointer.
 * @param error Error code associated with violation.
 */
static void spy_constraint_handler(const char *msg, void *ptr, errno_t error) {
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  if (s_active_constraint_spy == NULL) {
    return;
  }
  if (msg != NULL && (strstr)(msg, "sscanf_s") != NULL) {
    grc = greatest_spy_record(s_active_constraint_spy, "sscanf_violation");
  } else if (msg != NULL && (strstr)(msg, "fopen_s") != NULL) {
    grc = greatest_spy_record(s_active_constraint_spy, "fopen_violation");
  } else if (ptr != NULL || error != 0) {
    grc = greatest_spy_record(s_active_constraint_spy, "other_violation");
  }
  if (grc != GREATEST_ERR_SUCCESS) {
    s_active_constraint_spy = NULL;
  }
}

/**
 * @brief Exercise 1-line SPY_*, MOCK_STREAM_*, VCLOCK_*, ASSERT_TEXT_EQ,
 * ASSERT_STR_SPAN_EQ, and ASSERT_SPAN_CASE_EQ macros.
 * @return Test result.
 */
TEST test_spies_mock_streams_and_text_diffs(void) {
  static const char wire_payload[] =
      "HDR: C89StringUtils\nLINE-1: alpha=10\nLINE-2: beta=20\n";
  greatest_spy_t spy;
  greatest_mock_stream_t stream;
  greatest_vclock_t clk;
  unsigned char tx_buf[32];
  char chunk[8];
  char ts_buf[32];
  char *assembled = NULL;
  FILE *f_null = NULL;
  size_t got = 0U;
  unsigned long elapsed_ms = 0UL;
  int dummy_val = 0;
  int jrc = 0;
  int sn_rc = 0;
  errno_t frc = 0;
  c89stringutils_constraint_handler_t prev_h = NULL;
  greatest_err_t grc = GREATEST_ERR_SUCCESS;

  /* 1. Verify constraint-handler call sequence via SPY_INIT / SPY_RECORD */
  SPY_INIT(&spy);
  SPY_RECORD(&spy, "begin");
  s_active_constraint_spy = &spy;
  prev_h = c89stringutils_set_constraint_handler_s(spy_constraint_handler);
  ASSERT(prev_h != NULL);

  ASSERT_EQ_INT(-1, c89stringutils_sscanf_s(NULL, "%d", &dummy_val));
  frc = c89stringutils_fopen_s(NULL, "nofile.txt", "r");
  ASSERT_NEQ(0, (int)frc);
  c89stringutils_invoke_constraint_handler_s("custom", NULL, EINVAL);

  prev_h = c89stringutils_set_constraint_handler_s(prev_h);
  ASSERT(prev_h != NULL);
  s_active_constraint_spy = NULL;
  ASSERT_SPY_CSV(&spy,
                 "begin,sscanf_violation,fopen_violation,other_violation");

  /* 2. Reassemble 5-byte chunked mock stream via MOCK_STREAM_* + jasprintf */
  MOCK_STREAM_INIT(&stream, wire_payload, strlen(wire_payload), tx_buf,
                   sizeof(tx_buf));
  MOCK_STREAM_SET_CHUNKING(&stream, 5U, 5U);

  for (;;) {
    MOCK_STREAM_READ(&stream, chunk, sizeof(chunk) - 1U, &got);
    if (got == 0U) {
      break;
    }
    chunk[got] = '\0';
    jrc = c89stringutils_jasprintf(&assembled, "%s", chunk);
    ASSERT_EQ_INT(0, jrc);
  }
  ASSERT_NOT_NULL(assembled);
  ASSERT_TEXT_EQ(wire_payload, assembled);
  ASSERT_STR_SPAN_EQ("HDR: C89StringUtils", assembled, 19U);
  ASSERT_SPAN_CASE_EQ("c89stringutils", 14U, &assembled[5], 14U);
  c89stringutils_free(assembled);
  assembled = NULL;

  /* 3. Verify mid-stream fault injection via MOCK_STREAM_INJECT_FAULT */
  MOCK_STREAM_INIT(&stream, wire_payload, strlen(wire_payload), tx_buf,
                   sizeof(tx_buf));
  MOCK_STREAM_INJECT_FAULT(&stream, 2UL, GREATEST_ERR_IO);
  MOCK_STREAM_READ(&stream, chunk, 4U, &got);
  ASSERT_EQ_SIZE(4U, got);
  grc = greatest_mock_stream_read(&stream, chunk, 4U, &got);
  ASSERT_EQ_INT((int)GREATEST_ERR_IO, (int)grc);

  /* 4. Virtual monotonic clock formatting via VCLOCK_* + snprintf */
  VCLOCK_INIT(&clk, 0UL, 0UL);
  VCLOCK_ADVANCE_MS(&clk, 1500UL);
  VCLOCK_NOW_MS(&clk, &elapsed_ms);
  ASSERT_EQ_ULONG(1500UL, elapsed_ms);
  sn_rc = c89stringutils_snprintf(ts_buf, sizeof(ts_buf), "t=%lu", elapsed_ms);
  ASSERT_EQ_INT(6, sn_rc);
  ASSERT_STR_EQ("t=1500", ts_buf);

  ASSERT_NULL(f_null);
  PASS();
}

/**
 * @brief Reusable assertion helper called via CHECK_CALL for table rows.
 * @param row Table test case entry.
 * @return Test result.
 */
TEST check_search_table_row_helper(const c89su_table_row_t *row) {
  char *found_case = NULL;
  char copy_buf[64];
  errno_t cpy_rc = 0;

  ASSERT_NOT_NULL(row);
  ASSERT_NOT_NULL(row->haystack);
  ASSERT_NOT_NULL(row->needle);

  cpy_rc =
      c89stringutils_strncpy_s(copy_buf, sizeof(copy_buf), row->haystack, 63U);
  EXPECT_EQ_INT(0, (int)cpy_rc);
  EXPECT_STR_EQ(row->haystack, copy_buf);

  found_case = c89stringutils_strcasestr(copy_buf, row->needle);
  if (row->expected_offset < 0) {
    EXPECT_NULL(found_case);
  } else {
    ASSERT_NOT_NULL(found_case);
    EXPECT_EQ_INT(row->expected_offset, (int)(found_case - copy_buf));
  }
  PASS();
}

/**
 * @brief Parametric test callback invoked by RUN_TABLE.
 * @param row Pointer to c89su_table_row_t entry.
 * @return Test result.
 */
TEST parametric_search_row_case(const c89su_table_row_t *row) {
  ASSERT_NOT_NULL(row);
  SCOPED_TRACE_BEGIN(row->name);
  CHECK_CALL(check_search_table_row_helper(row));
  SCOPED_TRACE_END();
  PASS();
}

SUITE(greatest_oom_suite) {
  static const c89su_table_row_t search_rows[] = {
      {"prefix_match", "Portable C89 Utilities", "portable", 0},
      {"middle_case_match", "Portable C89 Utilities", "c89", 9},
      {"suffix_case_match", "Portable C89 Utilities", "UTILITIES", 13},
      {"absent_needle", "Portable C89 Utilities", "c99_only", -1}};

  SET_SETUP(oom_suite_setup_cb, NULL);
  SET_TEARDOWN(oom_suite_teardown_cb, NULL);

  RUN_TEST(test_allocator_validation_and_error_strings);
  RUN_TEST(test_greatest_oom_sweeps_and_budgets);
  RUN_TEST(test_spies_mock_streams_and_text_diffs);
  RUN_OOM_TEST(sweep_pattern_a_vtable_target, NULL, 1);
  RUN_OOM_TEST(sweep_pattern_b_crt_target, NULL, 1);
  RUN_TABLE(search_rows, sizeof(search_rows) / sizeof(search_rows[0]), name,
            parametric_search_row_case);
}

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* !TEST_GREATEST_OOM_H */
