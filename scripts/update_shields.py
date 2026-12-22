"""Compute documentation and test coverage percentages and update README.md badges."""

import os
import re
import shutil
import subprocess
import sys
import urllib.parse


def get_color(pct_str):
    """Map a percentage string (e.g. '100.00%') to a shields.io color."""
    try:
        pct = float(pct_str.rstrip("%"))
        if pct >= 90:
            return "brightgreen"
        if pct >= 80:
            return "green"
        if pct >= 70:
            return "yellowgreen"
        if pct >= 60:
            return "yellow"
        return "red"
    except Exception:
        return "brightgreen"


def detect_gcov_executable(build_dir):
    """Detect the gcov / llvm-cov executable matching the C compiler in build_dir."""
    if os.environ.get("GCOV"):
        return os.environ["GCOV"]

    cache_path = os.path.join(build_dir, "CMakeCache.txt")
    if os.path.isfile(cache_path):
        try:
            with open(cache_path, "r", encoding="utf-8", errors="ignore") as fh:
                cache_txt = fh.read()
            cc_m = re.search(
                r"^CMAKE_C_COMPILER:(?:FILEPATH|STRING)=(.+)$",
                cache_txt,
                re.MULTILINE,
            )
            id_m = re.search(
                r"^CMAKE_C_COMPILER_ID:INTERNAL=(.+)$",
                cache_txt,
                re.MULTILINE,
            )
            cc_path = cc_m.group(1).strip() if cc_m else ""
            cc_id = id_m.group(1).strip() if id_m else ""
            cc_base = os.path.basename(cc_path)
            cc_dir = os.path.dirname(cc_path)

            if "Clang" in cc_id or "clang" in cc_base:
                if cc_id == "AppleClang" and shutil.which("xcrun"):
                    return "xcrun llvm-cov gcov"
                ver_m = re.search(r"clang(-\d+)?$", cc_base)
                suffix = ver_m.group(1) if (ver_m and ver_m.group(1)) else ""
                llvm_cov = f"llvm-cov{suffix}"
                if cc_dir:
                    cand = os.path.join(cc_dir, llvm_cov)
                    if os.path.isfile(cand) and os.access(cand, os.X_OK):
                        return f"{cand} gcov"
                found = shutil.which(llvm_cov)
                if found:
                    return f"{found} gcov"

            ver_m = re.search(r"gcc(-\d+)$", cc_base)
            if ver_m:
                gcov_name = f"gcov{ver_m.group(1)}"
                if cc_dir:
                    cand = os.path.join(cc_dir, gcov_name)
                    if os.path.isfile(cand) and os.access(cand, os.X_OK):
                        return cand
                found = shutil.which(gcov_name)
                if found:
                    return found
        except Exception:
            pass

    return None


def get_test_coverage():
    """Run gcovr across available coverage build directories or return None if unavailable."""
    if os.name == "nt":
        return None

    candidate_dirs = ["build_gcc", "cmake-build-debug", "build"]
    build_dir = None

    for d in candidate_dirs:
        if os.path.isdir(d):
            has_cov = False
            for _, _, files in os.walk(d):
                if any(f.endswith(".gcda") or f.endswith(".gcno") for f in files):
                    has_cov = True
                    break
            if has_cov:
                build_dir = d
                break

    if not build_dir or not os.path.isdir(build_dir):
        return None

    has_gcda = False
    for _, _, files in os.walk(build_dir):
        if any(f.endswith(".gcda") for f in files):
            has_gcda = True
            break
    if not has_gcda:
        try:
            subprocess.check_call(
                [
                    "ctest",
                    "--test-dir",
                    build_dir,
                    "-C",
                    "Debug",
                    "--output-on-failure",
                ]
            )
        except Exception as e:
            print(f"ctest run failed: {e}", file=sys.stderr)

    ctest_custom = os.path.join(build_dir, "CTestCustom.cmake")
    with open(ctest_custom, "w", encoding="utf-8") as f:
        f.write(
            'set(CTEST_CUSTOM_COVERAGE_EXCLUDE ".*tests/.*" ".*test_.*" ".*CMakeFiles.*" ".*greatest.*" ".*stb_sprintf\\\\.h" ".*_amalgamation\\\\.h")\n'
        )

    detected = detect_gcov_executable(build_dir)
    gcov_bins = []
    if detected:
        gcov_bins.append(detected)
    for fallback in ("gcov-16", "gcov-15", "gcov-14", "gcov"):
        if fallback not in gcov_bins:
            gcov_bins.append(fallback)

    for gcov_bin in gcov_bins:
        try:
            cmd = ["gcovr", "-r", ".", "--print-summary"]
            if os.path.exists("gcovr.cfg"):
                cmd.extend(["--config", "gcovr.cfg"])
            else:
                cmd.extend(
                    [
                        "-e",
                        ".*tests.*",
                        "-e",
                        ".*CMakeFiles.*",
                        "-e",
                        ".*greatest.*",
                        "-e",
                        ".*stb_sprintf\\.h",
                        "-e",
                        ".*_amalgamation\\.h",
                    ]
                )
            cmd.extend(
                [
                    "--gcov-executable",
                    gcov_bin,
                    "--gcov-ignore-parse-errors=all",
                    build_dir,
                ]
            )
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                line_m = re.search(
                    r"lines:\s+([0-9.]+)%\s+\(\d+\s+out\s+of\s+(\d+)\)",
                    res.stdout,
                )
                if line_m and int(line_m.group(2)) > 0:
                    pct = float(line_m.group(1))
                    branch_m = re.search(r"branches:\s+([0-9.]+)%", res.stdout)
                    if branch_m:
                        pct = min(pct, float(branch_m.group(1)))
                    return f"{pct:.2f}%"
        except Exception:
            continue

    return None


def get_doc_coverage():
    """Calculate Doxygen block coverage across all public exported symbols."""
    headers = [
        "c89stringutils/c89stringutils_string_extras.h",
        "c89stringutils/c89stringutils_safecrt.h",
        "c89stringutils/c89stringutils_log.h",
    ]
    total = 0
    documented = 0
    for h in headers:
        with open(h, "r", encoding="utf-8") as f:
            content = f.read()
        parts = re.split(r"(?:extern\s+)?C89STRINGUTILS_EXPORT\b", content)
        file_total = len(parts) - 1
        total += file_total
        for i in range(file_total):
            text_before = parts[i]
            last_comment_end = text_before.rfind("*/")
            if last_comment_end != -1:
                last_comment_start = text_before.rfind("/**", 0, last_comment_end)
                if last_comment_start != -1:
                    documented += 1
    if total == 0:
        return "100.00%"
    return f"{(documented / total) * 100:.2f}%"


def update_readme():
    """Refresh documentation and test coverage badges in README.md."""
    test_cov = get_test_coverage()
    doc_cov = get_doc_coverage()

    doc_color = get_color(doc_cov)
    doc_cov_enc = urllib.parse.quote(doc_cov)
    doc_shield = f"![Doc Coverage](https://img.shields.io/badge/doc__coverage-{doc_cov_enc}-{doc_color})"

    with open("README.md", "r", encoding="utf-8") as f:
        readme = f.read()

    existing_test_m = re.search(
        r"\[?!\[(?:Test|test)[ _]?Coverage\]\(https://img\.shields\.io/badge/test__coverage-[^)]+\)\]?(?:\([^)]+\))?",
        readme,
    )

    if test_cov is not None:
        test_color = get_color(test_cov)
        test_cov_enc = urllib.parse.quote(test_cov)
        test_shield = f"![Test Coverage](https://img.shields.io/badge/test__coverage-{test_cov_enc}-{test_color})"
    elif existing_test_m:
        test_shield = existing_test_m.group(0)
    else:
        test_shield = None

    readme = re.sub(
        r"\[?!\[(?:Test|test)[ _]?Coverage\]\(https://img\.shields\.io/badge/test__coverage-[^)]+\)\]?(?:\([^)]+\))?\n?",
        "",
        readme,
    )
    readme = re.sub(
        r"\[?!\[(?:Doc|doc)[ _]?Coverage\]\(https://img\.shields\.io/badge/doc__coverage-[^)]+\)\]?(?:\([^)]+\))?\n?",
        "",
        readme,
    )

    license_shield = (
        r"(\[!\[License\]\(https://img\.shields\.io/badge/license-[^)]+\)\]\([^)]+\))"
    )

    new_shields = "\\1\n" + doc_shield
    if test_shield:
        new_shields += "\n" + test_shield

    new_readme = re.sub(license_shield, new_shields, readme, count=1)

    with open("README.md", "w", encoding="utf-8") as f:
        f.write(new_readme)


if __name__ == "__main__":
    update_readme()
