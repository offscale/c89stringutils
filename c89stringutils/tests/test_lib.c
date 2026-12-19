/**
 * @file test_lib.c
 * @brief Integration test verifying linkage, cross-CRT heap safety, and
 * pluggable greatest.h OOM vtable sweeps against the built c89stringutils
 * static or shared library target.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
/* clang-format off */
#include <greatest.h>
#include <c89stringutils_string_extras.h>
#include <c89stringutils_safecrt.h>
#include <c89stringutils_log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_MSC_VER)
#include <crtdbg.h>
#endif
/* clang-format on */

GREATEST_MAIN_DEFS();

#if defined(_MSC_VER) && defined(_DEBUG) && defined(_DLL) &&                   \
    (defined(_WIN32) || defined(_WIN64))
extern __declspec(dllimport) void *__stdcall GetModuleHandleA(const char *);
extern
    __declspec(dllimport) void *__stdcall GetProcAddress(void *, const char *);
static int test_lib_on_wine(void) {
  return GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") !=
         NULL;
}
#endif

/**
 * @brief Map greatest_err_t from greatest_allocator_t to
 * c89stringutils_error_t.
 * @param grc greatest allocator error enum.
 * @return Corresponding c89stringutils_error_t value.
 */
static c89stringutils_error_t lib_map_alloc_err(greatest_err_t grc) {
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

C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
lib_vtable_alloc(size_t size, void *udata, void **out_ptr) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  return gal != NULL
             ? lib_map_alloc_err(gal->alloc_fn(size, gal->udata, out_ptr))
             : C89STRINGUTILS_EINVAL;
}

C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
lib_vtable_calloc(size_t count, size_t size, void *udata, void **out_ptr) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  return gal != NULL ? lib_map_alloc_err(
                           gal->calloc_fn(count, size, gal->udata, out_ptr))
                     : C89STRINGUTILS_EINVAL;
}

C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
lib_vtable_realloc(void *ptr, size_t new_size, void *udata, void **out_ptr) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  return gal != NULL ? lib_map_alloc_err(
                           gal->realloc_fn(ptr, new_size, gal->udata, out_ptr))
                     : C89STRINGUTILS_EINVAL;
}

C89STRINGUTILS_NO_DISCARD static c89stringutils_error_t
lib_vtable_free(void *ptr, void *udata) {
  const greatest_allocator_t *gal = (const greatest_allocator_t *)udata;
  return gal != NULL ? lib_map_alloc_err(gal->free_fn(ptr, gal->udata))
                     : C89STRINGUTILS_EINVAL;
}

/**
 * @brief Pattern A OOM sweep target running against the linked library binary.
 * @param udata Optional unused closure pointer.
 * @return GREATEST_ERR_SUCCESS or GREATEST_ERR_OUT_OF_MEMORY.
 */
NO_DISCARD static greatest_err_t lib_oom_sweep_target(void *udata) {
  greatest_allocator_t gal;
  c89stringutils_allocator_t su_al;
  char *dyn = NULL;
  char big[160];
  int rc = 0;
  c89stringutils_error_t su_rc = C89STRINGUTILS_SUCCESS;
  greatest_err_t grc = GREATEST_ERR_SUCCESS;
  greatest_err_t ret = GREATEST_ERR_SUCCESS;

  if (udata != NULL) {
    return GREATEST_ERR_FAILURE;
  }
  grc = greatest_oom_get_allocator(&gal);
  if (grc != GREATEST_ERR_SUCCESS) {
    return grc;
  }
  su_al.alloc_fn = lib_vtable_alloc;
  su_al.calloc_fn = lib_vtable_calloc;
  su_al.realloc_fn = lib_vtable_realloc;
  su_al.free_fn = lib_vtable_free;
  su_al.udata = &gal;
  su_rc = c89stringutils_set_allocator(&su_al);
  if (su_rc != C89STRINGUTILS_SUCCESS) {
    return GREATEST_ERR_FAILURE;
  }

  memset(big, 'L', sizeof(big) - 1U);
  big[sizeof(big) - 1U] = '\0';

  rc = c89stringutils_asprintf(&dyn, "lib=%d", 42);
  if (rc != 0 || dyn == NULL) {
    ret = GREATEST_ERR_OUT_OF_MEMORY;
    goto cleanup;
  }
  rc = c89stringutils_jasprintf(&dyn, ":%s", big);
  if (rc != 0) {
    ret = GREATEST_ERR_OUT_OF_MEMORY;
    goto cleanup;
  }

cleanup:
  c89stringutils_free(dyn);
  su_rc = c89stringutils_set_allocator(NULL);
  if (su_rc != C89STRINGUTILS_SUCCESS) {
    return GREATEST_ERR_FAILURE;
  }
  return ret;
}

TEST test_linked_library_api_and_oom_sweep(void) {
  char *dyn = NULL;
  const char *err_str = NULL;
  char buf[32];
  errno_t err_rc = 0;
  int rc = 0;
  int scanned = 0;
  c89stringutils_error_t su_rc = C89STRINGUTILS_SUCCESS;

  /* 1. Default library CRT heap allocation & cross-DLL safe deallocation */
  rc = c89stringutils_asprintf(&dyn, "val=%d", 42);
  ASSERT_EQ_INT(0, rc);
  ASSERT_NOT_NULL(dyn);
  ASSERT_STR_EQ("val=42", dyn);

  rc = c89stringutils_jasprintf(&dyn, ",%s", "ok");
  ASSERT_EQ_INT(0, rc);
  ASSERT_STR_EQ("val=42,ok", dyn);
  c89stringutils_free(dyn);
  dyn = NULL;
  c89stringutils_free(NULL);

  /* 2. Formatting, Safe CRT copy, scanf, error string, and strerrorlen */
  rc = c89stringutils_snprintf(buf, sizeof(buf), "sn=%d", 7);
  ASSERT_EQ_INT(4, rc);
  ASSERT_STR_EQ("sn=7", buf);

  err_rc = c89stringutils_strcpy_s(buf, sizeof(buf), "copied");
  ASSERT_EQ_INT((int)C89STRINGUTILS_SUCCESS, (int)err_rc);
  ASSERT_STR_EQ("copied", buf);

  rc = c89stringutils_sscanf_s("99", "%d", &scanned);
  ASSERT_EQ_INT(1, rc);
  ASSERT_EQ_INT(99, scanned);

  ASSERT_GT(c89stringutils_strerrorlen_s(400), 0U);

  su_rc = c89stringutils_error_string(C89STRINGUTILS_SUCCESS, &err_str);
  ASSERT_EQ_INT((int)C89STRINGUTILS_SUCCESS, (int)su_rc);
  ASSERT_STR_EQ("C89STRINGUTILS_SUCCESS", err_str);

  /* 3. Sticky & single-shot OOM sweeps against the compiled library target */
  ASSERT_OOM_SWEEP(lib_oom_sweep_target, NULL, 1);
  ASSERT_OOM_SWEEP(lib_oom_sweep_target, NULL, 0);

  PASS();
}

SUITE(lib_linkage_suite) { RUN_TEST(test_linked_library_api_and_oom_sweep); }

static int run_lib_suites(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(lib_linkage_suite);
  GREATEST_MAIN_END();
}

int main(int argc, char **argv) {
  int exit_code = 0;
#if defined(_MSC_VER) && defined(_DEBUG)
  int crt_modes_set = 0;
  int old_assert_mode = -1;
  int old_error_mode = -1;
  int restored_mode = 0;
  _HFILE old_assert_file = _CRTDBG_HFILE_ERROR;
  _HFILE old_error_file = _CRTDBG_HFILE_ERROR;
  _HFILE restored_file = _CRTDBG_HFILE_ERROR;
#endif

#if defined(_MSC_VER) && defined(_DEBUG)
#if defined(_DLL) && (defined(_WIN32) || defined(_WIN64))
  if (!test_lib_on_wine())
#endif
  {
    old_assert_mode = _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    old_assert_file = _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    old_error_mode = _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    old_error_file = _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
    crt_modes_set = 1;
  }
#endif

  exit_code = run_lib_suites(argc, argv);

#if defined(_MSC_VER) && defined(_DEBUG)
  if (crt_modes_set) {
    if (old_error_file != _CRTDBG_HFILE_ERROR) {
      restored_file = _CrtSetReportFile(_CRT_ERROR, old_error_file);
    }
    if (old_error_mode != -1) {
      restored_mode = _CrtSetReportMode(_CRT_ERROR, old_error_mode);
    }
    if (old_assert_file != _CRTDBG_HFILE_ERROR) {
      restored_file = _CrtSetReportFile(_CRT_ASSERT, old_assert_file);
    }
    if (old_assert_mode != -1) {
      restored_mode = _CrtSetReportMode(_CRT_ASSERT, old_assert_mode);
    }
    if (restored_mode == -2 && restored_file == _CRTDBG_HFILE_ERROR) {
      exit_code = 1;
    }
  }
#endif
  return exit_code;
}
