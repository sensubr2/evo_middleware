# L2 Test GCOV Integration

This directory contains scripts for generating code coverage reports for L2 component tests using GCOV.

## Overview

The GCOV integration for L2 tests follows the same pattern as L1 tests, providing:
- Code coverage collection (.gcda/.gcno files)
- HTML coverage reports per component
- Consolidated coverage statistics
- Code line counting (CLOC) analysis

## Directory Structure

```
L2Tests/utils/
└── scripts/
    ├── gcov_collect_and_report.sh    # Main GCOV collection and HTML generation
    └── Consolidated_Script_Final.sh  # Extracts line counts and consolidates coverage data
```

## Prerequisites

To generate HTML coverage reports, one of the following tools must be installed:
- **lcov** and **genhtml** (recommended), OR
- **gcovr**

Note: Line count data is extracted directly from .info files by Consolidated_Script_Final.sh, so no external cloc or xmllint tools are required.

## Usage

### Building with GCOV Coverage

To build L2 tests with GCOV coverage enabled:

```bash
cd evo_tools/L2Tests
mkdir -p build
cd build

# Build component with GCOV flags (enabled by default via CMakeLists.txt)
cmake .. -DCOMPONENT=storage_util
cmake --build .

# Run the tests to generate .gcda files
./tests/storage_util/Evo_storage_util_Test
```

### Generating Coverage Reports

To generate coverage reports after running tests, execute the scripts directly:

```bash
# From L2Tests directory
cd evo_tools/L2Tests

# Run coverage collection and reporting scripts
bash utils/scripts/gcov_collect_and_report.sh
bash utils/scripts/Consolidated_Script_Final.sh
```

This will:
1. Collect all .gcda and .gcno files
2. Generate component-wise HTML coverage reports and .info files
3. Extract line count data from .info files and create consolidated coverage summary

### Viewing Coverage Reports

After generation, coverage reports are available in:
- **Component reports**: `evo_tools/L2Tests/utils/comp_wise_html/<component>_coverage_html/index.html`
- **Summary page**: `evo_tools/L2Tests/utils/comp_wise_html/coverage_summary.html`
- **Detailed summary**: `evo_tools/L2Tests/utils/Component-wise_Coverage_Summary.html`
- **CSV data**: `evo_tools/L2Tests/utils/Consolidated_Final.csv`

## Components Covered

Components are read from `evo_tools/L2components.md`. Currently includes:
- storage_util

## GCOV Compiler Flags

The following flags are set in CMakeLists.txt files:
- `-fprofile-arcs`: Generates .gcda files during test execution
- `-ftest-coverage`: Generates .gcno files during compilation

These flags are set at:
1. Main L2Tests/CMakeLists.txt (global level)
2. Individual component test CMakeLists.txt (component level)

## Script Details

### gcov_collect_and_report.sh
- Collects .gcda/.gcno files from build directory
- Generates HTML reports and .info files using lcov/genhtml or gcovr
- Creates consolidated coverage summary page
- Extracts coverage percentages

### Consolidated_Script_Final.sh
- Extracts line count data directly from .info files (no external cloc tool needed)
- Merges coverage data from all components
- Extracts coverage metrics from HTML reports
- Calculates L2 Test Coverage % for each component
- Generates final consolidated HTML summary table and CSV file

## Notes

- GCOV coverage is enabled by default for all L2 builds
- Coverage data accumulates; clean build directory to reset
- The scripts filter out test files and mock files from coverage reports
- Scripts should be run from the L2Tests directory after tests complete

## Troubleshooting

**No coverage data generated:**
- Ensure tests are executed after building
- Check that .gcda files exist in build directory

**HTML reports not generated:**
- Install lcov/genhtml: `apt-get install lcov`
- Or install gcovr: `pip install gcovr`

**Missing line count data:**
- Ensure gcov_collect_and_report.sh runs before Consolidated_Script_Final.sh
- Check that .info files exist in comp_wise_html directory

## References

- Based on L1Tests/utils implementation
- See L1Tests/utils/scripts for original implementation
- GCOV documentation: https://gcc.gnu.org/onlinedocs/gcc/Gcov.html
