# L2 Test Coding Style Guide

This document defines the coding standards and style guidelines for L2 component-level tests in the evo_middleware repository.

## Test Structure

**Test Fixture:**
```cpp
class ComponentNameComponentTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize test data
        // Note: Component code is real, not mocked
        memset(&test_data, 0, sizeof(test_data));
    }
    
    void TearDown() override {
        // Clean up if needed
    }
    
    // Test data members
    ComponentDataStruct test_data;
};
```

**Note:** L2 tests typically use `::testing::Test` base class (not `EvoBaseFixture`) as they test real component integration rather than heavily mocked units.

## Test Case Naming

**Format:** `<APIFunction>_<TestScenario>Test<Positive|Negative>`

**Naming Convention (CRITICAL - Updated based on PR reviews):**
- **TestPositive** suffix: Tests that validate successful execution paths, valid inputs, expected behavior
- **TestNegative** suffix: Tests that validate error handling, invalid inputs, failure scenarios
- No suffix: Utility tests (e.g., structure size validation) that don't fit positive/negative categories
- **IMPORTANT**: Use suffix (e.g., `...TestPositive`, `...TestNegative`), NOT prefix (e.g., `positive_...`, `negative_...`)

**Examples:**
```cpp
// Negative tests (error cases) - Note: TestNegative is SUFFIX
TEST_F(ComponentTest, STORAGE_API_GetHDSettings_NullPointerTestNegative)
TEST_F(ComponentTest, STORAGE_API_GetHDSettings_BackendReadErrorTestNegative)
TEST_F(ComponentTest, NVRAM_PutNvHeaderInfo_NVRAMWriteFailureTestNegative)

// Positive tests (success cases) - Note: TestPositive is SUFFIX
TEST_F(ComponentTest, STORAGE_API_GetHDSettings_ValidNVRAMDataTestPositive)
TEST_F(ComponentTest, STORAGE_API_GetHDSettings_MultipleConsecutiveCallsTestPositive)
TEST_F(ComponentTest, NVRAM_PutNvHeaderInfo_ValidHeaderTestPositive)

// Utility tests (no suffix)
TEST_F(ComponentTest, STORAGE_API_GetHDSettings_StructureSize)
```

**Legacy Format (Being Phased Out):**
Some existing tests may use the older `positive_` / `negative_` prefix format. When adding new tests to existing files:
- Use the **suffix format** (TestPositive/TestNegative at end) for all new tests
- Do NOT modify existing test names unless explicitly requested
- Apply suffix format consistently for all new test cases in the same PR

## Mock Setup and Test Assertions Best Practices

**No Same-Component Mocks (MANDATORY):**
- L2 tests must **never** mock functions belonging to the component under test
- All functions in files compiled via `src.mk` run as real code and must not be mocked
- **Always check `src.mk` first** to understand which files are compiled directly
- Only mock functions from external dependencies (other components, OS interfaces, hardware interfaces)

**Mock Setup Pattern (CRITICAL - Updated based on PR reviews):**
- Use `EXPECT_CALL` (not `ON_CALL`) in each individual test case
- **MANDATORY**: Always add `.Times(n)` with exact call count to ALL EXPECT_CALL statements
  - Analyze implementation code paths to determine exact call counts
  - **NEVER** use `testing::AnyNumber()` or `testing::AtLeast(0)`
  - Use `.Times(0)` for APIs that should not be called
  - Use `.Times(1)`, `.Times(2)`, `.Times(n)` for exact expected call counts
- Avoid helper functions like `SetupMocks()` in `SetUp()` method
- Each test should explicitly define its own mock expectations for clarity and independence

**Mock Call Count Examples (CORRECT):**
```cpp
// Exact count based on implementation analysis
EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
    .Times(1)  // Called exactly once
    .WillOnce(testing::Return(OK));

// Multiple calls with specific count
EXPECT_CALL(GetCoreMock(), APIWriteNVRAM(testing::_, testing::_, testing::_, testing::_))
    .Times(3)  // Called exactly 3 times (e.g., write inuse bit, data, checksum)
    .WillRepeatedly(testing::Return(OK));

// API should NOT be called (e.g., ILLEGAL_PARAMETER validation)
EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
    .Times(0);
```

**Mock Call Count Examples (INCORRECT - NEVER USE):**
```cpp
// WRONG: Using AnyNumber()
EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))
    .Times(testing::AnyNumber())  // NOT ALLOWED
    .WillRepeatedly(testing::Return(OK));

// WRONG: Using AtLeast(0)
EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))
    .Times(testing::AtLeast(0))  // NOT ALLOWED
    .WillRepeatedly(testing::Return(OK));

// WRONG: No Times() specified
EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))
    .WillRepeatedly(testing::Return(OK));  // Missing .Times(n)
```

**Code Formatting for EXPECT_CALL (CRITICAL):**
- **ALWAYS** start EXPECT_CALL on a new line after comments
- **NEVER** place EXPECT_CALL on the same line as a comment
- **NEVER** combine multiple comments on the same line
- Each comment should be on its own line

**Formatting Examples (CORRECT):**
```cpp
/* Set up Core API mock expectations */
EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
    .Times(1)
    .WillOnce(testing::Return(OK));

/* Configure NVRAM request to fail */
/* Component may still call read/write operations */
EXPECT_CALL(GetCoreMock(), APIWriteNVRAM(testing::_, testing::_, testing::_, testing::_))
    .Times(2)
    .WillRepeatedly(testing::Return(ERROR));
```

**Formatting Examples (INCORRECT - AVOID):**
```cpp
// WRONG: EXPECT_CALL on same line as comment
/* Set up mock */    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))

// WRONG: Multiple comments on same line
/* Configure request */    /* May still call operations */
EXPECT_CALL(GetCoreMock(), APIWriteNVRAM(...))
```

**Example (CORRECT):**
```cpp
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_ValidNVRAMDataTestPositive)
{
    NVRAM_HD_SETTINGS settings;
    STATUS ret;
    
    /* Arrange - Define mocks in the test itself with exact Times() counts */
    EXPECT_CALL(GetCoreMock(), APIRequestNVRAM(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
        
    EXPECT_CALL(GetCoreMock(), APIGetNVRAMSize(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
        
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    
    memset(&settings, 0, sizeof(settings));
    
    /* Act */
    ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Use specific expected value */
    EXPECT_EQ(ret, OK);
}
```

**Example (INCORRECT - Avoid):**
```cpp
// DON'T DO THIS: SetUp() with ON_CALL
void SetUp() override {
    ON_CALL(*_core_4_0_mock, APIRequestNVRAM(_)).WillByDefault(Return(OK));
    // ... more ON_CALLs
}

// DON'T DO THIS: Missing Times() specification
TEST_F(Test, SomeTest) {
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))
        .WillRepeatedly(testing::Return(OK));  // Missing .Times(n)
}

// DON'T DO THIS: Using testing::AnyNumber()
TEST_F(Test, SomeTest) {
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))
        .Times(testing::AnyNumber())  // NOT ALLOWED
        .WillRepeatedly(testing::Return(OK));
}
```

**Test Assertion Best Practices:**
1. **Use EXPECT_EQ with specific expected values** (not EXPECT_NE or multiple OR conditions)
2. **Compare against exact return codes**, not against each other
3. **Each assertion should validate a single expected outcome**

**Examples (CORRECT):**
```cpp
// Good: Specific expected value
EXPECT_EQ(ret, ILLEGAL_PARAMETER);
EXPECT_EQ(ret, ERROR);
EXPECT_EQ(ret, OK);

// Good: Compare each against expected value
EXPECT_EQ(ret1, OK);
EXPECT_EQ(ret2, OK);
```

**Examples (INCORRECT - Avoid):**
```cpp
// Bad: Multiple OR conditions
EXPECT_TRUE(ret == OK || ret == ERROR || ret == EMPTY);

// Bad: Using EXPECT_NE
EXPECT_NE(ret, OK);  // Should use EXPECT_EQ(ret, ERROR)

// Bad: Comparing results against each other
EXPECT_EQ(ret1, ret2);  // Should compare each against expected value
```

## Test Documentation

**Header Description (Required):**
Each test must have a Doxygen-style comment block with:
- `@Test Case Number`: Sequential test case number
- `@Test Case Name`: Descriptive name following naming convention (e.g., APIFunction_ScenarioTestPositive/Negative)
- `@brief`: One-line summary of what the test validates
- `@details`: Detailed description of the test purpose and what it verifies
- `@param[in]`: Input parameters being tested (or "None")
- `@param[out]`: Expected output/side effects (or "None")
- `@return`: Expected return value

**Comment Format:**
- Use Doxygen-style comments (`/** */`) for test case headers
- Use inline comments (`/* Arrange */`, `/* Act */`, `/* Assert */`) for test structure
- Number test cases sequentially (1, 2, 3, ...)
- **CRITICAL**: All variable declarations must be at the beginning of the test function

**Example (Doxygen-style format):**
```cpp
/**
 * @Test Case Number: 1
 * @Test Case Name: STORAGE_API_GetHDSettings_NullPointerTestNegative
 * @brief: Test STORAGE_API_GetHDSettings with NULL pointer parameter
 * @details: Verify that function returns ILLEGAL_PARAMETER when
 *           NULL pointer is passed as parameter. This tests the API
 *           parameter validation layer before attempting NVRAM access.
 * @param[in]    : NULL pointer for settings parameter
 * @param[out]   : None
 * @return       : ILLEGAL_PARAMETER
 **/
TEST_F(StorageUtilComponentTest, STORAGE_API_GetHDSettings_NullPointerTestNegative)
{
    STATUS ret;
    
    /* Arrange - Ensure no NVRAM read is attempted for ILLEGAL_PARAMETER cases */
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    
    /* Act */
    ret = STORAGE_API_GetHDSettings(NULL);
    
    /* Assert */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}
```

**IMPORTANT Guidelines from PR Reviews:**
1. **Variable Declarations**: ALL variable declarations (including `STATUS ret`) must be at the beginning of the test function, not in the Act section
2. **ILLEGAL_PARAMETER Tests**: For all tests expecting ILLEGAL_PARAMETER, add `EXPECT_CALL(...).Times(0)` to verify no backend operations are attempted
3. **Consistent Format**: Apply Doxygen-style headers to ALL test cases in the file for consistency

## Critical L2 Test Requirements - PR Review Learnings

**These requirements are derived from actual PR reviews and MUST be followed to avoid rework:**

### Mock Expectations Requirements (CRITICAL):
1. **Exact Times() Counts (MANDATORY):**
   - **ALWAYS** add `.Times(n)` to ALL EXPECT_CALL statements
   - **NEVER** use `testing::AnyNumber()` or `testing::AtLeast(0)`
   - Analyze implementation code paths to determine exact call counts
   - Use `.Times(0)` for APIs that should not be called (e.g., in ILLEGAL_PARAMETER tests)
   - Use `.Times(1)`, `.Times(2)`, `.Times(n)` for exact expected call counts
   - Document in test details WHY a specific count is expected (based on implementation analysis)

2. **Implementation Analysis for Times() Counts:**
   - Read the source code of the function under test
   - Trace through all code paths to count API calls
   - Consider conditional branches that may affect call counts
   - Example: `NVRAM_PutNvHeaderInfo` calls `APIReadNVRAM` once, then `APIWriteNVRAM` three times
   - Document the analysis in test case details section

### Code Style Requirements:
1. **Test Naming Convention (MANDATORY):**
   - Test names MUST end with `TestPositive` or `TestNegative` suffix (NOT prefix)
   - Format: `<APIFunction>_<TestScenario>Test<Positive|Negative>`
   - Example: `NVRAM_PutNvHeaderInfo_ValidHeaderTestPositive` (CORRECT)
   - Example: `positive_NVRAM_PutNvHeaderInfo_ValidHeader` (INCORRECT - old format)

2. **Code Formatting for EXPECT_CALL (CRITICAL):**
   - **ALWAYS** place EXPECT_CALL on a new line after comments
   - **NEVER** put EXPECT_CALL on the same line as a comment
   - **NEVER** combine multiple comments on a single line
   - Each comment should be on its own line before code
   
   **Example (CORRECT):**
   ```cpp
   /* Set up Core API mock expectations */
   EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))
       .Times(1);
   ```
   
   **Example (INCORRECT):**
   ```cpp
   /* Set up mock */    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...))
   ```

3. **Doxygen-Style Headers (MANDATORY):**
   - ALL test cases must use Doxygen-style comment headers (`/** */`)
   - Include all required fields: `@Test Case Number`, `@Test Case Name`, `@brief`, `@details`, `@param[in]`, `@param[out]`, `@return`
   - Apply to both new AND existing test cases when modifying a test file
   - Test Case Name should follow format: `<APIFunction>_<Scenario>Test<Positive|Negative>`

4. **Variable Declaration Placement (CRITICAL):**
   - Declare ALL variables at the beginning of the test function
   - NEVER declare variables in Act or Assert sections
   - Example: Declare `STATUS ret;` at the top, then assign `ret = function()` in Act section

5. **ILLEGAL_PARAMETER Test Verification:**
   - For ALL tests that expect `ILLEGAL_PARAMETER` return value, add verification that no backend operations occur
   - Add `EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...)).Times(0)` before calling the API
   - This validates that parameter validation happens before any backend access

6. **Code Formatting:**
   - 4-space indentation (no tabs)
   - 80-character line limit
   - Proper bracket placement (K&R style)
   - C-style comments (`/* */`) in C code, not C++ comments (`//`)

### File Management Requirements:
7. **Do NOT Check In .gitignore Files:**
   - Build directories are already ignored by repository-level .gitignore
   - Do NOT create or commit `.gitignore` files in component test directories (e.g., `evo_tools/L2Tests/tests/<component>/.gitignore`)
   - If accidentally created, remove them before final commit

8. **Build Directory Handling:**
   - Build directories will be automatically ignored
   - No need to add local `.gitignore` files
   - Clean build directories before committing if accidentally staged

### Review Process Requirements:
9. **Address Review Comments Systematically:**
   - When updating test headers, update ALL test cases (1 through N) for consistency
   - Don't leave some test cases with old format and others with new format
   - Apply all style requirements uniformly across the entire test file

10. **Documentation Synchronization:**
   - Update `.rst` documentation files whenever test cases are added or modified
   - Ensure test counts in documentation match actual TEST_F count in code
   - Update both summary sections and detailed test case descriptions

**Example of Complete Test Following All Requirements:**
```cpp
/**
 * @Test Case Number: 14
 * @Test Case Name: STORAGE_API_GetVersionInfo_BothParametersNullTestNegative
 * @brief: Test STORAGE_API_GetVersionInfo with both output parameters NULL
 * @details: Verify that STORAGE_API_GetVersionInfo returns ILLEGAL_PARAMETER
 *           when both output parameters are NULL. This tests the API
 *           parameter validation layer before attempting NVRAM access.
 * @param[in]    : NULL pointers for both prev_nv_hdr and current_nv_hdr
 * @param[out]   : None
 * @return       : ILLEGAL_PARAMETER
 **/
TEST_F(StorageUtilComponentTest, STORAGE_API_GetVersionInfo_BothParametersNullTestNegative)
{
    STATUS ret;
    
    /* Arrange - Ensure no NVRAM read is attempted */
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    
    /* Act - Call with both NULL parameters */
    ret = STORAGE_API_GetVersionInfo(NULL, NULL);
    
    /* Assert - Function should return ILLEGAL_PARAMETER */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}
```

**Example of Test with Exact Times() Counts:**
```cpp
/**
 * @Test Case Number: 21
 * @Test Case Name: NVRAM_PutNvHeaderInfo_ValidHeaderTestPositive
 * @brief: Test NVRAM_PutNvHeaderInfo with valid header data
 * @details: Verify that NVRAM_PutNvHeaderInfo successfully writes a valid
 *           header to NVRAM. Implementation analysis shows this calls
 *           APIReadNVRAM once and APIWriteNVRAM three times (inuse bit,
 *           data, checksum).
 * @param[in]    : Valid NVRAM_HEADER_INFO structure pointer
 * @param[out]   : Header written to NVRAM
 * @return       : OK
 **/
TEST_F(StorageUtilComponentTest, NVRAM_PutNvHeaderInfo_ValidHeaderTestPositive)
{
    NVRAM_HEADER_INFO header;
    STATUS ret;
    
    /* Arrange - Initialize valid header */
    memset(&header, 0, sizeof(header));
    header._inuse_and_checksum = 0x01;
    header.format_version = 1;
    header.update_version = 1;
    
    /* Set up Core API mock expectations with exact call counts */
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    
    EXPECT_CALL(GetCoreMock(), APIWriteNVRAM(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Return(OK));
    
    /* Act - Write header */
    ret = NVRAM_PutNvHeaderInfo(&header);
    
    /* Assert - Function should return OK */
    EXPECT_EQ(ret, OK);
}
```
