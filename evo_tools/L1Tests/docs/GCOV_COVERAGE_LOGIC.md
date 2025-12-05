# L1 GCOV Coverage Logic Documentation

## Overview

This document explains the correct implementation of GCOV coverage collection and reporting for L1 unit tests in the evo_middleware repository.

## Coverage Generation Flow

### 1. Build Phase (L1.yml workflow)
```bash
cmake .. -DCOMPONENT=<component>
cmake --build .
```
- Components are built with GCOV flags enabled (`-fprofile-arcs -ftest-coverage`)
- Configured in `evo_tools/L1Tests/CMakeLists.txt` lines 33-35

### 2. Test Execution Phase
```bash
./tests/${component}/Evo_${component}_Test
```
- Running tests generates `.gcda` files (coverage data)
- `.gcno` files (instrumentation data) are created during build

### 3. Coverage Collection (`gcov_collect_and_report.sh`)

#### Step 1: Collect .gcda/.gcno files
```bash
find "$BUILD_ROOT" -type f -path "*/$comp/*" \( -name "*.gcda" -o -name "*.gcno" \)
```
- Finds all coverage files for each component
- Copies to consolidated directory maintaining structure

#### Step 2: Generate HTML reports with proper filtering

**Using lcov/genhtml:**
```bash
lcov --capture --directory "$SRC_ROOT" --output-file "${comp}_all.info"
lcov --extract "${comp}_all.info" "*/$comp/*" --output-file "${comp}_filtered.info"
lcov --remove "${comp}_filtered.info" "*/tests/*" "*/mocks/*" "*Test.cpp" "*_test.cpp" --output-file "${comp}.info"
genhtml --prefix "$BUILD_ROOT" "${comp}.info" --output-directory "$HTML_OUT"
```

**Using gcovr:**
```bash
gcovr -r "$BUILD_ROOT" \
    --html --html-details -o "$HTML_OUT/index.html" \
    --filter ".*$comp.*" \
    --exclude ".*/tests/.*" \
    --exclude ".*/mocks/.*" \
    --exclude ".*Test\.cpp" \
    --exclude ".*_test\.cpp"
```

**Key Points:**
- Test files and mocks are excluded at the data processing stage
- This ensures accurate coverage statistics in the generated HTML
- No post-processing adjustments needed

#### Step 3: Clean up HTML (optional)
```bash
sed -i "/CMakeFiles\/Evo_${comp}_Test\.dir\/.*\.cpp/d" "$HTML_OUT/index.html"
```
- Removes CMakeFiles entries (test executable coverage)
- Test source files already excluded in previous step

### 4. Data Extraction (`Consolidated_Script_Final.sh`)

#### Correct Implementation (Current)
```bash
idx="$comp_dir/index.html"
lines=$(awk '
    BEGIN { IGNORECASE=1; found=0 }
    /<td[^>]*class="headerItem"[^>]*>Lines:<\/td>/ { found=1; next }
    found && /<td[^>]*class="headerCovTableEntry">[0-9]+<\/td>/ {
        match($0, /<td[^>]*class="headerCovTableEntry">([0-9]+)<\/td>/, arr)
        print arr[1]
        found=0
        exit
    }
' "$idx")
```

**Why this works:**
- Reads ONLY the top-level `index.html` for each component
- The top-level index.html contains the total lines for the entire component
- Avoids double-counting from subdirectory index.html files

#### Previous Implementation (Incorrect)
```bash
find "$comp_dir" -type f -name index.html | while read -r idx; do
    # ... extract lines from each index.html ...
    total_lines=$((total_lines + lines))
done
```

**Why this was wrong:**
- Found ALL index.html files (top-level + subdirectories)
- genhtml/gcovr create index.html for each directory level
- Parent directory stats include child directory stats
- Summing all index.html files caused massive over-counting

**Example of double-counting:**
```
AppEngine_coverage_html/
  index.html              (Lines: 1000 - TOTAL for whole component)
  code/
    AppEngine/
      index.html          (Lines: 1000 - same total, different view)
      src/
        index.html        (Lines: 500 - subset of parent)
```
If we sum all three: 1000 + 1000 + 500 = 2500 ❌ (Should be 1000 ✓)

## HTML Report Structure

### genhtml (from lcov)
```
<component>_coverage_html/
├── index.html                    # Top-level summary (use this!)
├── home/runner/work/.../code/<component>/
│   ├── index.html               # Directory summary (DO NOT sum)
│   └── src/
│       ├── index.html           # Subdirectory summary (DO NOT sum)
│       ├── file1.cpp.gcov.html  # Individual file
│       └── file2.cpp.gcov.html
└── coverage_summary.html         # Optional summary page
```

### gcovr with --html-details
```
<component>_coverage_html/
├── index.html                    # Top-level summary (use this!)
├── file1.cpp.html               # Individual file
└── file2.cpp.html
```

## Coverage Metrics Extracted

From the top-level index.html header table:

| Metric | Description | HTML Values | Extracted Value |
|--------|-------------|-------------|-----------------|
| **Lines** | Coverage statistics | [total, **covered**, %] | **Covered lines** (2nd value) |
| **Functions** | Function coverage | [total, covered, %] | Not currently used |
| **Branches** | Branch coverage | [total, covered, %] | Not currently used |

The **covered lines** value is extracted and used to calculate:
- Unit Test Coverage % = (Lines Covered / Total C/C++ Code) × 100
- Displayed in the L1 workflow summary table

**Important**: The "Lines:" row in genhtml/gcovr HTML contains multiple values:
1. Total executable lines (can be covered)
2. **Lines actually covered by tests** ← This is what we extract
3. Coverage percentage

## Best Practices

1. **Always filter at data collection stage**: Use `lcov --remove` or `gcovr --exclude` to filter unwanted files
2. **Never sum directory-level statistics**: Only use top-level or individual file metrics
3. **Validate coverage makes sense**: If coverage > 100% or seems too high, check for double-counting
4. **Document any changes**: Coverage logic is complex; document rationale for changes

## Troubleshooting

### Coverage shows >100%
- Check if subdirectory index.html files are being summed
- Verify test files are excluded before HTML generation

### Coverage is 0 or N/A
- Ensure tests are actually running
- Check .gcda files are generated
- Verify lcov/gcovr is installed and accessible

### Coverage includes test files
- Verify `lcov --remove` or `gcovr --exclude` patterns match your test file paths
- Check the generated .info file or use `lcov --list` to see included files

## Related Files

- `evo_tools/L1Tests/utils/scripts/gcov_collect_and_report.sh` - Coverage collection
- `evo_tools/L1Tests/utils/scripts/Consolidated_Script_Final.sh` - Data extraction
- `evo_tools/L1Tests/CMakeLists.txt` - GCOV compiler flags
- `.github/workflows/L1.yml` - L1 workflow that runs coverage

## References

- [LCOV Documentation](http://ltp.sourceforge.net/coverage/lcov.php)
- [gcovr Documentation](https://gcovr.com/en/stable/)
- [GCC GCOV Documentation](https://gcc.gnu.org/onlinedocs/gcc/Gcov.html)
