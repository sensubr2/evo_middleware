# EVO Middleware - Development & Testing Instructions

## Table of Contents
1. [Overview](#overview)
2. [Project Structure](#project-structure)
3. [C/C++ Coding Guidelines](#cc-coding-guidelines)
4. [Code Review Coverage](#code-review-coverage)
5. [C++ Static Analysis & Checks](#c-static-analysis--checks)
6. [L1 Unit Tests](#l1-unit-tests)
7. [L2 Integration Tests](#l2-integration-tests)
8. [L3 System Tests](#l3-system-tests)
9. [Code Coverage Reports](#code-coverage-reports)
10. [CI/CD Integration](#cicd-integration)
11. [Troubleshooting](#troubleshooting)
---

## Overview

The **EVO Middleware** project uses a comprehensive testing and code quality framework:
- **CMake** for build system
- **Google Test Framework** for unit testing
- **GCOV/LCOV** for code coverage analysis
- **L1/L2/L3** testing structure for different test scopes
- **Component-based architecture** for modular testing

### Key Components
- **AppEngine**: Core application engine
- **core_4_0**: Core services and utilities
- **epgengine**: Electronic Program Guide engine
- **data_provider**: Data management services
- **MH_NOTIFICATION_SERVICES**: Notification system
- **qt_glue/qt_plugins**: Qt integration layer
- **HDI_CDI_SHIM**: Hardware abstraction layer

---

## Project Structure

```
evo_middleware/
├── evo_tools/                          # Testing and build tools
│   ├── components.md                   # L1 test components list
│   ├── L2components.md                 # L2 test components list
│   ├── L1Tests/                        # Level 1 Unit Tests
│   │   ├── CMakeLists.txt
│   │   ├── tests/
│   │   │   ├── AppEngine/
│   │   │   ├── core_4_0/
│   │   │   ├── epgengine/
│   │   │   └── ... (other components)
│   │   ├── utils/
│   │   │   └── scripts/
│   │   │       └── gcov_collect_and_report.sh
│   │   └── build/                      # Build output directory
│   ├── L2Tests/                        # Level 2 Integration Tests
│   │   ├── CMakeLists.txt
│   │   ├── tests/
│   │   │   ├── AppEngine/
│   │   │   └── storage_util/
│   │   └── build/
│   └── droid/                          # L3+ System Tests (Android)
├── core/                               # Core middleware services
├── engine/                             # Engine components
├── browser/                            # Browser components
└── ... (other components)
```

---


## C/C++ Coding Guidelines

Quick reference for C/C++ coding standards and best practices for the EVO Middleware project.

### Formatting

- **Indentation**: 4 spaces (no tabs) - Tab should be 4 spaces in expanded mode
- **Line Length**: Maximum 80 characters per line
- **Whitespace**: Ensure no extra whitespace at end of lines or extra blank lines. Keep whitespace consistent and minimal
- **Braces**: WebKit style (opening brace on same line for control statements, new line for functions)
  - Open and close brackets of a section should be on the same level
- **Pointer Alignment**: Left-aligned (`int* ptr` not `int *ptr`)
- **Always use braces**: Use `{ }` even for single line loops and conditional statements to prevent errors and improve readability
- **Function Calls**: No space between function name and opening parenthesis
- **Control Statements**: One space after reserved words before the opening parenthesis
- **Comments**: Use C-style comments (`/* */`) instead of C++ style (`//`)
- **Naming Conventions**:
  - Classes: PascalCase with 'C' prefix (e.g., `CMediaSession`)
  - Functions: PascalCase (e.g., `MSP_Init`)
  - Variables: camelCase or snake_case (be consistent within a file)
  - Constants/Macros: UPPER_CASE
  - Member variables: Use 'm' prefix where appropriate

### Variable Initialization and Memory Management

- **Always initialize variables**: All variables must be initialized before use to avoid undefined behavior
- **Always free allocated memory**: Every `malloc` needs a corresponding `free`
- **Assign freed pointers to null**: After freeing memory, always set the pointer to `NULL` to prevent use-after-free bugs
- **Check return values**: Always check if memory allocation succeeded
- **Avoid memory leaks**: Use tools like valgrind to detect leaks
- **Buffer overflows**: Be careful with buffer operations (strcpy, sprintf, etc.)
- **No C (string and memory) libraries used**: Always use safec instead of standard C string/memory functions

### Include Directives

- **Don't add header file inclusions in header files**: Avoid including headers within header files to prevent circular dependencies. Use forward declarations instead when possible.
- Order includes logically:
  1. Related header (for .cpp files)
  2. C system headers
  3. C++ standard library headers
  4. Other library headers
  5. Project headers
- Use angle brackets for system/library headers: `#include <stdio.h>`
- Use quotes for project headers: `#include "msp.h"`

### File Headers

All C/C++ files must include a standard header with copyright and file information:

```cpp
/*****************************************************************************
*  Copyright (c) YEAR  : NDS Limited / Synamedia
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in [Company] without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  [Project Name]
*  Task/Module Name     :  [Module Name]
*  File Name            :  [filename.c/cpp/h]
*  Author               :  [Author Name]
*  Originated           :  [Date]
*
*  Description          :  [Brief description of file purpose]
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date                Version     Author          Changes
*  ---------------------------------------------------------------------------
*  [Date]              [Ver]       [Author]        [Description]
*
******************************************************************************/
```

### Header Guards

Use include guards in all header files:

```cpp
#ifndef MODULE_NAME_H
#define MODULE_NAME_H

// Header content

#endif // MODULE_NAME_H
```

### Comments

- **Purpose over Implementation**: Explain WHY, not WHAT (the code shows what)
- **Keep comments up-to-date**: Outdated comments are worse than no comments
- **Function comments**: Document parameters, return values, and side effects
- **Complex logic**: Add comments for non-obvious algorithms
- **TODO/FIXME**: Mark temporary solutions and known issues clearly

### Method Organization and Return Points

- **Method grouping**: Organize class methods with internal/private methods first, followed by exposed/public methods
- **Single return point**: Attempt to keep a single return point at the end of each method to improve readability and maintainability
- **Exception**: Early returns are acceptable for error handling and validation at the beginning of a method
- **Example of proper organization**:
  ```cpp
  class CMediaSession {
  private:
      // Internal helper methods first
      bool ValidateInput(const char* input);
      void InitializeResources();
      void CleanupResources();
      
  public:
      // Exposed/public methods follow
      bool Initialize();
      bool Start();
      void Stop();
      bool GetStatus();
  };
  ```

### Control Flow Guidelines

- **Never leave if-else if hanging**: Always end if-else if chains with a final `else` clause to handle all cases explicitly
- **Always add default case in switch statements**: Every `switch` statement must have a `default` case to handle unexpected values

### Constants and Configuration

- **Avoid hardcoded values**: Never hardcode magic numbers or string literals in code
- **Use named constants**: Define all magic numbers and strings as named constants or configuration variables

### Input Parameter Validation

- **Always check input parameters**: For exposed/public methods, always validate input parameters
- **Validate external inputs**: Always validate and sanitize external inputs
- **Return appropriate errors**: Use return codes or exceptions to indicate validation failures

### C++ Specific Guidelines

- **Use Modern C++**: Prefer C++11/14/17 features where appropriate
- **RAII**: Use Resource Acquisition Is Initialization for resource management
- **Smart Pointers**: Prefer smart pointers over raw pointers for ownership
- **Const Correctness**: Use `const` wherever applicable
- **Namespaces**: Use namespaces to avoid naming conflicts
- **Exception Safety**: Be aware of exception safety guarantees

### Compiler Warnings

- **Zero tolerance**: Address all compiler warnings
- **No new warnings**: Make sure no warnings are introduced in newly added code
- **Enable warnings**: Use appropriate warning flags during compilation
- **No suppression**: Don't suppress warnings without good reason and documentation

### Code Quality Principles

- **Write Clean Code**: Code should be self-explanatory and easy to understand
- **Keep It Simple**: Avoid over-engineering; prefer simple, straightforward solutions
- **DRY (Don't Repeat Yourself)**: Avoid code duplication; extract common functionality
- **Single Responsibility**: Each function/class should have one clear purpose
- **Minimal Changes**: Make the smallest possible changes to achieve the goal

### Security

- **Never Commit Secrets**: Do not hardcode passwords, API keys, or sensitive data
- **Input Validation**: Always validate and sanitize external inputs
- **Security Reviews**: All code changes must pass security scans (CodeQL)
- **Vulnerabilities**: Address security vulnerabilities promptly
- **Exclude .exe files**: Never commit .exe (executable) files to the repository. Executables are binary files that should be generated during the build process, not stored in version control

---

## Code Review Coverage

### Code Review Checklist

Before submitting a Pull Request, ensure:

#### 1. **Code Quality Standards**
- [ ] Code follows C/C++ naming conventions (snake_case for functions/variables)
- [ ] Functions are properly documented with inline comments
- [ ] No hardcoded values; use constants/macros instead
- [ ] Error handling present for all function calls
- [ ] Memory management (allocations have corresponding deallocations)
- [ ] No security vulnerabilities (buffer overflows, SQL injection, etc.)

#### 2. **Formatting Standards Compliance**
- [ ] All lines are under 80 characters
- [ ] Indentation uses 4 spaces (no tabs)
- [ ] Brackets are properly aligned (opening/closing on same level)
- [ ] No C++ style comments (`//`) - use C style (`/* */`)
- [ ] Variable names are lowercase
- [ ] Function calls have proper spacing (no space before parenthesis)
- [ ] Control statements have proper formatting (space after reserved words)
- [ ] Switch cases are properly formatted (no space before colon)
- [ ] Return statements don't use parentheses
- [ ] Typedef structs follow naming conventions (_t suffix)

#### 3. **Test Coverage Requirements**
- [ ] All new functions have corresponding unit tests
- [ ] Unit tests cover happy path and error cases
- [ ] Test coverage for modified code is ≥ **80%**
- [ ] Integration tests added for component interactions
- [ ] L2 tests updated if behavior changes

#### 3. **Documentation**
- [ ] README or documentation updated with new features/changes
- [ ] API changes documented with examples
- [ ] Breaking changes clearly noted
- [ ] Architecture decisions documented in code comments

#### 4. **Build & Compilation**
- [ ] Code compiles without warnings (`-Wall -Wextra`)
- [ ] No deprecated function usage
- [ ] Header includes are minimal and necessary

#### 5. **Performance & Resource Usage**
- [ ] No memory leaks detected (valgrind/ASAN)
- [ ] No infinite loops or deadlocks
- [ ] Function complexity reasonable (McCabe < 15)

### Code Review Process

```
1. Create Feature Branch
   git checkout -b feature/JIRA-123-short-description

2. Implement Changes
   - Write code with above standards
   - Commit regularly with meaningful messages

3. Run Local Tests
   # Build and run L1 tests locally (see L1 Unit Tests section)
   ./build_and_test.sh <component>

4. Create Pull Request
   - Link to JIRA ticket
   - Provide detailed description of changes
   - List testing performed

5. Code Review
   - At least 2 approvals required
   - Automated checks must pass (CI/CD)
   - Address review comments

6. Merge to Master
   - Rebase and squash if needed
   - Delete feature branch
   - Trigger deployment pipeline
```

---

## C++ Static Analysis & Checks

### 1. **Local Static Analysis**

Install and run static analysis tools:

#### **Using clang-tidy** (Recommended)
```bash
# Install clang-tidy
sudo apt-get install clang-tools

# Run clang-tidy on specific files
clang-tidy evo_tools/L1Tests/tests/AppEngine/*.cpp -- -I./include

# Or use CMake integration
cmake -DCMAKE_CXX_CLANG_TIDY="clang-tidy;-checks=-*,readability-*" .
```

#### **Using cppcheck**
```bash
# Install cppcheck
sudo apt-get install cppcheck

# Run cppcheck
cppcheck --enable=all --suppress=missingIncludeSystem \
         evo_tools/L1Tests/tests/AppEngine/ \
         2>&1 | tee cppcheck-results.txt
```

#### **Compiler Warnings**
```bash
# Enable all warnings
cmake -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Werror" .
make 2>&1 | tee build-warnings.log
```

### 2. **Code Complexity Analysis**

Check McCabe complexity:

```bash
# Install radon (Python tool)
pip install radon

# Analyze C++ complexity (requires conversion to Python or manual review)
# For C++, use cppcheck with --template option
cppcheck --template='{file}:{line}: {severity}: {id}: {message}' *.cpp
```

### 3. **Memory Safety Tools**

#### **AddressSanitizer (ASAN)**
```bash
# Build with ASAN
cmake -DCMAKE_CXX_FLAGS="-fsanitize=address -fno-omit-frame-pointer" .
make
ctest  # ASAN will report memory issues

# Clean build without ASAN
cmake -DCMAKE_CXX_FLAGS="" .
```

#### **Valgrind**
```bash
# Install valgrind
sudo apt-get install valgrind

# Run executable with valgrind
valgrind --leak-check=full --show-leak-kinds=all \
         ./build/L1Tests/<component>_test 2>&1 | tee valgrind-report.txt
```

### 4. **CI/CD Static Analysis Pipeline**

GitHub Actions or GitLab CI configuration:

```yaml
# .github/workflows/static-analysis.yml
name: Static Analysis

on: [push, pull_request]

jobs:
  cpp-check:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      - name: Run cppcheck
        run: |
          sudo apt-get install cppcheck
          cppcheck --enable=all evo_tools/L1Tests/tests/ > cppcheck.txt
          cat cppcheck.txt
      
      - name: Run clang-tidy
        run: |
          sudo apt-get install clang-tools
          cmake -DCMAKE_CXX_CLANG_TIDY=clang-tidy .
          make 2>&1 | tee clang-tidy.txt
      
      - name: Report Results
        if: always()
        run: |
          echo "Static Analysis Results:"
          cat cppcheck.txt
          cat clang-tidy.txt
```

---

## L1 Unit Tests

**L1 Tests** focus on **individual component functionality** with mocked dependencies.

### Components Included in L1 Testing
See `evo_tools/components.md` for current list:
```
AppEngine
core_4_0
epgengine
data_provider
MH_NOTIFICATION_SERVICES
qt_glue
qt_plugins
HDI_CDI_SHIM_2_0
Processes
```

### Building L1 Tests

#### **Prerequisites**
```bash
# Install dependencies
sudo apt-get install cmake build-essential libgtest-dev

# Build and install Google Test
cd /usr/src/gtest
sudo cmake .
sudo make
sudo make install
```

#### **Build Single Component Test**
```bash
cd evo_middleware

# Create build directory
mkdir -p evo_tools/L1Tests/build
cd evo_tools/L1Tests/build

# Build specific component (e.g., AppEngine)
cmake -DCOMPONENT=AppEngine ..
make

# Run tests
ctest --output-on-failure
# or
./tests/AppEngine_test
```

#### **Build All L1 Components**
```bash
cd evo_middleware/evo_tools/L1Tests

for component in $(grep -v -E '^(#|$)' ../components.md)
do
    echo "Building $component..."
    mkdir -p build/$component
    cd build/$component
    cmake -DCOMPONENT=$component ../..
    make
    ctest --output-on-failure
    cd ../../
done
```

### L1 Test Structure

Each component test follows this structure:

```cpp
// evo_tools/L1Tests/tests/AppEngine/commercialiconTest.cpp

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "mock_factory.h"  // Mock generator
#include "commercial_icon.h"  // Actual implementation

// Test Fixture Class
class AppEngineCommercialIconTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize mocks and test data
    }
    
    void TearDown() override {
        // Cleanup
    }
};

// Test Case: Happy Path
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_HappyPathTestPositive) {
    // Setup mock expectations
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    
    // Execute
    COMMERCIAL_ICON_Init();
    
    // Verify
    // Assertions happen through EXPECT_CALL
}

// Test Case: Error Handling
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_ErrorHandlingTestNegative) {
    // Setup mock to return error
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR_CODE));
    
    // Execute and verify error handling
    int result = COMMERCIAL_ICON_Init();
    EXPECT_EQ(result, EXPECTED_ERROR);
}
```

### Running Specific Tests

```bash
# Run specific test
./AppEngine_test --gtest_filter="AppEngineCommercialIconTest.COMMERCIAL_ICON_Init_HappyPathTestPositive"

# Run all tests in a class
./AppEngine_test --gtest_filter="AppEngineCommercialIconTest.*"

# Run tests matching pattern
./AppEngine_test --gtest_filter="*Happy*"

# Verbose output
./AppEngine_test --gtest_filter="*" -v
```

### L1 Test Coverage Analysis

Generate coverage report after running tests:

```bash
# Build with coverage flags (already set in CMakeLists.txt)
# -fprofile-arcs -ftest-coverage flags are automatically applied

cd build/<component>
make

# Run tests to generate .gcda files
ctest

# Generate coverage report (see section 8)
lcov --capture --directory . --output-file coverage.info
genhtml coverage.info --output-directory html_report
open html_report/index.html
```

---

## L2 Integration Tests

**L2 Tests** focus on **component interactions** and **integration scenarios**.

### L2 Components
See `evo_tools/L2components.md`:
```
storage_util
```

### Building L2 Tests

```bash
cd evo_middleware/evo_tools/L2Tests

# Build specific L2 test
mkdir -p build
cd build
cmake ..
make

# Run specific L2 test
ctest --output-on-failure
# or
./tests/AppEngine_L2_test
```

### L2 Test Examples

L2 tests validate interactions between multiple components:

```cpp
// L2Tests/tests/AppEngine/commercialiconTest.cpp

TEST_F(AppEngineCommercialIconL2Test, 
       COMMERCIAL_ICON_FullWorkflow_HandleCAEventsAndNotifyTestPositive) {
    // This test validates full workflow:
    // 1. Initialize commercial icon
    // 2. Receive CA event
    // 3. Process and update cache
    // 4. Notify system
    
    // Setup - Initialize component with real dependencies
    COMMERCIAL_ICON_Init();
    
    // Simulate CA event
    COMMERCIAL_ICON_HandleCAEvents();
    
    // Verify cache was updated and notification sent
    EXPECT_TRUE(CacheUpdated());
    EXPECT_TRUE(SystemNotified());
}
```

---

## L3 System Tests

**L3 Tests** are **end-to-end system tests** on actual hardware/emulator (Android/Droid).

### L3 Test Location
```
evo_tools/droid/      # Android system tests
evo_tools/L4SoakTestnames.md  # Long-running system tests
```

### Running L3 Tests

```bash
# On Android device or emulator
adb shell am instrument -w \
  com.synamedia.middleware.test/androidx.test.runner.AndroidJUnitRunner

# Run specific test class
adb shell am instrument -w -e class \
  com.synamedia.middleware.test.AppEngineSystemTest \
  com.synamedia.middleware.test/androidx.test.runner.AndroidJUnitRunner
```

### L3 Test Requirements

- Real hardware or emulator
- All system services running
- Real file system and storage
- Real network connectivity (if needed)

---

## Code Coverage Reports

### Generating Full Component Coverage Report

#### **Automated Collection & Report**

```bash
cd evo_middleware/evo_tools/L1Tests/utils/scripts

# Run the consolidated coverage script
bash gcov_collect_and_report.sh

# Output location: utils/comp_wise_html/full_component_coverage/index.html
```

#### **Manual Coverage Generation**

```bash
# Step 1: Build with coverage flags (CMakeLists.txt already includes)
cd evo_middleware/evo_tools/L1Tests/build/<component>
cmake -DCOMPONENT=<component> ../..
make
ctest  # Run tests to generate .gcda files

# Step 2: Generate tracefile
lcov --capture --directory . --output-file coverage.info

# Step 3: Generate HTML report
genhtml coverage.info --output-directory html_report

# Step 4: View report
open html_report/index.html
```

### Coverage Metrics Targets

| Metric | Target | Threshold |
|--------|--------|-----------|
| Line Coverage | 85%+ | Warn if < 80% |
| Branch Coverage | 75%+ | Warn if < 70% |
| Function Coverage | 90%+ | Warn if < 85% |
| Critical Code | 95%+ | Strict requirement |

### Coverage Report Locations

```
evo_tools/
└── L1Tests/
    └── utils/
        ├── comp_wise_html/
        │   └── full_component_coverage/
        │       ├── index.html          # Main coverage report
        │       └── [component files]
        └── consolidated_gcda/          # Raw coverage data
```

### Interpreting Coverage Reports

1. **Green Areas**: Fully covered code
2. **Red Areas**: Uncovered code (gaps)
3. **Yellow Areas**: Partially covered code (branch coverage gaps)

For each file:
- **Line Coverage**: % of executable lines executed
- **Branch Coverage**: % of conditional branches taken
- **Function Coverage**: % of functions called

### Improving Coverage

```bash
# 1. Identify uncovered lines
# Check red highlighted areas in HTML report

# 2. Add tests for uncovered paths
# Create new test cases in L1Tests/tests/<component>/

# 3. Rebuild and verify
cmake -DCOMPONENT=<component> ..
make
ctest
bash ../utils/scripts/gcov_collect_and_report.sh

# 4. Verify coverage increased
# Reopen index.html to see improvement
```

### Using Gcovr (Alternative Tool)

```bash
# Install gcovr
pip install gcovr

# Generate HTML report
gcovr --root . --html --html-details -o coverage.html

# Generate HTML with filter
gcovr --root . --html --filter ".*AppEngine.*" -o coverage_appengine.html
```

---

## CI/CD Integration

### GitHub Actions Workflow

Create `.github/workflows/test.yml`:

```yaml
name: Build & Test

on:
  push:
    branches: [master, develop]
  pull_request:
    branches: [master, develop]

jobs:
  build-and-test:
    runs-on: ubuntu-latest
    
    steps:
    - uses: actions/checkout@v3
    
    - name: Install Dependencies
      run: |
        sudo apt-get update
        sudo apt-get install -y cmake build-essential libgtest-dev lcov
        cd /usr/src/gtest && sudo cmake . && sudo make && sudo make install
    
    - name: Build L1 Tests
      run: |
        for comp in AppEngine core_4_0 epgengine data_provider
        do
          mkdir -p evo_tools/L1Tests/build/$comp
          cd evo_tools/L1Tests/build/$comp
          cmake -DCOMPONENT=$comp ../..
          make
          cd ../../../../
        done
    
    - name: Run L1 Tests
      run: |
        cd evo_tools/L1Tests/build/AppEngine
        ctest --output-on-failure
    
    - name: Generate Coverage Report
      run: |
        cd evo_tools/L1Tests
        bash utils/scripts/gcov_collect_and_report.sh
    
    - name: Upload Coverage
      uses: codecov/codecov-action@v3
      with:
        files: ./evo_tools/L1Tests/utils/comp_wise_html/full_component_coverage/coverage.info
        flags: L1Tests
        name: L1-Coverage
    
    - name: Static Analysis
      run: |
        sudo apt-get install -y cppcheck clang-tools
        cppcheck --enable=all evo_tools/L1Tests/tests/
    
    - name: Archive Results
      if: always()
      uses: actions/upload-artifact@v3
      with:
        name: test-results
        path: |
          evo_tools/L1Tests/build/*/Testing/
          evo_tools/L1Tests/utils/comp_wise_html/
```

### GitLab CI Configuration

Create `.gitlab-ci.yml`:

```yaml
stages:
  - build
  - test
  - coverage
  - analysis

variables:
  CMAKE_BUILD_DIR: build

before_script:
  - apt-get update
  - apt-get install -y cmake build-essential libgtest-dev lcov

build_l1_tests:
  stage: build
  script:
    - cd evo_tools/L1Tests
    - mkdir -p ${CMAKE_BUILD_DIR}/AppEngine
    - cd ${CMAKE_BUILD_DIR}/AppEngine
    - cmake -DCOMPONENT=AppEngine ../..
    - make
  artifacts:
    paths:
      - evo_tools/L1Tests/build/

run_l1_tests:
  stage: test
  dependencies:
    - build_l1_tests
  script:
    - cd evo_tools/L1Tests/build/AppEngine
    - ctest --output-on-failure
  artifacts:
    paths:
      - evo_tools/L1Tests/build/Testing/

coverage_report:
  stage: coverage
  dependencies:
    - run_l1_tests
  script:
    - cd evo_tools/L1Tests
    - bash utils/scripts/gcov_collect_and_report.sh
  artifacts:
    paths:
      - evo_tools/L1Tests/utils/comp_wise_html/
    reports:
      coverage_report:
        coverage_format: cobertura
        path: coverage.xml

static_analysis:
  stage: analysis
  script:
    - apt-get install -y cppcheck clang-tools
    - cppcheck --enable=all evo_tools/L1Tests/tests/ > cppcheck-report.txt
    - find evo_tools/L1Tests/tests/ -name '*.cpp' -exec clang-tidy -checks='*' {} +
  artifacts:
    paths:
      - cppcheck-report.txt
```

---

## Troubleshooting

### Build Issues

#### **CMake not found**
```bash
sudo apt-get install cmake
# or on macOS
brew install cmake
```

#### **Google Test not installed**
```bash
# Ubuntu/Debian
sudo apt-get install libgtest-dev
cd /usr/src/gtest
sudo cmake .
sudo make
sudo make install

# macOS
brew install googletest
```

#### **Build fails with missing headers**
```bash
# Ensure you're in correct directory
cd evo_middleware/evo_tools/L1Tests

# Check CMakeLists.txt includes correct paths
grep -n "include_directories\|target_include" CMakeLists.txt
```

### Test Execution Issues

#### **Tests not found**
```bash
# Verify executable exists
ls -la build/AppEngine/
# Run with verbose output
./AppEngine_test -v

# Check component name in components.md
cat ../components.md
```

#### **Tests crash with segmentation fault**
```bash
# Run with ASAN for better error reporting
ASAN_OPTIONS=verbosity=1 ./AppEngine_test

# Or use gdb debugger
gdb ./AppEngine_test
(gdb) run
(gdb) bt  # Print backtrace
```

#### **Mock not working as expected**
```bash
# Verify mock is included correctly
grep -En "Mock|MOCK_METHOD" tests/AppEngine/*.cpp

# Check mock factory instantiation
grep -En "GetInstance|MockFactory" tests/AppEngine/*.cpp

# Review gmock documentation for correct EXPECT_CALL syntax
```

### Coverage Issues

#### **No .gcda files generated**
```bash
# Verify coverage flags in CMakeLists.txt
grep -n "fprofile-arcs\|ftest-coverage" CMakeLists.txt

# Check if tests actually ran
ls -la build/AppEngine/CMakeFiles/AppEngine_test.dir/src/*.gcda

# Rebuild cleanly
rm -rf build
mkdir -p build/AppEngine
cd build/AppEngine
cmake -DCOMPONENT=AppEngine ../..
make
ctest
```

#### **lcov command not found**
```bash
sudo apt-get install lcov
```

#### **Coverage report is empty**
```bash
# Verify .gcda files exist
find . -name "*.gcda" | wc -l

# Check .info file
lcov --list coverage.info | head -20

# Re-generate with verbose output
lcov --capture --directory . --output-file coverage.info -v
```

### Performance Issues

#### **Build is slow**
```bash
# Use parallel build
make -j$(nproc)
cmake --build . --parallel $(nproc)

# Use ninja instead of make
cmake -G Ninja ..
ninja
```

#### **Tests timeout**
```bash
# Increase timeout
ctest --timeout 300

# Run single test to debug
./AppEngine_test --gtest_filter="COMMERCIAL_ICON_Init_HappyPathTestPositive"
```

---

## Best Practices

### Development Workflow

1. **Feature Development**
   ```bash
   git checkout -b feature/JIRA-123-feature-name
   # Make changes
   # Test locally (see L1 Unit Tests)
   # Push to remote
   ```

2. **Code Review**
   - Request review from 2+ team members
   - Address all comments
   - Re-request review after updates

3. **Merge to Master**
   ```bash
   # Ensure all CI checks pass
   git rebase master
   git push
   # Merge via GitHub/GitLab web UI
   ```

4. **Post-Merge**
   - Monitor CI/CD pipeline
   - Watch for test failures
   - Check code coverage metrics

### Testing Best Practices

- Write tests **before** implementing features (TDD)
- Each test should test **one thing**
- Use descriptive test names: `ComponentAction_Scenario_ExpectedResult`
- Mock external dependencies for L1 tests
- Use real dependencies for L2 tests
- Keep tests independent and isolated
- Aim for >80% code coverage

### Code Quality Standards

- Follow C/C++ style guide (Google/LLVM)
- Max function complexity: McCabe < 15
- Max line length: 100 characters
- Document public APIs
- Use meaningful variable names
- Avoid magic numbers

---

## Support & References

### Documentation
- [Google Test Documentation](https://github.com/google/googletest)
- [CMake Documentation](https://cmake.org/documentation/)
- [GCOV Coverage Guide](https://gcc.gnu.org/onlinedocs/gcc/Instrument-Functions.html)
- [LCOV Guide](http://ltp.sourceforge.net/coverage/lcov.php)

### Tools
- **CMake**: Build system
- **Google Test**: Unit testing framework
- **Google Mock**: Mocking framework
- **GCOV/LCOV**: Code coverage analysis
- **cppcheck**: Static analysis
- **clang-tidy**: Linter and code modernizer

### Contact
- **Code Review Issues**: Create issue in GitHub/GitLab
- **Test Failures**: Check CI/CD logs, run locally
- **Coverage Questions**: Review README in coverage reports

---

**Last Updated**: October 2025
**Version**: 1.0
